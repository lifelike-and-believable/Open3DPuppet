---
id: OP-001
title: Target.cs build settings (UE 5.8 and 5.9)
level: SHOULD
scope: project
paths: ["**/*.Target.cs"]
verified-by: [review]
targets-failure: project-decision
observed-on: []
rationale: The project supports UE 5.8 and 5.9 (ADR 0015), so each engine gets its own pinned settings rather than Latest; replaces UE-006.
---
In every `*.Target.cs`, set `DefaultBuildSettings = BuildSettingsVersion.V8;` and `IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;` under `#if UE_5_9_OR_LATER`, and `BuildSettingsVersion.V7` and `EngineIncludeOrderVersion.Unreal5_8` under `#else` (ADR 0015). UnrealBuildTool defines `UE_5_<n>_OR_LATER` up to its own minor version. When a later engine is added to the supported set, add its settings the same way in the ADR's PR. Build with the commands in AGENTS.md.
