// Copyright 2026 Lifelike & Believable. All Rights Reserved.

using UnrealBuildTool;

public class ProjectSandboxEditorTarget : TargetRules
{
	public ProjectSandboxEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		// The settings of the engine that builds (ADR 0015: UE 5.8 and 5.9, rule OP-001);
		// UnrealBuildTool defines UE_5_<n>_OR_LATER up to its own minor version.
#if UE_5_9_OR_LATER
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
#else
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
#endif

		ExtraModuleNames.Add("ProjectSandbox");
	}
}
