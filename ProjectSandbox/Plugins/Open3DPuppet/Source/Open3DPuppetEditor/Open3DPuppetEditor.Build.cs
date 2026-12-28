// Copyright 2026 Lifelike & Believable. All Rights Reserved.

using UnrealBuildTool;

// Editor UI: the asset types and the Puppet Session panel (ADR 0002). Type "Editor" in the .uplugin,
// so it loads only in the editor; the AnimGraph node is in Open3DPuppetUncookedOnly (ADR 0014).
// Runtime modules never depend on this module; Build/Scripts/check-runtime-editor-deps.py enforces it.
[SupportedTargetTypes(TargetType.Editor)]
public class Open3DPuppetEditor : ModuleRules
{
	public Open3DPuppetEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// AssetDefinition: how the Content Browser shows the plugin's asset types. Slate, PropertyEditor
		// and WorkspaceMenuStructure: the Puppet Session panel.
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AssetDefinition",
			"Core",
			"PropertyEditor",
			"Slate",
			"SlateCore",
			"WorkspaceMenuStructure",
			"CoreUObject",
			"Engine",
			"LiveLinkInterface",
			"UnrealEd",
			"Open3DPuppet"
		});
	}
}
