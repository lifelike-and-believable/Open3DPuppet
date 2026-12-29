// Copyright 2026 Lifelike & Believable. All Rights Reserved.

#include "PuppetHandoffInputComponent.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputTriggers.h"
#include "Kismet/GameplayStatics.h"
#include "Open3DPuppetLog.h"
#include "PuppetPerformanceComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PuppetHandoffInputComponent)

void UPuppetHandoffInputComponent::BindActions(UEnhancedInputComponent& Input)
{
	Held.Init(false, Bindings.Num());
	for (int32 Index = 0; Index < Bindings.Num(); ++Index)
	{
		if (const UInputAction* Action = Bindings[Index].Action)
		{
			// An action without a Pressed trigger triggers every frame it is held; an action that
			// goes back to waiting before it is let go ends in Canceled, not Completed.
			Input.BindAction(Action, ETriggerEvent::Triggered, this, &UPuppetHandoffInputComponent::OnTriggered, Index);
			Input.BindAction(Action, ETriggerEvent::Completed, this, &UPuppetHandoffInputComponent::OnReleased, Index);
			Input.BindAction(Action, ETriggerEvent::Canceled, this, &UPuppetHandoffInputComponent::OnReleased, Index);
		}
	}
}

void UPuppetHandoffInputComponent::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	const ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	if (!LocalPlayer)
	{
		UE_LOG(LogOpen3DPuppet, Warning, TEXT("%s: no local player to take input from, so its hand-off actions do nothing."), *GetPathName());
		return;
	}
	if (!GetOwner()->FindComponentByClass<UPuppetPerformanceComponent>())
	{
		UE_LOG(LogOpen3DPuppet, Warning, TEXT("%s: the actor has no Puppet Performance component, so its hand-off actions do nothing."), *GetPathName());
	}

	PlayerInput = NewObject<UEnhancedInputComponent>(GetOwner());
	PlayerInput->RegisterComponent();
	BindActions(*PlayerInput);
	Controller->PushInputComponent(PlayerInput);
	Player = Controller;

	// Added once and left on the player: another puppet or the project may use the same context,
	// and it goes with the player controller.
	UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (MappingContext && Subsystem && !Subsystem->HasMappingContext(MappingContext))
	{
		Subsystem->AddMappingContext(MappingContext, MappingPriority);
	}
}

void UPuppetHandoffInputComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PlayerInput)
	{
		if (APlayerController* Controller = Player.Get())
		{
			Controller->PopInputComponent(PlayerInput);
		}
		PlayerInput->DestroyComponent();
		PlayerInput = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UPuppetHandoffInputComponent::OnTriggered(int32 Index)
{
	// Bindings can be edited while playing; the actions stay as they were bound at Begin Play.
	if (Held[Index] || !Bindings.IsValidIndex(Index))
	{
		return;
	}
	Held[Index] = true;

	const FPuppetHandoffInputBinding& Binding = Bindings[Index];
	const AActor* Owner = GetOwner();
	UPuppetPerformanceComponent* Performance = Owner ? Owner->FindComponentByClass<UPuppetPerformanceComponent>() : nullptr;
	if (!Performance || Binding.Slots.IsEmpty())
	{
		return;
	}

	const bool bToPerformer = Binding.Operation == EPuppetHandoffOperation::ToPerformer
		|| (Binding.Operation == EPuppetHandoffOperation::Toggle && !Performance->IsPerformerInControl(Binding.Slots[0]));
	for (const FName Slot : Binding.Slots)
	{
		if (Binding.Operation == EPuppetHandoffOperation::Recentre)
		{
			Performance->Recentre(Slot);
		}
		else if (bToPerformer)
		{
			Performance->TransitionToPerformer(Slot, Binding.Duration, Binding.Easing);
		}
		else
		{
			Performance->TransitionToAnimation(Slot, Binding.Duration, Binding.Easing);
		}
	}
}

void UPuppetHandoffInputComponent::OnReleased(int32 Index)
{
	Held[Index] = false;
}
