// Copyright 2026 Lifelike & Believable. All Rights Reserved.

#include "PuppetModules/PuppetModule_Eyes.h"

#include "PuppetBoneOffset.h"
#include "PuppetPerformerPose.h"
#include "PuppetPose.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PuppetModule_Eyes)

namespace PuppetModuleEyes
{
	/** ARKit's eye-look curves, in the order the solver reads them. */
	enum EGazeCurve : int32 { InLeft, OutLeft, UpLeft, DownLeft, InRight, OutRight, UpRight, DownRight, NumGazeCurves };

	const TCHAR* const GazeCurveNames[NumGazeCurves] = {
		TEXT("eyeLookInLeft"), TEXT("eyeLookOutLeft"), TEXT("eyeLookUpLeft"), TEXT("eyeLookDownLeft"),
		TEXT("eyeLookInRight"), TEXT("eyeLookOutRight"), TEXT("eyeLookUpRight"), TEXT("eyeLookDownRight"),
	};

	class FSolver : public TPuppetModuleSolver<UPuppetModule_Eyes>
	{
	public:
		using TPuppetModuleSolver<UPuppetModule_Eyes>::TPuppetModuleSolver;

		virtual bool Bind(const FPuppetBindContext& Context, FString& OutError) override
		{
			const FName PuppetEyes[2] = { Settings.PuppetLeftEye, Settings.PuppetRightEye };
			for (int32 Eye = 0; Eye < 2; ++Eye)
			{
				Bones[Eye] = Context.Puppet.FindBone(PuppetEyes[Eye]);
				if (Bones[Eye] == INDEX_NONE)
				{
					OutError = FString::Printf(TEXT("the puppet has no bone '%s'"), *PuppetEyes[Eye].ToString());
					return false;
				}
				References[Eye] = PuppetBoneOffset::ReferenceLocal(Context.Puppet, Bones[Eye]);
			}
			YawAxis = Settings.YawAxis.GetSafeNormal();
			PitchAxis = Settings.PitchAxis.GetSafeNormal();
			if (YawAxis.IsZero() || PitchAxis.IsZero())
			{
				OutError = TEXT("the yaw or pitch axis is zero");
				return false;
			}

			Input = Settings.Input;
			if (Input == EPuppetEyeInput::Curves)
			{
				for (int32 Curve = 0; Curve < NumGazeCurves; ++Curve)
				{
					Curves[Curve] = Context.Performer.FindCurve(GazeCurveNames[Curve]);
					if (Curves[Curve] == INDEX_NONE)
					{
						OutError = FString::Printf(TEXT("the performer has no curve '%s'"), GazeCurveNames[Curve]);
						return false;
					}
				}
			}
			else
			{
				const FName PerformerEyes[2] = { Settings.PerformerLeftEye, Settings.PerformerRightEye };
				for (int32 Eye = 0; Eye < 2; ++Eye)
				{
					Joints[Eye] = Context.Performer.FindJoint(PerformerEyes[Eye]);
					if (Joints[Eye] == INDEX_NONE)
					{
						OutError = FString::Printf(TEXT("the performer has no joint '%s'"), *PerformerEyes[Eye].ToString());
						return false;
					}

					const FQuat Reference = Context.Puppet.GetReferenceComponent(Bones[Eye]).GetRotation();
					const FVector Yaw = Reference.RotateVector(YawAxis);
					const FVector Pitch = Reference.RotateVector(PitchAxis);
					FGazeFrame& Frame = Frames[Eye];
					Frame.Forward = (Yaw ^ Pitch).GetSafeNormal();
					if (Frame.Forward.IsZero())
					{
						OutError = TEXT("the yaw and pitch axes are parallel");
						return false;
					}
					Frame.YawSide = Yaw ^ Frame.Forward;
					Frame.PitchSide = Pitch ^ Frame.Forward;
				}
			}
			return true;
		}

