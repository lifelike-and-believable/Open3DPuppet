// Copyright 2026 Lifelike & Believable. All Rights Reserved.

#include "PuppetHandoffCueComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Math/UnrealMathUtility.h"
#include "Open3DPuppetLog.h"
#include "PuppetPerformanceComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PuppetHandoffCueComponent)

UPuppetHandoffCueComponent::UPuppetHandoffCueComponent()
{
	// Polled, not a setter: Sequencer writes a property that has no setter straight to memory, and
	// so does its Restore State, so the tick is the one place that sees every change.
	PrimaryComponentTick.bCanEverTick = true;
	bTickInEditor = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UPuppetHandoffCueComponent::ApplyPerformerControl()
{
	const float Control = FMath::Clamp(PerformerControl, 0.0f, 1.0f);
	if (AppliedControl.IsSet() && AppliedControl.GetValue() == Control)
	{
		return;
	}

	const AActor* Owner = GetOwner();
	UPuppetPerformanceComponent* Performance = Owner ? Owner->FindComponentByClass<UPuppetPerformanceComponent>() : nullptr;
	if (!Performance)
	{
		if (!bWarnedNoPerformance)
		{
			bWarnedNoPerformance = true;
			UE_LOG(LogOpen3DPuppet, Warning, TEXT("%s: the actor has no Puppet Performance component, so its hand-off cue does nothing."), *GetPathName());
		}
		return;
	}

	const bool bHandsToPerformer = AppliedControl.IsSet() && AppliedControl.GetValue() == 0.0f;
	for (const FName Slot : Slots)
	{
		if (bHandsToPerformer)
		{
			Performance->Recentre(Slot);
		}
		Performance->SetControlBlend(Slot, Control);
	}
	AppliedControl = Control;
}

void UPuppetHandoffCueComponent::BeginPlay()
{
	Super::BeginPlay();
	// Puppet Solve reads the control blend when its mesh ticks, so a later cue would show a frame of the wrong side.
	GetOwner()->ForEachComponent<USkeletalMeshComponent>(false, [this](USkeletalMeshComponent* Mesh)
	{
		Mesh->AddTickPrerequisiteComponent(this);
	});
}

void UPuppetHandoffCueComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ApplyPerformerControl();
}
