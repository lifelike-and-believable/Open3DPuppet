// Copyright 2026 Lifelike & Believable. All Rights Reserved.

#include "PuppetInstance.h"

#include "Open3DPuppetLog.h"
#include "PuppetAsset.h"
#include "PuppetEasing.h"
#include "PuppetModule.h"
#include "PuppetModules/PuppetModule_Root.h"
#include "PuppetPerformerProfile.h"

namespace PuppetInstance
{
	const FName PerformerPelvisJoint(TEXT("pelvis"));

	template <typename T>
	bool SameElements(const TArray<T>& A, TConstArrayView<T> B)
	{
		if (A.Num() != B.Num())
		{
			return false;
		}
		for (int32 Index = 0; Index < A.Num(); ++Index)
		{
			if (A[Index] != B[Index])
			{
				return false;
			}
		}
		return true;
	}

	/**
	 * The turn about Up and the move across the stage that bring From to To. Up is the puppet's
	 * vertical in performer space.
	 */
	FTransform StageMotion(const FTransform& From, const FTransform& To, const FVector& Up)
	{
		const FQuat Turn(Up, (To.GetRotation() * From.GetRotation().Inverse()).GetTwistAngle(Up));
		const FVector Move = To.GetTranslation() - Turn.RotateVector(From.GetTranslation());
		return FTransform(Turn, Move - Up * FVector::DotProduct(Move, Up));
	}

	/** A bone's component-space transform from local transforms, which need no order. */
	FTransform ToComponent(TConstArrayView<FTransform> Local, TConstArrayView<int32> Parents, int32 Bone)
	{
		FTransform Result = Local[Bone];
		for (int32 Parent = Parents[Bone]; Parent != INDEX_NONE; Parent = Parents[Parent])
		{
			Result = Result * Local[Parent];
		}
		return Result;
	}

	/** Performer data is not checked for unit rotations, which FTransform::Blend asserts. */
	FTransform BlendLocal(const FTransform& From, const FTransform& To, float Alpha)
	{
		return FTransform(FQuat::Slerp(From.GetRotation(), To.GetRotation(), Alpha), FMath::Lerp(From.GetTranslation(), To.GetTranslation(), Alpha),
			FMath::Lerp(From.GetScale3D(), To.GetScale3D(), Alpha));
	}

	int32 ProfileRevision(const UPuppetPerformerProfile* Profile)
	{
		return Profile ? Profile->GetRevision() : 0;
	}
}

FPuppetInstance::FPuppetInstance() = default;
FPuppetInstance::~FPuppetInstance() = default;

void FPuppetInstance::Initialize(const UPuppetAsset& Asset, TConstArrayView<TObjectPtr<UPuppetModule>> Modules, const FReferenceSkeleton& RefSkeleton,
	TConstArrayView<FTransform> RestLocal)
{
	AssetName = Asset.GetFName();
	Puppet.Initialize(RefSkeleton, RestLocal);
	PuppetPelvis = Puppet.FindBone(Asset.PelvisBone);
	if (PuppetPelvis == INDEX_NONE)
	{
		UE_LOG(LogOpen3DPuppet, Warning, TEXT("Puppet %s: the mesh has no pelvis bone '%s'; root scale is 1."), *AssetName.ToString(), *Asset.PelvisBone.ToString());
	}

	Slots.Reset();
	for (const FName SlotName : Asset.PerformerSlots)
	{
		Slots.AddDefaulted_GetRef().Name = SlotName;
	}
	RootSlot = FindSlot(Asset.RootSlot);
	HandoffOffset = FTransform::Identity;
	TeleportDistance = Asset.TeleportDistance;
	bHasPreviousComponentToWorld = false;

	Entries.Reset();
	for (const TObjectPtr<UPuppetModule>& Module : Modules)
	{
		if (!Module)
		{
			continue;
		}
		FModuleEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Module = Module.Get();
		Entry.Solver = Module->CreateSolver();
		Entry.Slot = FindSlot(Module->PerformerSlot);
		if (Entry.Slot == INDEX_NONE)
		{
			UE_LOG(LogOpen3DPuppet, Warning, TEXT("Puppet %s: module %s reads slot '%s', which the puppet does not declare; it will not run."),
				*AssetName.ToString(), *Module->GetName(), *Module->PerformerSlot.ToString());
		}
	}
}

int32 FPuppetInstance::FindSlot(FName Slot) const
{
	return Slots.IndexOfByPredicate([Slot](const FSlot& Candidate) { return Candidate.Name == Slot; });
}

