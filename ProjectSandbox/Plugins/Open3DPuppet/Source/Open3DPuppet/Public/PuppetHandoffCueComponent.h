// Copyright 2026 Lifelike & Believable. All Rights Reserved.

#pragma once

#include "Components/ActorComponent.h"
#include "Misc/Optional.h"

#include "PuppetHandoffCueComponent.generated.h"

/**
 * Hands performer slots over from Sequencer (ADR 0012). Put it on the puppet's actor beside the
 * Puppet Performance component and key Performer Control: 0 is the animation, 1 the performer, and
 * the curve between two keys is the fade. Slots that hand over at different times each need a cue
 * component of their own.
 */
UCLASS(ClassGroup = (Animation), meta = (BlueprintSpawnableComponent, DisplayName = "Puppet Hand-off Cue"))
class OPEN3DPUPPET_API UPuppetHandoffCueComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPuppetHandoffCueComponent();

	/** The performer slots this cue hands over, as named in the puppet asset. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puppet|Performance")
	TArray<FName> Slots = { FName(TEXT("Body")) };

	/**
	 * Who drives the slots: 0 the animation, 1 the performer. Key it in Sequencer. Rising from 0
	 * re-centres the puppet where the animation left it, as Transition To Performer does. Only a
	 * change is applied, so while it stays the same an operator or a Blueprint can hand the slots
	 * over too. Its value when play starts replaces Slots Starting On Animation for these slots.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Interp, Category = "Puppet|Performance", meta = (ClampMin = "0", ClampMax = "1"))
	float PerformerControl = 1.0f;

	/** Passes a change of Performer Control to the actor's Puppet Performance component. TickComponent calls it. */
	void ApplyPerformerControl();

	//~ UActorComponent interface
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	//~ End of UActorComponent interface

private:
	/** The value last passed on; unset until the first. */
	TOptional<float> AppliedControl;
	bool bWarnedNoPerformance = false;
};
