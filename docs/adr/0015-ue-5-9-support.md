# 0015: Supported engine versions (UE 5.8 and 5.9)

- **Status:** Accepted (maintainer sign-off 2026-12-28)
- **Date:** 2026-12-28
- **Related:** WP-22. Amends [ADR 0001](0001-platform-and-engine-scope.md) decision 1 (engines) and decision 4 (Target.cs settings), as decision 1 asks for each new engine version. Win64 only stays. Follows Open3DBroadcast ADR 0014 (two engine versions at a time) and ADR 0019 (UE 5.8 and 5.9).

## Context

- Epic released UE 5.9 on 2026-12-10 (Open3DBroadcast ADR 0019).
- ADR 0001 decision 1 says a new minor version is added in its own ADR, with its Target.cs
  settings under `#if UE_5_<n>_OR_LATER`, and that the oldest is dropped once two are supported.
  Only UE 5.8 is supported today, so adding 5.9 drops nothing.
- CI builds and tests on UE 5.8 only, and the Fab source zip carries no `EngineVersion`
  (`.github/workflows/ci.yml` and `Build/Scripts/fab-package.py` at `b0f8566`).
- The shared runner has UE 5.9: Open3DBroadcast's UE 5.9 jobs passed on it on 2026-12-26 and
  2026-12-27, with MSVC 14.50.
- The Puppet UE job took 2 to 4 minutes in recent runs, so a second engine costs the shared
  runner little.
- **Nothing in this plugin has been compiled or tested on UE 5.9 yet.** The runner is the
  maintainer's desktop, in use when this was written.

## Decision drivers

1. Users on the current engine can install the plugin from Fab.
2. One source tree, no per-engine branches.
3. A break on either engine shows on the pull request that causes it.
4. Time on the one shared runner.

## Options considered

### Option A: UE 5.8 only
- Pros: no work, half the runner time.
- Cons: users on the current engine cannot install the plugin; every engine change arrives at once
  when 5.9 is added later.

### Option B: both engines, with a reduced UE 5.9 job
- Pros: less runner time. Open3DBroadcast's pull requests do this, because its full job is long, and
  its nightly builds both in full.
- Cons: this repository has no nightly, so what the reduced job leaves out would run nowhere.

### Option C: both engines in full on every pull request
- Pros: each engine's package, tests and Fab zip are checked by the same job.
- Cons: twice the runner time, still minutes.

## Decision

Option C.

1. **Engines:** UE 5.8 and UE 5.9, Win64 only. When the next minor version ships, it is added and
   5.8 dropped, in an ADR of its own.
2. **Main development engine:** UE 5.8. `ProjectSandbox.uproject` stays associated with it, so
   assets saved in the host project open in both engines.
3. **Target.cs:** `BuildSettingsVersion.V8` and `EngineIncludeOrderVersion.Unreal5_9` under
   `#if UE_5_9_OR_LATER`, otherwise `V7` and `Unreal5_8` (rule OP-001).
4. **CI:** the UE job runs once per engine: BuildPlugin with warnings as errors, the automation
   tests with the same floor, then BuildPlugin on that engine's Fab zip. A failure on one engine
   does not stop the other. Each job first checks that the engine's `Build.version` is the expected
   version and prints its changelist, because a 5.9 preview also calls itself 5.9.0.
5. **Fab:** one source zip per engine. The zips differ only in the `.uplugin`'s `EngineVersion`,
   which `fab-package.py --engine-version` stamps as `X.Y.0`. The source `.uplugin` still carries
   none (rule OP-005).
6. **Code:** one tree. Code that compiles cleanly on both engines is preferred to a guard. Where a
   guard is needed, use `UE_VERSION_OLDER_THAN` or `UE_VERSION_NEWER_THAN_OR_EQUAL` from
   `Misc/EngineVersionComparison.h`, with a comment naming the engine change. No guard is known to
   be needed yet, so no compatibility header is added.

UE 6 is out of scope.

## Consequences

- Every non-draft pull request takes the shared runner for two UE jobs instead of one.
- An engine API may be used only if both engines have it, or behind a guard.
- Local work on UE 5.9 needs a git worktree of its own, because `Binaries/` and `Intermediate/` are
  per-engine output.
- Each release has one Fab zip per engine to upload.
- CI builds the plugin in throwaway host projects, so the `ProjectSandbox` Target.cs files are
  compiled only by a local build.

## Open questions for the maintainer

1. **needs-verification:** the plugin builds without warnings and passes its tests on UE 5.9. The
   first CI run of WP-22 answers this.
   - The engine calls that could not be checked against 5.9 are listed in WP-22's pull request.
   - UE 5.9 editor builds are reported to warn on a `double` constant passed as a `float` (C4305),
     which would fail the build. A search of the tests' tolerances found none.
2. **needs-verification:** `ProjectSandboxEditor` builds on UE 5.9 with the new Target.cs settings.
   Open3DBroadcast's host project uses the same ones.
3. **needs-verification:** the Fab listing form offers UE 5.9 and takes one zip per engine.