		virtual void Solve(FPuppetSolveContext& Context) override
		{
			// Degrees per eye, left then right, about the eye bone's Yaw Axis and Pitch Axis.
			double Yaw[2];
			double Pitch[2];
			if (Input == EPuppetEyeInput::Curves)
			{
				// Looking left is the left eye looking out and the right eye looking in.
				Yaw[0] = Look(Context, OutLeft, InLeft) * Settings.MaxYaw;
				Yaw[1] = Look(Context, InRight, OutRight) * Settings.MaxYaw;
				Pitch[0] = Look(Context, UpLeft, DownLeft) * Settings.MaxPitch;
				Pitch[1] = Look(Context, UpRight, DownRight) * Settings.MaxPitch;
			}
			else
			{
				const double MaxYaw = Settings.MaxYaw;
				const double MaxPitch = Settings.MaxPitch;
				for (int32 Eye = 0; Eye < 2; ++Eye)
				{
					// Where the performer's eye has turned the puppet eye's gaze line since calibration, relative to the head.
					const FGazeFrame& Frame = Frames[Eye];
					const FVector Gaze = Context.GetJointDeltaInParent(Joints[Eye]).RotateVector(Frame.Forward);
					const double Ahead = Gaze | Frame.Forward;
					const double Side = Gaze | Frame.YawSide;
					Yaw[Eye] = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Side, Ahead)), -MaxYaw, MaxYaw);
					Pitch[Eye] = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Gaze | Frame.PitchSide, FMath::Sqrt(Side * Side + Ahead * Ahead))), -MaxPitch, MaxPitch);
				}
			}

			const double SharedYaw = 0.5 * (Yaw[0] + Yaw[1]);
			const double SharedPitch = 0.5 * (Pitch[0] + Pitch[1]);
			for (int32 Eye = 0; Eye < 2; ++Eye)
			{
				const double EyeYaw = FMath::Lerp(Yaw[Eye], SharedYaw, static_cast<double>(Settings.Convergence));
				const double EyePitch = FMath::Lerp(Pitch[Eye], SharedPitch, static_cast<double>(Settings.Convergence));
				const FQuat Turn = FQuat(YawAxis, FMath::DegreesToRadians(EyeYaw)) * FQuat(PitchAxis, FMath::DegreesToRadians(EyePitch));
				PuppetBoneOffset::Apply(Context.Puppet, Bones[Eye], References[Eye], Turn, FVector::ZeroVector, Context.Weight);
			}
		}

	private:
		/**
		 * The puppet eye's gaze line at rest and the directions its positive yaw and pitch turn it
		 * towards, in component space, so the gaze reads the same whichever way the puppet faces.
		 */
		struct FGazeFrame
		{
			FVector Forward = FVector::ZeroVector;
			FVector YawSide = FVector::ZeroVector;
			FVector PitchSide = FVector::ZeroVector;
		};

		/** One direction's curve minus the opposite one's, from neutral, within -1 to 1. */
		double Look(const FPuppetSolveContext& Context, EGazeCurve Towards, EGazeCurve Away) const
		{
			return FMath::Clamp(static_cast<double>(Context.GetCurveDelta(Curves[Towards]) - Context.GetCurveDelta(Curves[Away])), -1.0, 1.0);
		}

		EPuppetEyeInput Input = EPuppetEyeInput::Curves;
		int32 Bones[2] = { INDEX_NONE, INDEX_NONE };
		FTransform References[2];
		int32 Joints[2] = { INDEX_NONE, INDEX_NONE };
		FGazeFrame Frames[2];
		int32 Curves[NumGazeCurves] = {};
		FVector YawAxis = FVector::DownVector;
		FVector PitchAxis = FVector(0.0, -1.0, 0.0);
	};
}

TUniquePtr<FPuppetModuleSolver> UPuppetModule_Eyes::CreateSolver() const
{
	return MakeUnique<PuppetModuleEyes::FSolver>(*this);
}
