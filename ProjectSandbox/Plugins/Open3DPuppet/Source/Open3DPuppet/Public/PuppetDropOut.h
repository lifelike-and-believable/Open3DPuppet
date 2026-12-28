// Copyright 2026 Lifelike & Believable. All Rights Reserved.

#pragma once

#include "UObject/ObjectMacros.h"

#include "PuppetDropOut.generated.h"

/** What a performer slot does while its live performer is lost (ADR 0013). */
UENUM(BlueprintType)
enum class EPuppetDropOut : uint8
{
	/** The slot's modules keep the performer's last pose until the performer is back. */
	HoldPose UMETA(DisplayName = "Hold Last Pose"),
	/** The last pose is held for Drop Out Hold Time, then the slot blends to the animation: the Puppet Solve node's Source pose. */
	BlendToAnimation UMETA(DisplayName = "Blend To Animation"),
};

/** A slot's drop-out settings, from its cast entry (FPuppetCastEntry). */
struct FPuppetDropOutSettings
{
	EPuppetDropOut Mode = EPuppetDropOut::HoldPose;
	/** With BlendToAnimation, seconds the last pose is held first. */
	float HoldTime = 1.0f;
	/** Seconds each blend takes: to the animation, and back to a performer who returns. 0 cuts. */
	float BlendTime = 1.0f;
};
