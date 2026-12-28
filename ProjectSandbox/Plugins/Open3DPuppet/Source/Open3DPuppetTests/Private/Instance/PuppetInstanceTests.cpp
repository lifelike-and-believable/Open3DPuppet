// Copyright 2026 Lifelike & Believable. All Rights Reserved.

// FPuppetInstance: performer slots, calibration state and several performers (ADR 0003, ADR 0004),
// and the component's world motion for dynamic modules (ADR 0007).

#include "PuppetTestHarness.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Harness/PuppetTestFixtures.h"
#include "Harness/PuppetTestModules.h"
#include "PuppetAsset.h"
#include "PuppetModules/PuppetModule_Chain.h"
#include "PuppetPerformerProfile.h"

namespace PuppetInstanceTests
{
	UPuppetModule_Chain& AddChain(PuppetTests::FPuppet& Puppet, FName Slot, FName Start, FName End)
	{
		UPuppetModule_Chain& Chain = Puppet.Add<UPuppetModule_Chain>();
		Chain.PerformerSlot = Slot;
		Chain.PerformerStart = Chain.PuppetStart = Start;
		Chain.PerformerEnd = Chain.PuppetEnd = End;
		return Chain;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetInstanceSlotStateTest, "Open3DPuppet.Instance.Slots.StateFollowsDataAndCalibration", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetInstanceSlotStateTest::RunTest(const FString& Parameters)
{
	PuppetTests::FPuppet Puppet(PuppetTests::Biped());
	Puppet.Build();
	TestEqual(TEXT("One slot"), Puppet.Instance.NumSlots(), 1);
	TestTrue(TEXT("No data yet"), Puppet.Instance.GetSlotState(0) == EPuppetSlotState::NoData);

	PuppetTests::FPerformer Performer(PuppetTests::Biped());
	Puppet.Drive(0, Performer);
	TestTrue(TEXT("Data, no calibration"), Puppet.Instance.GetSlotState(0) == EPuppetSlotState::NotCalibrated);

	Puppet.Calibrate(0, Performer);
	TestTrue(TEXT("Ready"), Puppet.Instance.GetSlotState(0) == EPuppetSlotState::Ready);

	Puppet.Drive(0, PuppetTests::FPerformer(PuppetTests::Tail()));
	TestTrue(TEXT("A different skeleton"), Puppet.Instance.GetSlotState(0) == EPuppetSlotState::CalibrationMismatch);

	Puppet.Instance.ClearCalibration(0);
	TestTrue(TEXT("Calibration cleared"), Puppet.Instance.GetSlotState(0) == EPuppetSlotState::NotCalibrated);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetInstanceNotCalibratedTest, "Open3DPuppet.Instance.Slots.UncalibratedPerformerLeavesTheInput", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetInstanceNotCalibratedTest::RunTest(const FString& Parameters)
{
	PuppetTests::FPuppet Puppet(PuppetTests::Biped());
	PuppetInstanceTests::AddChain(Puppet, TEXT("Body"), TEXT("spine_01"), TEXT("spine_03"));
	PuppetTests::FPerformer Performer(PuppetTests::Biped());
	Performer.SetLocalRotation(TEXT("spine_01"), PuppetTests::Rotation(FVector::XAxisVector, 30.0));
	Puppet.Build();
	Puppet.Drive(0, Performer);
	Puppet.Solve();
	TestEqual(TEXT("spine_03 left as the input"), Puppet.Component(TEXT("spine_03")), Puppet.Reference(TEXT("spine_03")), 1.e-3f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetInstanceTwoPerformersTest, "Open3DPuppet.Instance.Slots.TwoPerformersDriveTheirOwnModules", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetInstanceTwoPerformersTest::RunTest(const FString& Parameters)
{
	// Front drives the spine, Back the neck and head. Only Back's performer moves.
	PuppetTests::FPuppet Puppet(PuppetTests::Biped());
	Puppet.Asset->PerformerSlots = { TEXT("Front"), TEXT("Back") };
	Puppet.Asset->RootSlot = TEXT("Front");
	PuppetInstanceTests::AddChain(Puppet, TEXT("Front"), TEXT("spine_01"), TEXT("spine_03"));
	PuppetInstanceTests::AddChain(Puppet, TEXT("Back"), TEXT("neck_01"), TEXT("head"));

	PuppetTests::FPerformer Front(PuppetTests::Biped());
	PuppetTests::FPerformer Back(PuppetTests::Biped());
	Puppet.Build();
	const int32 FrontSlot = Puppet.Instance.FindSlot(TEXT("Front"));
	const int32 BackSlot = Puppet.Instance.FindSlot(TEXT("Back"));
	Puppet.Drive(FrontSlot, Front);
	Puppet.Calibrate(FrontSlot, Front);
	Puppet.Drive(BackSlot, Back);
	Puppet.Calibrate(BackSlot, Back);

	const FQuat Turn = PuppetTests::Rotation(FVector::ZAxisVector, 30.0);
	Back.SetLocalRotation(TEXT("neck_01"), Turn);
	Puppet.Drive(BackSlot, Back);
	Puppet.Solve();

	PuppetTests::TestRotation(*this, TEXT("spine_03, Front at rest"), Puppet.Component(TEXT("spine_03")).GetRotation(), FQuat::Identity);
	PuppetTests::TestRotation(*this, TEXT("head, Back turned"), Puppet.Component(TEXT("head")).GetRotation(), Turn);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetInstanceRejectedSkeletonTest, "Open3DPuppet.Instance.Slots.InvalidSkeletonReportedOnce", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetInstanceRejectedSkeletonTest::RunTest(const FString& Parameters)
{
	// Live Link delivers the same static data every frame; its rejection is reported once.
	PuppetTests::FPuppet Puppet(PuppetTests::Biped());
	Puppet.Build();
	const TArray<FName> Names = { TEXT("a"), TEXT("b") };
	const TArray<int32> Cycle = { 1, 0 };
	FString Error;
	TestFalse(TEXT("Rejected"), Puppet.Instance.SetPerformerSkeleton(0, Names, Cycle, nullptr, Error));
	TestFalse(TEXT("With a reason"), Error.IsEmpty());
	TestFalse(TEXT("Rejected again"), Puppet.Instance.SetPerformerSkeleton(0, Names, Cycle, nullptr, Error));
	TestTrue(TEXT("Without a second report"), Error.IsEmpty());
	TestTrue(TEXT("No data"), Puppet.Instance.GetSlotState(0) == EPuppetSlotState::NoData);

	PuppetTests::FPerformer Performer(PuppetTests::Biped());
	TestTrue(TEXT("A valid skeleton is accepted"), Puppet.Instance.SetPerformerSkeleton(0, Performer.Names, Performer.Parents, nullptr, Error));
	Puppet.Instance.SetPerformerSkeleton(0, Names, Cycle, nullptr, Error);
	TestFalse(TEXT("The invalid one is reported again after a valid one"), Error.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetInstanceProfileEditTest, "Open3DPuppet.Instance.Slots.ProfileEditReachesARunningPuppet", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetInstanceProfileEditTest::RunTest(const FString& Parameters)
{
	// The source calls the head "Skull" and a curve "Mouth"; the profile learns both while the puppet runs.
	// Once before it is mapped, once after the profile is taken away.
	AddExpectedMessagePlain(TEXT("the performer has no chain from 'neck_01' to 'head'"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	PuppetTests::FPuppet Puppet(PuppetTests::Biped());
	PuppetInstanceTests::AddChain(Puppet, TEXT("Body"), TEXT("neck_01"), TEXT("head"));
	PuppetTests::FPerformer Performer(PuppetTests::Biped());
	Performer.Names[Performer.Names.IndexOfByKey(FName(TEXT("head")))] = TEXT("Skull");
	const TArray<FName> CurveNames = { TEXT("Mouth") };
	UPuppetPerformerProfile* Profile = NewObject<UPuppetPerformerProfile>();

	FString Error;
	const auto Drive = [&](const UPuppetPerformerProfile* Using)
	{
		Puppet.Instance.SetPerformerSkeleton(0, Performer.Names, Performer.Parents, Using, Error);
		Puppet.Instance.SetPerformerTransforms(0, Performer.Local);
		Puppet.Instance.SetPerformerCurveNames(0, CurveNames, Using);
		Puppet.Solve();
	};
	Puppet.Build();
	Puppet.Calibrate(0, Performer);
	Performer.SetLocalRotation(TEXT("neck_01"), PuppetTests::Rotation(FVector::XAxisVector, 30.0));
	Drive(Profile);
	PuppetTests::TestRotation(*this, TEXT("Not mapped: the head stays"), Puppet.Component(TEXT("head")).GetRotation(), FQuat::Identity);

	Profile->CanonicalToSource.Add(TEXT("head"), TEXT("Skull"));
	Profile->CurveCanonicalToSource.Add(TEXT("jawOpen"), TEXT("Mouth"));
	Profile->MarkChanged();
	Drive(Profile);
	PuppetTests::TestRotation(*this, TEXT("Mapped: the head follows"), Puppet.Component(TEXT("head")).GetRotation(), PuppetTests::Rotation(FVector::XAxisVector, 30.0));
	TestNotEqual(TEXT("The curve is found by its canonical name"), Puppet.Instance.GetPerformerPose(0).FindCurve(TEXT("jawOpen")), static_cast<int32>(INDEX_NONE));

	Drive(nullptr);
	TestEqual(TEXT("Without the profile the joint is unknown again"), Puppet.Instance.GetPerformerPose(0).FindJoint(TEXT("head")), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetInstanceUndeclaredSlotTest, "Open3DPuppet.Instance.Slots.UndeclaredSlotModuleDoesNotRun", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetInstanceUndeclaredSlotTest::RunTest(const FString& Parameters)
{
	AddExpectedMessagePlain(TEXT("reads slot 'Wing', which the puppet does not declare"), ELogVerbosity::Warning);
	PuppetTests::FPuppet Puppet(PuppetTests::Biped());
	PuppetInstanceTests::AddChain(Puppet, TEXT("Wing"), TEXT("spine_01"), TEXT("spine_03"));
	PuppetTests::FPerformer Performer(PuppetTests::Biped());
	Puppet.Build();
	Puppet.Drive(0, Performer);
	Puppet.Calibrate(0, Performer);
	Performer.SetLocalRotation(TEXT("spine_01"), PuppetTests::Rotation(FVector::XAxisVector, 30.0));
	Puppet.Drive(0, Performer);
	Puppet.Solve();
	TestEqual(TEXT("spine_03 left as the input"), Puppet.Component(TEXT("spine_03")), Puppet.Reference(TEXT("spine_03")), 1.e-3f);
	return true;
}

namespace PuppetInstanceTests
{
	/** A calibrated biped whose only module records the world motion it is given. */
	UPuppetTestModule_WorldMotion& BuildWorldMotion(PuppetTests::FPuppet& Puppet)
	{
		UPuppetTestModule_WorldMotion& Recorder = Puppet.Add<UPuppetTestModule_WorldMotion>();
		PuppetTests::FPerformer Performer(PuppetTests::Biped());
		Puppet.Build();
		Puppet.Drive(0, Performer);
		Puppet.Calibrate(0, Performer);
		return Recorder;
	}

	void SolveAt(PuppetTests::FPuppet& Puppet, const FVector& Location)
	{
		Puppet.Instance.Solve(Puppet.RefSkeleton.GetRefBonePose(), 1.0f / 30.0f, FTransform(Location));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetInstanceWorldMotionTest, "Open3DPuppet.Instance.WorldMotion.ReachesTheModules", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetInstanceWorldMotionTest::RunTest(const FString& Parameters)
{
	PuppetTests::FPuppet Puppet(PuppetTests::Biped());
	UPuppetTestModule_WorldMotion& Recorder = PuppetInstanceTests::BuildWorldMotion(Puppet);

	PuppetInstanceTests::SolveAt(Puppet, FVector(0, 0, 0));
	TestTrue(TEXT("The first frame starts the simulation"), Recorder.bLastTeleport);

	PuppetInstanceTests::SolveAt(Puppet, FVector(10, 0, 0));
	TestFalse(TEXT("A 10 cm step is no teleport"), Recorder.bLastTeleport);
	TestEqual(TEXT("This frame"), Recorder.LastComponentToWorld.GetTranslation(), FVector(10, 0, 0), 1.e-4f);
	TestEqual(TEXT("Last frame"), Recorder.LastPreviousComponentToWorld.GetTranslation(), FVector(0, 0, 0), 1.e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetInstanceTeleportTest, "Open3DPuppet.Instance.WorldMotion.JumpIsATeleport", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetInstanceTeleportTest::RunTest(const FString& Parameters)
{
	// Further than the asset's Teleport Distance (200 cm by default) in one frame.
	PuppetTests::FPuppet Puppet(PuppetTests::Biped());
	UPuppetTestModule_WorldMotion& Recorder = PuppetInstanceTests::BuildWorldMotion(Puppet);
	PuppetInstanceTests::SolveAt(Puppet, FVector(0, 0, 0));
	PuppetInstanceTests::SolveAt(Puppet, FVector(1000, 0, 0));
	TestTrue(TEXT("Teleport"), Recorder.bLastTeleport);
	TestEqual(TEXT("Last frame is this frame"), Recorder.LastPreviousComponentToWorld.GetTranslation(), FVector(1000, 0, 0), 1.e-4f);
	return true;
}

#endif
