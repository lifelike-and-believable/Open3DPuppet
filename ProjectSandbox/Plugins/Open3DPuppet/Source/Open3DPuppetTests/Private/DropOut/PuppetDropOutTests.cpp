// Copyright 2026 Lifelike & Believable. All Rights Reserved.

// A performer who stops sending mid-show (ADR 0013): holding the last pose, blending to the
// animation, and the performer's return. The instance is told who is sending, as the Puppet Solve
// node tells it from Live Link's subject state.

#include "PuppetTestHarness.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AnimNode_PuppetSolve.h"
#include "Harness/PuppetTestFixtures.h"
#include "PuppetModules/PuppetModule_Chain.h"
#include "PuppetModules/PuppetModule_CurveToBone.h"
#include "PuppetModules/PuppetModule_Root.h"

namespace PuppetDropOutTests
{
	constexpr float Frame = 0.1f;

	/** A puppet with a Root and a spine Chain, driven by a calibrated biped performer in slot 0. */
	struct FRig
	{
		FRig() : Puppet(PuppetTests::Biped()), Performer(PuppetTests::Biped()), Root(Puppet.Add<UPuppetModule_Root>()), Spine(Puppet.Add<UPuppetModule_Chain>())
		{
			// The offset a return leaves stays, so the tests see it; convergence has its own.
			Root.bHoldOffset = true;
			Spine.PerformerStart = TEXT("spine_01");
			Spine.PerformerEnd = TEXT("spine_03");
			Spine.PuppetStart = TEXT("spine_01");
			Spine.PuppetEnd = TEXT("spine_03");
		}

		void Start(const FPuppetDropOutSettings& Settings = FPuppetDropOutSettings())
		{
			Puppet.Build();
			Input = Puppet.RefSkeleton.GetRefBonePose();
			Puppet.Drive(0, Performer);
			Puppet.Calibrate(0, Performer);
			Puppet.Instance.SetDropOut(0, Settings);
			Run(1, true);
		}

		void MovePelvis(const FVector& Position, double Yaw = 0.0)
		{
			Performer.SetLocalTranslation(TEXT("pelvis"), Position);
			Performer.SetLocalRotation(TEXT("pelvis"), PuppetTests::Rotation(FVector::ZAxisVector, Yaw));
		}

		/** Solves Frames frames; a performer who is not sending leaves their last frame in Live Link. */
		void Run(int32 Frames, bool bPresent)
		{
			for (int32 Index = 0; Index < Frames; ++Index)
			{
				Puppet.Instance.SetPerformerPresent(0, bPresent);
				if (bPresent)
				{
					Puppet.Drive(0, Performer);
				}
				Puppet.Solve(Input, Frame);
			}
		}

		FVector Pelvis() const { return Puppet.Component(TEXT("pelvis")).GetTranslation(); }
		FQuat Rotation(const TCHAR* Bone) const { return Puppet.Component(Bone).GetRotation(); }

