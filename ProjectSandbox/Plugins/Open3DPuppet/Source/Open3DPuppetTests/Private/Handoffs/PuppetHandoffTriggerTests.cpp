// Copyright 2026 Lifelike & Believable. All Rights Reserved.

// Hand-off triggers (ADR 0012): the cue Sequencer keys and the operator's input actions, each
// calling the actor's performance component.

#include "PuppetTestHarness.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/Actor.h"
#include "InputAction.h"
#include "InputTriggers.h"
#include "PuppetHandoffCueComponent.h"
#include "PuppetHandoffInputComponent.h"
#include "PuppetPerformanceComponent.h"
#include "Tests/AutomationCommon.h"

namespace PuppetHandoffTriggerTests
{
	const FName Body(TEXT("Body"));
	const FName Tail(TEXT("Tail"));

	/** A puppet's actor in a world of its own. */
	struct FStage
	{
		FStage()
		{
			World.CreateTestWorld(EWorldType::Game);
			Actor = World.GetTestWorld()->SpawnActor<AActor>();
		}

		template <typename ComponentType>
		ComponentType& Add()
		{
			return *NewObject<ComponentType>(Actor);
		}

		FTestWorldWrapper World;
		AActor* Actor = nullptr;
	};

	/** The operator's side: one binding on a new action, bound to an input component. */
	struct FOperator
	{
		FOperator(FStage& Stage, EPuppetHandoffOperation Operation, TArray<FName> Slots, float Duration)
			: Trigger(Stage.Add<UPuppetHandoffInputComponent>())
			, Input(Stage.Add<UEnhancedInputComponent>())
			, Action(NewObject<UInputAction>(Stage.Actor))
		{
			FPuppetHandoffInputBinding& Binding = Trigger.Bindings.AddDefaulted_GetRef();
			Binding.Action = Action;
			Binding.Operation = Operation;
			Binding.Slots = MoveTemp(Slots);
			Binding.Duration = Duration;
			Binding.Easing = EPuppetEasing::Linear;
			Trigger.BindActions(Input);
		}

		/** Raises Event on the action, as the player's input does. */
		void Raise(ETriggerEvent Event)
		{
			for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : Input.GetActionEventBindings())
			{
				if (Binding->GetAction() == Action && Binding->GetTriggerEvent() == Event)
				{
					Binding->Execute(FInputActionInstance(Action));
				}
			}
		}

		void PressAndRelease()
		{
			Raise(ETriggerEvent::Triggered);
			Raise(ETriggerEvent::Completed);
		}