EPuppetSlotState FPuppetInstance::GetSlotState(int32 Slot) const
{
	const FSlot& State = Slots[Slot];
	if (!State.Performer.HasData())
	{
		return EPuppetSlotState::NoData;
	}
	if (!State.bHasCalibration)
	{
		return EPuppetSlotState::NotCalibrated;
	}
	if (!State.Calibration.Matches(State.Performer))
	{
		return EPuppetSlotState::CalibrationMismatch;
	}
	return EPuppetSlotState::Ready;
}

bool FPuppetInstance::SetPerformerSkeleton(int32 Slot, TConstArrayView<FName> BoneNames, TConstArrayView<int32> BoneParents, const UPuppetPerformerProfile* Profile, FString& OutError)
{
	FSlot& State = Slots[Slot];
	const int32 ProfileRevision = PuppetInstance::ProfileRevision(Profile);
	if (State.Performer.HasSkeleton(BoneNames, BoneParents) && State.BoneProfile == Profile && State.BoneProfileRevision == ProfileRevision)
	{
		return true;
	}
	if (PuppetInstance::SameElements(State.RejectedNames, BoneNames) && PuppetInstance::SameElements(State.RejectedParents, BoneParents))
	{
		OutError.Reset();
		return false;
	}
	InvalidateSlot(Slot);
	// A held pose of the old skeleton cannot be blended from. Sized here so a return does not allocate.
	State.HeldLocal.Reset(BoneNames.Num());
	State.BlendedLocal.Reset(BoneNames.Num());
	if (!State.Performer.SetSkeleton(BoneNames, BoneParents, Profile, OutError))
	{
		State.RejectedNames = BoneNames;
		State.RejectedParents = BoneParents;
		return false;
	}
	State.BoneProfile = Profile;
	State.BoneProfileRevision = ProfileRevision;
	State.RejectedNames.Reset();
	State.RejectedParents.Reset();
	return true;
}

bool FPuppetInstance::SetPerformerTransforms(int32 Slot, TConstArrayView<FTransform> LocalTransforms)
{
	FSlot& State = Slots[Slot];
	if (!State.bReturning || State.HeldLocal.Num() != LocalTransforms.Num())
	{
		return State.Performer.SetLocalTransforms(LocalTransforms);
	}

	const float Alpha = GetReturnAlpha(State);
	for (int32 Bone = 0; Bone < LocalTransforms.Num(); ++Bone)
	{
		State.BlendedLocal[Bone] = PuppetInstance::BlendLocal(State.HeldLocal[Bone], LocalTransforms[Bone], Alpha);
	}
	if (State.bAnchorReturn)
	{
		// The performer's place and facing on the stage are theirs from the first frame, and the Root
		// module keeps the puppet where it was held; blending them would slide it across the stage.
		const TConstArrayView<int32> Parents = State.Performer.GetParents();
		const int32 Pelvis = State.Performer.FindJoint(PuppetInstance::PerformerPelvisJoint);
		const FTransform Motion = PuppetInstance::StageMotion(PuppetInstance::ToComponent(State.BlendedLocal, Parents, Pelvis),
			PuppetInstance::ToComponent(LocalTransforms, Parents, Pelvis), State.Alignment.UnrotateVector(FVector::ZAxisVector));
		for (int32 Bone = 0; Bone < Parents.Num(); ++Bone)
		{
			if (Parents[Bone] == INDEX_NONE)
			{
				State.BlendedLocal[Bone] = State.BlendedLocal[Bone] * Motion;
			}
		}
	}
	return State.Performer.SetLocalTransforms(State.BlendedLocal);
}

void FPuppetInstance::SetPerformerCurveNames(int32 Slot, TConstArrayView<FName> CurveNames, const UPuppetPerformerProfile* Profile)
{
	FSlot& State = Slots[Slot];
	const int32 ProfileRevision = PuppetInstance::ProfileRevision(Profile);
	if (State.Performer.HasCurveNames(CurveNames) && State.CurveProfile == Profile && State.CurveProfileRevision == ProfileRevision)
	{
		return;
	}
	InvalidateSlot(Slot);
	State.HeldCurves.Reset(CurveNames.Num());
	State.BlendedCurves.Reset(CurveNames.Num());
	State.Performer.SetCurveNames(CurveNames, Profile);
	State.CurveProfile = Profile;
	State.CurveProfileRevision = ProfileRevision;
}

bool FPuppetInstance::SetPerformerCurveValues(int32 Slot, TConstArrayView<float> Values)
{
	FSlot& State = Slots[Slot];
	if (!State.bReturning || State.HeldCurves.Num() != Values.Num())
	{
		return State.Performer.SetCurveValues(Values);
	}
	const float Alpha = GetReturnAlpha(State);
	for (int32 Curve = 0; Curve < Values.Num(); ++Curve)
	{
		State.BlendedCurves[Curve] = FMath::Lerp(State.HeldCurves[Curve], Values[Curve], Alpha);
	}
	return State.Performer.SetCurveValues(State.BlendedCurves);
}

