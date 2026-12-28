// Copyright 2026 Lifelike & Believable. All Rights Reserved.

using UnrealBuildTool;

// The AnimGraph node alone (ADR 0014). Type "UncookedOnly" in the .uplugin, so animation Blueprints
// that use it load wherever they are not cooked, -game included. Editor UI lives in Open3DPuppetEditor;
// Build/Scripts/check-runtime-editor-deps.py enforces both.
[SupportedTargetTypes(TargetType.Editor)]
public class Open3DPuppetUncookedOnly : ModuleRules
{
	public Open3DPuppetUncookedOnly(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// AnimGraph and BlueprintGraph: UAnimGraphNode_PuppetSolve and its UK2Node base, as the engine's
		// LiveLinkGraphNode module does for the Live Link Pose node.
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AnimGraph",
			"BlueprintGraph",
			"Core",
			"CoreUObject",
			"Engine",
			"LiveLinkInterface",
			"Open3DPuppet",
			"SlateCore",
			"UnrealEd"
		});
	}
}
