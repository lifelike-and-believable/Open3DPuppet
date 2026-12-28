# 0014: The graph node and the editor UI in separate modules

- **Status:** Proposed (pending maintainer sign-off)
- **Date:** 2026-12-28
- **Related:** [ADR 0002](0002-puppet-module-architecture.md) (decision item 5, the node), [ADR 0011](0011-physics-module-in-the-plugin.md), roadmap WP-9b

## Context

The plugin had one module for everything the editor needs, `Open3DPuppetEditor`, of type
`UncookedOnly`. It held the Puppet Solve graph node (`UAnimGraphNode_PuppetSolve`), the asset
factories and asset definitions, and the Puppet Session panel.

The two kinds of code need different module types (UE 5.8.4):

- `Editor` modules load only when the process runs as the editor (`GIsEditor`); `UncookedOnly`
  modules load whenever the build does not require cooked data
  (`Engine/Source/Runtime/Projects/Private/ModuleDescriptor.cpp:707` and `:724`). So the panel, the
  factories and the Slate and Property Editor modules they need also loaded when the uncooked
  editor ran as a game (`-game`), where there is no editor UI to show.
- A graph node may not move to an `Editor` module: the Blueprint compiler warns "K2 Nodes should
  only be defined in a Developer or UncookedOnly module" when the node's package is `EditorOnly`
  (`Engine/Source/Editor/UnrealEd/Private/Kismet2/BlueprintEditorUtils.cpp:4610`), and an animation
  Blueprint that uses the node could not find its class in a `-game` run.

The engine splits its own plugins the same way: `PhysicsControlUncookedOnly` and
`PhysicsControlEditor`, `ControlRigDeveloper` and `ControlRigEditor`, and Live Link's
`LiveLinkGraphNode`.

A class path contains its module's name (`/Script/<Module>.<Class>`), and an animation Blueprint
stores the path of each node's class. Module names are therefore cheapest to change before the
first public release.

## Decision drivers

1. Animation Blueprints with a Puppet Solve node load and compile without warnings, in the editor
   and in `-game`.
2. Editor UI loads only in the editor.
3. Animation Blueprints saved before the split keep working.
4. Few moved files, because other work is in progress on the same code.

## Options considered

### Option A: a new UncookedOnly module for the node; `Open3DPuppetEditor` becomes an Editor module (chosen)
- Pros: each part has the type it needs; one class changes its path; the panel, its public header
  and the tests that use them stay where they are.
- Cons: one more module; the node's old path needs a redirect.

### Option B: a new Editor module for the UI; `Open3DPuppetEditor` keeps the node
- Pros: the node's class path does not change, so no redirect.
- Cons: a module called `Editor` that holds everything except the editor UI; more files move, with
  the panel's public API and its tests.

### Option C: change the type of the one module to `Editor`
- Pros: one word.
- Cons: breaks driver 1, as the Context describes.

### Option D: leave it
- Pros: it works in the editor today.
- Cons: breaks driver 2, and becomes harder to change once users have saved Blueprints.

## Decision

1. `Open3DPuppetUncookedOnly` (type `UncookedOnly`) holds graph nodes and nothing else. A later
   graph node of the plugin goes there.
2. `Open3DPuppetEditor` (type `Editor`) holds editor UI: asset types, panels, details
   customizations.
3. `Config/DefaultOpen3DPuppet.ini` has a class redirect from the node's old path to its new one.
   The engine reads redirects from every plugin's own config file at start-up
   (`Engine/Source/Runtime/CoreUObject/Private/UObject/Obj.cpp`, `InitUObject`), as Live Link's
   `DefaultLiveLink.ini` does for its pose node. BuildPlugin does not copy `Config/` on its own
   (`Engine/Source/Programs/AutomationTool/Scripts/BuildPluginCommand.Automation.cs`,
   `FilterPluginFiles`), so `Config/FilterPlugin.ini` lists the file and `fab-package.py` fails on
   a config file that is not listed.
4. `check-runtime-editor-deps.py` enforces items 1 and 2: an `UncookedOnly` module may not depend on
   an editor UI module, and an `Editor` module may not declare a graph node.

## Consequences

- A Fab user or a CI run sees six modules in the repository and five in the Fab package.
- The redirect stays for as long as Blueprints saved before 1.0 may exist.
- Two automation tests check the node's package type and the redirect. CI runs them against the
  built package, so they also show that BuildPlugin copied the config file.

## Open questions for the maintainer

1. needs-verification: the split was written from the 5.8.4 source and has not been compiled or run.
   Needed: the CI build and tests, then an animation Blueprint saved before the split (such as the
   desk test plan's `ABP_PuppetTest`) opened and compiled in the editor, and run with `-game`.