void FPuppetInstance::SetControlBlend(int32 Slot, float Blend)
{
	Slots[Slot].ControlBlend = FMath::Clamp(Blend, 0.0f, 1.0f);
}

float FPuppetInstance::GetControlBlend(int32 Slot) const
{
	return Slots[Slot].ControlBlend;
}

void FPuppetInstance::RequestRecentre(int32 Slot)
{
	Slots[Slot].bRecentre = true;
}

void FPuppetInstance::SetDropOut(int32 Slot, const FPuppetDropOutSettings& Settings)
{
	Slots[Slot].DropOut = Settings;
}

void FPuppetInstance::SetPerformerPresent(int32 Slot, bool bPresent)
{
	FSlot& State = Slots[Slot];
	State.bPresent = bPresent;
	// Compared with the last solved frame, so two cast entries on one slot do not start a return every frame.
	if (bPresent && State.bWasLost)
	{
		State.bWasLost = false;
		BeginReturn(Slot);
	}
}

bool FPuppetInstance::IsPerformerLost(int32 Slot) const
{
	return !Slots[Slot].bPresent && Slots[Slot].Performer.HasData();
}

void FPuppetInstance::BeginReturn(int32 Slot)
{
	FSlot& State = Slots[Slot];
	if (State.Fallback >= 1.0f)
	{
		// The puppet is on the animation, so this is a hand-off to the performer (ADR 0008).
		State.bReturning = false;
		RequestRecentre(Slot);
		return;
	}
	State.bReturning = true;
	State.ReturnTime = 0.0f;
	State.bReturned = true;
	State.bAnchorReturn = HasRootModule(Slot) && State.Performer.HasTransforms() && State.Performer.FindJoint(PuppetInstance::PerformerPelvisJoint) != INDEX_NONE;
	State.HeldLocal = State.Performer.GetLocalTransforms();
	State.HeldCurves = State.Performer.GetSourceCurveValues();
	State.BlendedLocal.SetNum(State.HeldLocal.Num());
	State.BlendedCurves.SetNum(State.HeldCurves.Num());
}

float FPuppetInstance::GetReturnAlpha(const FSlot& State)
{
	return State.DropOut.BlendTime > 0.0f ? PuppetEasing::Apply(EPuppetEasing::EaseInOut, State.ReturnTime / State.DropOut.BlendTime) : 1.0f;
}

void FPuppetInstance::AdvanceDropOuts(float DeltaTime)
{
	for (int32 Slot = 0; Slot < Slots.Num(); ++Slot)
	{
		FSlot& State = Slots[Slot];
		State.bReturned = false;
		if (State.bReturning)
		{
			State.ReturnTime += DeltaTime;
			State.bReturning = State.ReturnTime < State.DropOut.BlendTime;
		}

		State.bWasLost = IsPerformerLost(Slot);
		State.LostTime = State.bWasLost ? State.LostTime + DeltaTime : 0.0f;
		const bool bFallBack = State.bWasLost && State.DropOut.Mode == EPuppetDropOut::BlendToAnimation && State.LostTime > State.DropOut.HoldTime;
		const float Step = State.DropOut.BlendTime > 0.0f ? DeltaTime / State.DropOut.BlendTime : 1.0f;
		State.Fallback = FMath::Clamp(State.Fallback + (bFallBack ? Step : -Step), 0.0f, 1.0f);
	}
}

bool FPuppetInstance::HasRootModule(int32 Slot) const
{
	return Slot == RootSlot && Entries.ContainsByPredicate([Slot](const FModuleEntry& Entry)
	{
		return Entry.Slot == Slot && Entry.bBound && Entry.Module->bEnabled && Entry.Module->Weight > 0.0f && Entry.Module->IsA<UPuppetModule_Root>();
	});
}

void FPuppetInstance::SetCalibration(int32 Slot, const FPuppetPerformerCalibration& Calibration)
{
	FSlot& State = Slots[Slot];
	State.Calibration = Calibration;
	State.bHasCalibration = true;
	State.Alignment = Calibration.Alignment.Quaternion();
	InvalidateSlot(Slot);
}

void FPuppetInstance::ClearCalibration(int32 Slot)
{
	Slots[Slot].bHasCalibration = false;
	InvalidateSlot(Slot);
}

void FPuppetInstance::InvalidateSlot(int32 Slot)
{
	Slots[Slot].bNeedsBind = true;
	for (FModuleEntry& Entry : Entries)
	{
		if (Entry.Slot == Slot)
		{
			Entry.bBound = false;
		}
	}
}