		PuppetTests::FPuppet Puppet;
		PuppetTests::FPerformer Performer;
		UPuppetModule_Root& Root;
		UPuppetModule_Chain& Spine;
		TArray<FTransform> Input;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutDefaultTest, "Open3DPuppet.DropOut.Cast.HoldsTheLastPoseByDefault", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutDefaultTest::RunTest(const FString& Parameters)
{
	const FPuppetCastEntry Entry;
	const FPuppetDropOutSettings Settings;
	TestTrue(TEXT("A cast entry holds"), Entry.DropOut == EPuppetDropOut::HoldPose);
	TestTrue(TEXT("An instance holds"), Settings.Mode == EPuppetDropOut::HoldPose);
	TestEqual(TEXT("The same hold time"), Entry.DropOutHoldTime, Settings.HoldTime);
	TestEqual(TEXT("The same blend time"), Entry.DropOutBlendTime, Settings.BlendTime);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutHoldTest, "Open3DPuppet.DropOut.Hold.KeepsTheLastPose", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutHoldTest::RunTest(const FString& Parameters)
{
	PuppetDropOutTests::FRig Rig;
	Rig.Start();
	Rig.MovePelvis(FVector(50, 0, 90));
	Rig.Run(1, true);
	TestFalse(TEXT("Sending"), Rig.Puppet.Instance.IsPerformerLost(0));

	Rig.Input = Rig.Puppet.InputWith(TEXT("pelvis"), FTransform(FVector(-300, 0, 100)));
	Rig.Run(100, false);
	TestTrue(TEXT("Lost"), Rig.Puppet.Instance.IsPerformerLost(0));
	TestEqual(TEXT("Ten seconds later, where the performer left it"), Rig.Pelvis(), FVector(50, 0, 90), 1.e-3f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutNoDataTest, "Open3DPuppet.DropOut.Hold.APerformerNeverSeenIsNotLost", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutNoDataTest::RunTest(const FString& Parameters)
{
	PuppetTests::FPuppet Puppet(PuppetTests::Biped());
	Puppet.Add<UPuppetModule_Root>();
	Puppet.Build();
	Puppet.Instance.SetPerformerPresent(0, false);
	Puppet.Solve();
	TestFalse(TEXT("Not lost"), Puppet.Instance.IsPerformerLost(0));
	TestTrue(TEXT("Still no data"), Puppet.Instance.GetSlotState(0) == EPuppetSlotState::NoData);

	// Their first frame applies at once, as before drop-outs were handled.
	PuppetTests::FPerformer Performer(PuppetTests::Biped());
	Puppet.Calibrate(0, Performer);
	Performer.SetLocalTranslation(TEXT("pelvis"), FVector(30, 0, 100));
	Puppet.Instance.SetPerformerPresent(0, true);
	Puppet.Drive(0, Performer);
	Puppet.Solve();
	TestEqual(TEXT("On the performer"), Puppet.Component(TEXT("pelvis")).GetTranslation(), FVector(30, 0, 100), 1.e-3f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutReturnPlaceTest, "Open3DPuppet.DropOut.Return.ContinuesFromWhereItWasHeld", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutReturnPlaceTest::RunTest(const FString& Parameters)
{
	PuppetDropOutTests::FRig Rig;
	Rig.Start();
	Rig.MovePelvis(FVector(50, 0, 100), 30.0);
	Rig.Run(1, true);
	Rig.Run(20, false);
	const FQuat Facing = PuppetTests::Rotation(FVector::ZAxisVector, 30.0);

	// The performer walked across the stage and turned around while they were lost.
	Rig.MovePelvis(FVector(-200, 300, 100), 210.0);
	for (int32 Frame = 0; Frame < 15; ++Frame)
	{
		Rig.Run(1, true);
		TestEqual(TEXT("The puppet stays where it was held"), Rig.Pelvis(), FVector(50, 0, 100), 1.e-2f);
		PuppetTests::TestRotation(*this, TEXT("Facing the same way"), Rig.Rotation(TEXT("pelvis")), Facing);
		PuppetTests::TestRotation(*this, TEXT("And so does its spine"), Rig.Rotation(TEXT("spine_03")), Facing);
	}

	// The performer steps 10 cm the way they face: the puppet steps the way it faces.
	Rig.MovePelvis(FVector(-200, 300, 100) + PuppetTests::Rotation(FVector::ZAxisVector, 210.0).RotateVector(FVector(10, 0, 0)), 210.0);
	Rig.Run(1, true);
	TestEqual(TEXT("Moves the way it faces"), Rig.Pelvis(), FVector(50, 0, 100) + Facing.RotateVector(FVector(10, 0, 0)), 1.e-2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutReturnPoseTest, "Open3DPuppet.DropOut.Return.BlendsToThePerformersPose", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutReturnPoseTest::RunTest(const FString& Parameters)
{
	PuppetDropOutTests::FRig Rig;
	Rig.Start();
	Rig.Run(20, false);

	Rig.Performer.SetLocalRotation(TEXT("spine_01"), PuppetTests::Rotation(FVector::XAxisVector, 40.0));
	Rig.MovePelvis(FVector(100, 0, 80));
	Rig.Run(1, true);
	PuppetTests::TestRotation(*this, TEXT("The first frame is the held pose"), Rig.Rotation(TEXT("spine_03")), FQuat::Identity);
	TestEqual(TEXT("At the held height"), Rig.Pelvis(), FVector(0, 0, 100), 1.e-2f);
	Rig.Run(5, true);
	PuppetTests::TestRotation(*this, TEXT("Half way after half the blend time"), Rig.Rotation(TEXT("spine_03")), PuppetTests::Rotation(FVector::XAxisVector, 20.0), 1.e-3);
	TestEqual(TEXT("Half way down"), Rig.Pelvis(), FVector(0, 0, 90), 1.e-2f);
	Rig.Run(6, true);
	PuppetTests::TestRotation(*this, TEXT("On the performer"), Rig.Rotation(TEXT("spine_03")), PuppetTests::Rotation(FVector::XAxisVector, 40.0));
	TestEqual(TEXT("At the performer's height"), Rig.Pelvis(), FVector(0, 0, 80), 1.e-2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutConvergeTest, "Open3DPuppet.DropOut.Return.ConvergesOnThePerformer", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutConvergeTest::RunTest(const FString& Parameters)
{
	PuppetDropOutTests::FRig Rig;
	Rig.Root.bHoldOffset = false;
	Rig.Root.ConvergenceTime = 1.0f;
	Rig.Start();
	Rig.Run(20, false);

	FVector Position(200, 0, 100);
	Rig.MovePelvis(Position);
	Rig.Run(20, true);
	TestEqual(TEXT("A standing performer: the puppet does not slide"), Rig.Pelvis(), FVector(0, 0, 100), 1.e-2f);
	for (int32 Frame = 0; Frame < 12; ++Frame)
	{
		Position.Y += 10.0;
		Rig.MovePelvis(Position);
		Rig.Run(1, true);
	}
	TestEqual(TEXT("A walking one: it ends on them"), Rig.Pelvis(), Position, 1.e-2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutSecondLossTest, "Open3DPuppet.DropOut.Return.ASecondLossDuringTheBlendDoesNotSnap", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutSecondLossTest::RunTest(const FString& Parameters)
{
	PuppetDropOutTests::FRig Rig;
	Rig.Start();
	Rig.Run(5, false);
	Rig.Performer.SetLocalRotation(TEXT("spine_01"), PuppetTests::Rotation(FVector::XAxisVector, 40.0));
	Rig.MovePelvis(FVector(100, 0, 100), 90.0);
	Rig.Run(6, true);
	const FQuat Before = Rig.Rotation(TEXT("spine_03"));
	const FVector PelvisBefore = Rig.Pelvis();
	Rig.Run(5, false);
	PuppetTests::TestRotation(*this, TEXT("Held part way"), Rig.Rotation(TEXT("spine_03")), Before);

	Rig.Performer.SetLocalRotation(TEXT("spine_01"), PuppetTests::Rotation(FVector::XAxisVector, -40.0));
	Rig.MovePelvis(FVector(0, 500, 100), -90.0);
	Rig.Run(1, true);
	PuppetTests::TestRotation(*this, TEXT("And continues from there"), Rig.Rotation(TEXT("spine_03")), Before);
	TestEqual(TEXT("In the same place"), Rig.Pelvis(), PelvisBefore, 1.e-2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutNoRootTest, "Open3DPuppet.DropOut.Return.WithoutARootModuleTheFacingBlends", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutNoRootTest::RunTest(const FString& Parameters)
{
	// Nothing anchors the performer's facing, so it blends like the rest of the pose.
	PuppetDropOutTests::FRig Rig;
	Rig.Root.bEnabled = false;
	Rig.Start();
	Rig.Run(5, false);
	Rig.MovePelvis(FVector(0, 0, 100), 60.0);
	Rig.Run(1, true);
	PuppetTests::TestRotation(*this, TEXT("The first frame is the held pose"), Rig.Rotation(TEXT("spine_03")), FQuat::Identity);
	Rig.Run(11, true);
	PuppetTests::TestRotation(*this, TEXT("Then the performer's facing"), Rig.Rotation(TEXT("spine_03")), PuppetTests::Rotation(FVector::ZAxisVector, 60.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutOtherSkeletonTest, "Open3DPuppet.DropOut.Return.AnotherSkeletonStartsAfresh", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutOtherSkeletonTest::RunTest(const FString& Parameters)
{
	// The capture system restarts and sends its bones under another name.
	PuppetDropOutTests::FRig Rig;
	Rig.Start();
	Rig.MovePelvis(FVector(50, 0, 100));
	Rig.Run(1, true);
	Rig.Run(5, false);

	Rig.Performer = PuppetTests::FPerformer(PuppetTests::Biped());
	Rig.Performer.Names[Rig.Performer.Names.IndexOfByKey(FName(TEXT("head")))] = TEXT("skull");
	Rig.Run(1, true);
	TestTrue(TEXT("The old calibration does not fit"), Rig.Puppet.Instance.GetSlotState(0) == EPuppetSlotState::CalibrationMismatch);
	Rig.Puppet.Calibrate(0, Rig.Performer);
	Rig.MovePelvis(FVector(20, 0, 100));
	Rig.Run(1, true);
	TestEqual(TEXT("Calibrated again, the performer drives with nothing left of the old pose"), Rig.Pelvis(), FVector(20, 0, 100), 1.e-3f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutTwoEntriesTest, "Open3DPuppet.DropOut.Return.TwoCastEntriesOnASlotDoNotRestartTheBlend", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutTwoEntriesTest::RunTest(const FString& Parameters)
{
	// The node reads its cast in order, so an absent performer cast before a present one says lost, then sending, every frame.
	PuppetDropOutTests::FRig Rig;
	Rig.Start();
	for (int32 Frame = 0; Frame < 3; ++Frame)
	{
		Rig.MovePelvis(FVector(10.0 * (Frame + 1), 0, 100));
		Rig.Puppet.Instance.SetPerformerPresent(0, false);
		Rig.Run(1, true);
		TestEqual(TEXT("The present performer drives"), Rig.Pelvis(), FVector(10.0 * (Frame + 1), 0, 100), 1.e-3f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutCurveTest, "Open3DPuppet.DropOut.Return.BlendsCurves", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutCurveTest::RunTest(const FString& Parameters)
{
	// A face: curves and no bones.
	PuppetTests::FPuppet Puppet(PuppetTests::Face());
	UPuppetModule_CurveToBone& Jaw = Puppet.Add<UPuppetModule_CurveToBone>();
	Jaw.PerformerCurve = TEXT("jawOpen");
	Jaw.PuppetBone = TEXT("jaw");
	PuppetTests::FPerformer Performer;
	Performer.SetCurve(TEXT("jawOpen"), 0.0f);
	Puppet.Build();
	Puppet.Drive(0, Performer);
	Puppet.Calibrate(0, Performer);
	Puppet.Solve();

	Puppet.Instance.SetPerformerPresent(0, false);
	Puppet.Solve();
	Performer.SetCurve(TEXT("jawOpen"), 1.0f);
	const TArray<FTransform> Input = Puppet.RefSkeleton.GetRefBonePose();
	const auto Value = [&Puppet]() { return Puppet.Instance.GetPerformerPose(0).GetCurveValues()[0]; };
	for (int32 Frame = 0; Frame < 6; ++Frame)
	{
		Puppet.Instance.SetPerformerPresent(0, true);
		Puppet.Drive(0, Performer);
		if (Frame == 0)
		{
			TestNearlyEqual(TEXT("The first frame is the held value"), Value(), 0.0f);
		}
		Puppet.Solve(Input, 0.1f);
	}
	TestNearlyEqual(TEXT("Half way after half the blend time"), Value(), 0.5f, 1.e-3f);
	Puppet.Solve(Input, 1.0f);
	Puppet.Drive(0, Performer);
	TestNearlyEqual(TEXT("The performer's value"), Value(), 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutAnimationTest, "Open3DPuppet.DropOut.Animation.HoldsThenBlends", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutAnimationTest::RunTest(const FString& Parameters)
{
	PuppetDropOutTests::FRig Rig;
	Rig.Start({ EPuppetDropOut::BlendToAnimation, 0.95f, 1.0f });
	Rig.MovePelvis(FVector(50, 0, 100));
	Rig.Run(1, true);
	Rig.Input = Rig.Puppet.InputWith(TEXT("pelvis"), FTransform(FVector(-50, 0, 100)));

	Rig.Run(10, false);
	TestEqual(TEXT("Held for the hold time"), Rig.Pelvis(), FVector(50, 0, 100), 1.e-2f);
	Rig.Run(5, false);
	TestEqual(TEXT("Then half way to the animation"), Rig.Pelvis(), FVector(0, 0, 100), 1.e-2f);
	Rig.Run(6, false);
	TestEqual(TEXT("Then on it"), Rig.Pelvis(), FVector(-50, 0, 100), 1.e-2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutAnimationReturnTest, "Open3DPuppet.DropOut.Animation.TheReturnIsAHandOff", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutAnimationReturnTest::RunTest(const FString& Parameters)
{
	PuppetDropOutTests::FRig Rig;
	Rig.Start({ EPuppetDropOut::BlendToAnimation, 0.0f, 0.5f });
	Rig.Input = Rig.Puppet.InputWith(TEXT("pelvis"), FTransform(PuppetTests::Rotation(FVector::ZAxisVector, 90.0), FVector(-50, 0, 100)));
	Rig.Run(10, false);
	TestEqual(TEXT("On the animation"), Rig.Pelvis(), FVector(-50, 0, 100), 1.e-2f);

	Rig.MovePelvis(FVector(400, 0, 100));
	for (int32 Frame = 0; Frame < 10; ++Frame)
	{
		Rig.Run(1, true);
		TestEqual(TEXT("Carries on from where the animation left it"), Rig.Pelvis(), FVector(-50, 0, 100), 1.e-2f);
	}
	Rig.MovePelvis(FVector(410, 0, 100));
	Rig.Run(1, true);
	TestEqual(TEXT("Under the performer, the way the animation faced"), Rig.Pelvis(), FVector(-50, 10, 100), 1.e-2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutEarlyReturnTest, "Open3DPuppet.DropOut.Animation.AReturnDuringTheBlendDoesNotSnap", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutEarlyReturnTest::RunTest(const FString& Parameters)
{
	PuppetDropOutTests::FRig Rig;
	Rig.Start({ EPuppetDropOut::BlendToAnimation, 0.0f, 1.0f });
	Rig.MovePelvis(FVector(50, 0, 100));
	Rig.Run(1, true);
	Rig.Input = Rig.Puppet.InputWith(TEXT("pelvis"), FTransform(FVector(-50, 0, 100)));
	Rig.Run(6, false);
	TestEqual(TEXT("Half way to the animation"), Rig.Pelvis(), FVector(0, 0, 100), 1.e-2f);

	// The fallback has moved on a frame by the next solve, so allow one frame of it.
	Rig.MovePelvis(FVector(300, 300, 100), 180.0);
	Rig.Run(1, true);
	TestTrue(TEXT("No snap"), FVector::Dist(Rig.Pelvis(), FVector(0, 0, 100)) < 20.0);
	Rig.Run(12, true);
	TestEqual(TEXT("Back where the performer was lost"), Rig.Pelvis(), FVector(50, 0, 100), 1.e-2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetDropOutOtherSlotTest, "Open3DPuppet.DropOut.Animation.OtherSlotsCarryOn", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetDropOutOtherSlotTest::RunTest(const FString& Parameters)
{
	PuppetDropOutTests::FRig Rig;
	Rig.Puppet.Asset->PerformerSlots = { TEXT("Body"), TEXT("Spine") };
	Rig.Spine.PerformerSlot = TEXT("Spine");
	PuppetTests::FPerformer Second(PuppetTests::Biped());
	Rig.Start();
	Rig.Puppet.Drive(1, Second);
	Rig.Puppet.Calibrate(1, Second);
	Rig.Puppet.Instance.SetDropOut(1, { EPuppetDropOut::BlendToAnimation, 0.0f, 0.5f });
	Second.SetLocalRotation(TEXT("spine_01"), PuppetTests::Rotation(FVector::XAxisVector, 40.0));
	Rig.Puppet.Drive(1, Second);
	Rig.Run(1, true);
	PuppetTests::TestRotation(*this, TEXT("The second performer bends the spine"), Rig.Rotation(TEXT("spine_03")), PuppetTests::Rotation(FVector::XAxisVector, 40.0));

	Rig.Puppet.Instance.SetPerformerPresent(1, false);
	Rig.Run(8, true);
	Rig.MovePelvis(FVector(50, 0, 100), 90.0);
	Rig.Run(1, true);
	TestEqual(TEXT("The body's performer still drives"), Rig.Pelvis(), FVector(50, 0, 100), 1.e-2f);
	PuppetTests::TestRotation(*this, TEXT("The spine is on the animation and turns with the body"), Rig.Rotation(TEXT("spine_03")), PuppetTests::Rotation(FVector::ZAxisVector, 90.0));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