		UPuppetHandoffInputComponent& Trigger;
		UEnhancedInputComponent& Input;
		UInputAction* Action;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetPerformerInControlTest, "Open3DPuppet.Handoffs.PerformanceComponent.PerformerInControlFollowsTheTarget", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetPerformerInControlTest::RunTest(const FString& Parameters)
{
	UPuppetPerformanceComponent* Performance = NewObject<UPuppetPerformanceComponent>();
	const FName Body = PuppetHandoffTriggerTests::Body;
	TestTrue(TEXT("A slot never mentioned"), Performance->IsPerformerInControl(Body));
	Performance->TransitionToAnimation(Body, 1.0f, EPuppetEasing::Linear);
	TestFalse(TEXT("On the way to the animation"), Performance->IsPerformerInControl(Body));
	Performance->AdvanceTransitions(1.0f);
	TestFalse(TEXT("With the animation"), Performance->IsPerformerInControl(Body));
	Performance->TransitionToPerformer(Body, 1.0f, EPuppetEasing::Linear);
	TestTrue(TEXT("On the way to the performer"), Performance->IsPerformerInControl(Body));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetRecentresFromAnimationTest, "Open3DPuppet.Handoffs.PerformanceComponent.RecentresOnlyFromTheAnimation", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetRecentresFromAnimationTest::RunTest(const FString& Parameters)
{
	UPuppetPerformanceComponent* Performance = NewObject<UPuppetPerformanceComponent>();
	const FName Body = PuppetHandoffTriggerTests::Body;
	Performance->TransitionToPerformer(Body, 1.0f, EPuppetEasing::Linear);
	Performance->AdvanceTransitions(1.0f);
	TestEqual(TEXT("The performer already had it"), Performance->GetRecentreCount(Body), 0);

	Performance->TransitionToAnimation(Body, 1.0f, EPuppetEasing::Linear);
	Performance->AdvanceTransitions(0.5f);
	Performance->TransitionToPerformer(Body, 1.0f, EPuppetEasing::Linear);
	TestEqual(TEXT("Turning a fade round"), Performance->GetRecentreCount(Body), 0);

	Performance->SetControlBlend(Body, 0.0f);
	Performance->TransitionToPerformer(Body, 1.0f, EPuppetEasing::Linear);
	TestEqual(TEXT("From the animation"), Performance->GetRecentreCount(Body), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetCueStartTest, "Open3DPuppet.Handoffs.Cue.StartsWhereItIsKeyed", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetCueStartTest::RunTest(const FString& Parameters)
{
	PuppetHandoffTriggerTests::FStage Stage;
	UPuppetPerformanceComponent& Performance = Stage.Add<UPuppetPerformanceComponent>();
	UPuppetHandoffCueComponent& Cue = Stage.Add<UPuppetHandoffCueComponent>();
	UPuppetHandoffCueComponent& TailCue = Stage.Add<UPuppetHandoffCueComponent>();
	Performance.SlotsStartingOnAnimation.Add(PuppetHandoffTriggerTests::Tail);
	Cue.PerformerControl = 0.0f;
	TailCue.Slots = { PuppetHandoffTriggerTests::Tail };

	Cue.ApplyPerformerControl();
	TestNearlyEqual(TEXT("Cuts to the animation"), Performance.GetControlBlend(PuppetHandoffTriggerTests::Body), 0.0f);
	TailCue.ApplyPerformerControl();
	TestNearlyEqual(TEXT("Replaces Slots Starting On Animation"), Performance.GetControlBlend(PuppetHandoffTriggerTests::Tail), 1.0f);
	TestEqual(TEXT("Starting under the performer is not a hand-off"), Performance.GetRecentreCount(PuppetHandoffTriggerTests::Tail), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetCueCurveTest, "Open3DPuppet.Handoffs.Cue.FollowsTheCurveAndRecentresOncePerHandOff", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetCueCurveTest::RunTest(const FString& Parameters)
{
	PuppetHandoffTriggerTests::FStage Stage;
	UPuppetPerformanceComponent& Performance = Stage.Add<UPuppetPerformanceComponent>();
	UPuppetHandoffCueComponent& Cue = Stage.Add<UPuppetHandoffCueComponent>();
	const FName Body = PuppetHandoffTriggerTests::Body;
	const FName Tail = PuppetHandoffTriggerTests::Tail;
	Cue.Slots = { Body, Tail };

	const auto Key = [&Cue](float Value)
	{
		Cue.PerformerControl = Value;
		Cue.ApplyPerformerControl();
	};
	Key(0.0f);
	TestEqual(TEXT("No re-centre yet"), Performance.GetRecentreCount(Body), 0);
	Key(0.25f);
	TestNearlyEqual(TEXT("On the curve"), Performance.GetControlBlend(Body), 0.25f);
	TestNearlyEqual(TEXT("Every slot of the cue"), Performance.GetControlBlend(Tail), 0.25f);
	TestEqual(TEXT("Leaving the animation re-centres"), Performance.GetRecentreCount(Body), 1);
	Key(1.0f);
	TestNearlyEqual(TEXT("At the performer"), Performance.GetControlBlend(Body), 1.0f);
	TestEqual(TEXT("Once per hand-off"), Performance.GetRecentreCount(Body), 1);
	Key(0.0f);
	TestEqual(TEXT("Going back does not re-centre"), Performance.GetRecentreCount(Body), 1);

	// The playhead jumps past the whole fade.
	Key(1.0f);
	TestNearlyEqual(TEXT("On the right side of the cue"), Performance.GetControlBlend(Body), 1.0f);
	TestEqual(TEXT("A jump re-centres too"), Performance.GetRecentreCount(Body), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetCueOverrideTest, "Open3DPuppet.Handoffs.Cue.LeavesAnOperatorsHandOffUntilTheCurveMoves", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetCueOverrideTest::RunTest(const FString& Parameters)
{
	PuppetHandoffTriggerTests::FStage Stage;
	UPuppetPerformanceComponent& Performance = Stage.Add<UPuppetPerformanceComponent>();
	UPuppetHandoffCueComponent& Cue = Stage.Add<UPuppetHandoffCueComponent>();
	const FName Body = PuppetHandoffTriggerTests::Body;
	Cue.PerformerControl = 0.0f;
	Cue.ApplyPerformerControl();

	Performance.TransitionToPerformer(Body, 0.0f, EPuppetEasing::Linear);
	Cue.ApplyPerformerControl();
	TestNearlyEqual(TEXT("The operator's hand-off holds on a flat curve"), Performance.GetControlBlend(Body), 1.0f);

	Cue.PerformerControl = 0.5f;
	Cue.ApplyPerformerControl();
	TestNearlyEqual(TEXT("The curve takes over when it moves"), Performance.GetControlBlend(Body), 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetCueNoPerformanceTest, "Open3DPuppet.Handoffs.Cue.WarnsOnceWithoutAPerformanceComponent", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetCueNoPerformanceTest::RunTest(const FString& Parameters)
{
	PuppetHandoffTriggerTests::FStage Stage;
	UPuppetHandoffCueComponent& Cue = Stage.Add<UPuppetHandoffCueComponent>();
	Cue.PerformerControl = 0.0f;
	AddExpectedMessage(TEXT("has no Puppet Performance component"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Cue.ApplyPerformerControl();
	Cue.ApplyPerformerControl();

	UPuppetPerformanceComponent& Performance = Stage.Add<UPuppetPerformanceComponent>();
	Cue.ApplyPerformerControl();
	TestNearlyEqual(TEXT("Applies once there is one"), Performance.GetControlBlend(PuppetHandoffTriggerTests::Body), 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetCueKeyableTest, "Open3DPuppet.Handoffs.Cue.SequencerWritesItDirectly", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetCueKeyableTest::RunTest(const FString& Parameters)
{
	const FProperty* Property = UPuppetHandoffCueComponent::StaticClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(UPuppetHandoffCueComponent, PerformerControl));
	if (!TestNotNull(TEXT("Performer Control"), Property))
	{
		return false;
	}
	TestTrue(TEXT("Keyable"), Property->HasAnyPropertyFlags(CPF_Interp));
	// Sequencer would call a function of this name instead, on every evaluation.
	TestNull(TEXT("No setter function"), UPuppetHandoffCueComponent::StaticClass()->FindFunctionByName(TEXT("SetPerformerControl")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetCueTickOrderTest, "Open3DPuppet.Handoffs.Cue.TicksBeforeThePuppet", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetCueTickOrderTest::RunTest(const FString& Parameters)
{
	PuppetHandoffTriggerTests::FStage Stage;
	USkeletalMeshComponent& Mesh = Stage.Add<USkeletalMeshComponent>();
	UPuppetHandoffCueComponent& Cue = Stage.Add<UPuppetHandoffCueComponent>();
	Stage.Add<UPuppetPerformanceComponent>().RegisterComponent();
	Mesh.RegisterComponent();
	Cue.RegisterComponent();
	if (!TestTrue(TEXT("Play began"), Stage.World.BeginPlayInTestWorld()))
	{
		return false;
	}
	TestTrue(TEXT("The mesh waits for the cue"), Mesh.PrimaryComponentTick.GetPrerequisites().Contains(FTickPrerequisite(&Cue, Cue.PrimaryComponentTick)));
	// A prerequisite in a later group would hold the mesh back to that group.
	TestTrue(TEXT("In the mesh's tick group"), Cue.PrimaryComponentTick.TickGroup.GetValue() == Mesh.PrimaryComponentTick.TickGroup.GetValue());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetInputToggleTest, "Open3DPuppet.Handoffs.Input.ToggleFiresOncePerPress", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetInputToggleTest::RunTest(const FString& Parameters)
{
	PuppetHandoffTriggerTests::FStage Stage;
	UPuppetPerformanceComponent& Performance = Stage.Add<UPuppetPerformanceComponent>();
	const FName Body = PuppetHandoffTriggerTests::Body;
	Performance.SlotsStartingOnAnimation.Add(Body);
	PuppetHandoffTriggerTests::FOperator Operator(Stage, EPuppetHandoffOperation::Toggle, { Body }, 1.0f);

	Operator.Raise(ETriggerEvent::Triggered);
	Performance.AdvanceTransitions(0.25f);
	// Held: the action triggers again every frame.
	Operator.Raise(ETriggerEvent::Triggered);
	Operator.Raise(ETriggerEvent::Triggered);
	TestTrue(TEXT("Still going to the performer"), Performance.IsPerformerInControl(Body));
	TestNearlyEqual(TEXT("The transition was not restarted"), Performance.GetControlBlend(Body), 0.25f);
	TestEqual(TEXT("One re-centre"), Performance.GetRecentreCount(Body), 1);

	// A second press during the fade turns it round.
	Operator.Raise(ETriggerEvent::Completed);
	Operator.Raise(ETriggerEvent::Triggered);
	TestFalse(TEXT("Back to the animation"), Performance.IsPerformerInControl(Body));

	Operator.Raise(ETriggerEvent::Canceled);
	Operator.Raise(ETriggerEvent::Triggered);
	TestTrue(TEXT("Canceled counts as letting go"), Performance.IsPerformerInControl(Body));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetInputSlotsTest, "Open3DPuppet.Handoffs.Input.ToggleKeepsSlotsTogether", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetInputSlotsTest::RunTest(const FString& Parameters)
{
	PuppetHandoffTriggerTests::FStage Stage;
	UPuppetPerformanceComponent& Performance = Stage.Add<UPuppetPerformanceComponent>();
	const FName Body = PuppetHandoffTriggerTests::Body;
	const FName Tail = PuppetHandoffTriggerTests::Tail;
	Performance.SlotsStartingOnAnimation.Add(Tail);
	PuppetHandoffTriggerTests::FOperator Operator(Stage, EPuppetHandoffOperation::Toggle, { Body, Tail }, 0.0f);

	Operator.PressAndRelease();
	TestNearlyEqual(TEXT("The first slot goes to the animation"), Performance.GetControlBlend(Body), 0.0f);
	TestNearlyEqual(TEXT("The second stays there"), Performance.GetControlBlend(Tail), 0.0f);
	Operator.PressAndRelease();
	TestNearlyEqual(TEXT("Both to the performer"), Performance.GetControlBlend(Body) + Performance.GetControlBlend(Tail), 2.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetInputOperationsTest, "Open3DPuppet.Handoffs.Input.EachOperation", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetInputOperationsTest::RunTest(const FString& Parameters)
{
	PuppetHandoffTriggerTests::FStage Stage;
	UPuppetPerformanceComponent& Performance = Stage.Add<UPuppetPerformanceComponent>();
	const FName Body = PuppetHandoffTriggerTests::Body;
	PuppetHandoffTriggerTests::FOperator ToAnimation(Stage, EPuppetHandoffOperation::ToAnimation, { Body }, 0.0f);
	PuppetHandoffTriggerTests::FOperator ToPerformer(Stage, EPuppetHandoffOperation::ToPerformer, { Body }, 0.0f);
	PuppetHandoffTriggerTests::FOperator Recentre(Stage, EPuppetHandoffOperation::Recentre, { Body }, 0.0f);

	ToAnimation.PressAndRelease();
	ToAnimation.PressAndRelease();
	TestNearlyEqual(TEXT("To Animation twice stays there"), Performance.GetControlBlend(Body), 0.0f);
	TestEqual(TEXT("No re-centre"), Performance.GetRecentreCount(Body), 0);
	ToPerformer.PressAndRelease();
	TestNearlyEqual(TEXT("To Performer"), Performance.GetControlBlend(Body), 1.0f);
	TestEqual(TEXT("Re-centred by the hand-off"), Performance.GetRecentreCount(Body), 1);
	Recentre.PressAndRelease();
	TestEqual(TEXT("Re-centre"), Performance.GetRecentreCount(Body), 2);
	TestNearlyEqual(TEXT("Re-centre leaves the blend"), Performance.GetControlBlend(Body), 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuppetInputNoActionTest, "Open3DPuppet.Handoffs.Input.SkipsABindingWithoutAnAction", OPEN3DPUPPET_TEST_FLAGS)
bool FPuppetInputNoActionTest::RunTest(const FString& Parameters)
{
	PuppetHandoffTriggerTests::FStage Stage;
	UPuppetHandoffInputComponent& Trigger = Stage.Add<UPuppetHandoffInputComponent>();
	UEnhancedInputComponent& Input = Stage.Add<UEnhancedInputComponent>();
	Trigger.Bindings.AddDefaulted();
	Trigger.BindActions(Input);
	TestEqual(TEXT("Nothing bound"), Input.GetActionEventBindings().Num(), 0);
	return true;
}

#endif