void FPuppetInstance::BindSlot(int32 Slot)
{
	FSlot& State = Slots[Slot];
	State.bNeedsBind = false;
	if (Slot == RootSlot)
	{
		// The Root module's convergence state starts over with the new binding.
		HandoffOffset = FTransform::Identity;
	}
	const TConstArrayView<FName> CurveNames = State.Performer.GetCurveNames();
	State.CurveNeutral.SetNum(CurveNames.Num());
	for (int32 Curve = 0; Curve < CurveNames.Num(); ++Curve)
	{
		State.CurveNeutral[Curve] = State.Calibration.GetRestCurve(CurveNames[Curve]);
	}
	State.PerformerPelvis = State.Performer.FindJoint(PuppetInstance::PerformerPelvisJoint);
	State.RootScale = 1.0;
	if (PuppetPelvis != INDEX_NONE && State.PerformerPelvis != INDEX_NONE)
	{
		const double PuppetHeight = Puppet.GetReferenceComponent(PuppetPelvis).GetTranslation().Z;
		const double PerformerHeight = State.Calibration.RestComponent[State.PerformerPelvis].GetTranslation().Z;
		if (PuppetHeight > UE_KINDA_SMALL_NUMBER && PerformerHeight > UE_KINDA_SMALL_NUMBER)
		{
			State.RootScale = PuppetHeight / PerformerHeight;
		}
	}

	const FPuppetBindContext Context{ Puppet, State.Performer, State.Calibration, PuppetPelvis, State.PerformerPelvis, State.RootScale, Slot == RootSlot };
	for (FModuleEntry& Entry : Entries)
	{
		if (Entry.Slot != Slot)
		{
			continue;
		}
		FString Error;
		Entry.bBound = Entry.Solver && Entry.Solver->Bind(Context, Error);
		if (!Entry.bBound)
		{
			UE_LOG(LogOpen3DPuppet, Warning, TEXT("Puppet %s: module %s cannot run: %s"), *AssetName.ToString(), *Entry.Module->GetName(), *Error);
		}
	}
}

void FPuppetInstance::Solve(TConstArrayView<FTransform> InputLocal, float DeltaTime, const FTransform& ComponentToWorld)
{
	Puppet.SetLocalTransforms(InputLocal);
	Puppet.ResetCurves();

	// Dynamic modules start again from the pose on the first frame and after a jump (ADR 0007).
	const bool bTeleport = !bHasPreviousComponentToWorld
		|| FVector::Dist(ComponentToWorld.GetTranslation(), PreviousComponentToWorld.GetTranslation()) > TeleportDistance;
	const FTransform Previous = bTeleport ? ComponentToWorld : PreviousComponentToWorld;
	PreviousComponentToWorld = ComponentToWorld;
	bHasPreviousComponentToWorld = true;

	for (int32 Slot = 0; Slot < Slots.Num(); ++Slot)
	{
		if (GetSlotState(Slot) != EPuppetSlotState::Ready)
		{
			continue;
		}
		if (Slots[Slot].bNeedsBind)
		{
			BindSlot(Slot);
		}
		Slots[Slot].Performer.UpdateDerivedCurves(Slots[Slot].Calibration);
	}

	for (FModuleEntry& Entry : Entries)
	{
		if (!Entry.bBound || !Entry.Module->bEnabled || GetSlotState(Entry.Slot) != EPuppetSlotState::Ready)
		{
			continue;
		}
		FSlot& State = Slots[Entry.Slot];
		const float Weight = Entry.Module->Weight * State.ControlBlend * (1.0f - PuppetEasing::Apply(EPuppetEasing::EaseInOut, State.Fallback));
		if (Weight <= 0.0f)
		{
			continue;
		}
		FPuppetSolveContext Context{ Puppet, State.Performer, State.Calibration, State.Alignment, PuppetPelvis, State.PerformerPelvis, State.RootScale, DeltaTime,
			State.CurveNeutral, Weight, State.bRecentre, HandoffOffset, ComponentToWorld, Previous, bTeleport, State.bReturned };
		Entry.Solver->Solve(Context);
		if (Entry.Slot == RootSlot)
		{
			HandoffOffset = Context.HandoffOffset;
		}
		State.bRecentreDelivered |= State.bRecentre;
	}

	// Cleared only once every module of the slot that runs this frame has seen it.
	for (FSlot& State : Slots)
	{
		if (State.bRecentreDelivered)
		{
			State.bRecentre = false;
			State.bRecentreDelivered = false;
		}
	}
	AdvanceDropOuts(DeltaTime);
}
