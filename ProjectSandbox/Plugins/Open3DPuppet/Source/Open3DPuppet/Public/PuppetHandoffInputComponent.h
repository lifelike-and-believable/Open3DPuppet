// Copyright 2026 Lifelike & Believable. All Rights Reserved.

#pragma once

#include "Components/ActorComponent.h"
#include "PuppetEasing.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "PuppetHandoffInputComponent.generated.h"

class APlayerController;
class UEnhancedInputComponent;
class UInputAction;
class UInputMappingContext;

/** What an operator's input action does to a performer slot (ADR 0012). */
UENUM(BlueprintType)
enum class EPuppetHandoffOperation : uint8
{
	/** To the performer, or back to the animation if the performer has the slot or is on the way to it. */
	Toggle,
	/** To the performer, from where the animation left the puppet. */
	ToPerformer UMETA(DisplayName = "To Performer"),
	/** Back to the animation. */
	ToAnimation UMETA(DisplayName = "To Animation"),
	/** Moves the puppet to where the animation is, then converges on the performer, without a hand-off. */
	Recentre UMETA(DisplayName = "Re-centre"),
};

/** One input action and the hand-off it triggers (ADR 0012). */
USTRUCT(BlueprintType)
struct OPEN3DPUPPET_API FPuppetHandoffInputBinding
{
	GENERATED_BODY()

	/** The Enhanced Input action. It fires once each time it triggers, so a Hold trigger on it guards against an accidental press. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hand-off")
	TObjectPtr<UInputAction> Action;

	/** What the action does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hand-off")
	EPuppetHandoffOperation Operation = EPuppetHandoffOperation::Toggle;

	/** The performer slots it acts on, as named in the puppet asset. Toggle takes them all where it takes the first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hand-off")
	TArray<FName> Slots = { FName(TEXT("Body")) };

	/** How long the hand-off takes, in seconds; 0 is a cut. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hand-off", meta = (ClampMin = "0", EditCondition = "Operation != EPuppetHandoffOperation::Recentre", EditConditionHides))
	float Duration = 1.0f;

	/** The shape of the fade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hand-off", meta = (EditCondition = "Operation != EPuppetHandoffOperation::Recentre", EditConditionHides))
	EPuppetEasing Easing = EPuppetEasing::EaseInOut;
};

/**
 * Lets an operator hand performer slots over with Enhanced Input actions: a key, a gamepad button
 * or a foot pedal that sends keys (ADR 0012). Put it on the puppet's actor beside the Puppet
 * Performance component. It listens to the first local player from Begin Play, so it works in Play
 * In Editor and in a running game; in the editor without play, use the Puppet Session panel.
 */
UCLASS(ClassGroup = (Animation), meta = (BlueprintSpawnableComponent, DisplayName = "Puppet Hand-off Input"))
class OPEN3DPUPPET_API UPuppetHandoffInputComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** The input actions and what each does. Read when play starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puppet|Performance")
	TArray<FPuppetHandoffInputBinding> Bindings;

	/** Maps keys to the actions; added to the player when play starts. Leave it empty if the project adds the mapping itself. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puppet|Performance")
	TObjectPtr<UInputMappingContext> MappingContext;

	/** The mapping context's priority. A higher one wins when two contexts map the same key. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puppet|Performance")
	int32 MappingPriority = 0;

	/** Binds every action in Bindings on Input. BeginPlay calls it. */
	void BindActions(UEnhancedInputComponent& Input);

	//~ UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	//~ End of UActorComponent interface

private:
	void OnTriggered(int32 Index);
	void OnReleased(int32 Index);

	/** This component's own place on the player's input stack, so the actor's and the pawn's input stay as they are. */
	UPROPERTY(Transient)
	TObjectPtr<UEnhancedInputComponent> PlayerInput;

	TWeakObjectPtr<APlayerController> Player;

	/** Indexed like Bindings: the action has fired and has not been released since. */
	TArray<bool> Held;
};
