# Roadmap

Work packages (WPs) in the order they are planned. One WP per pull request, branched from
`develop` (AGENTS.md). The design is in [`docs/design/overview.md`](../design/overview.md).

| WP | Scope | Depends on | Status |
|---|---|---|---|
| WP-0 | Foundation: conventions, CI checks, design overview, ADRs 0001 to 0005, host project, plugin skeleton | | Done (#1) |
| WP-1 | Solver core (performer pose, calibration, puppet pose, retarget math), module contract, Root, Chain and Two-bone limb modules, Puppet Solve AnimGraph node reading Live Link, calibration subsystem, solver tests, module authoring guide | WP-0, ADRs 0002 to 0004 | Done (#2) |
| WP-9a | UE build and test CI on the shared self-hosted runner | WP-1 | Done (#3) |
| WP-11 | Curves in the pipeline (ADR 0006): performer curves, Basic-role (curve-only) subjects, neutral calibration of curves, puppet output curves, parent-relative joint deltas | WP-1, ADR 0006 | Done (#8) |
| WP-12 | Digits module: fingers to toes, talons and feathers; derived finger-curl curves | WP-11 | Done (#13, #14; ADR 0009) |
| WP-13 | Face modules: curve to bone, curve remap, eyes | WP-11 | Done (#15) |
| WP-14 | Solver dynamics (ADR 0007, Tier 1): world motion in the solve context, `PuppetDynamics` (fixed-step integrator, spring-dampers, constrained chains, collision shapes), Physics Weight | WP-11 | Done (#18) |
| WP-4 | Digitigrade leg module (Wolf front and hind legs) | WP-1 | Done (#16) |
| WP-5 | Tail and dynamic chain module: springs, input mix (Wolf tail, ears, mane; Eagle tail fan, feathers) | WP-14 | Done (#19) |
| WP-15 | Engine physics hand-off (ADR 0007, Tier 2; ADR 0011): `Open3DPuppetPhysics` module, Physics Region module, Rigid Body With Control parameters from curves, setup guide | WP-11 | Done (#36) |
| WP-6 | Wing module (Eagle) | WP-12 | Done (#20) |
| WP-16 | Hand-offs (ADR 0008): control blend per slot, `UPuppetPerformanceComponent` transitions with easing, root anchoring that converges on the performer's position (by time, while moving), manual re-centre | WP-1 | Done (#9) |
| WP-17 | Hand-off triggers (ADR 0012): Sequencer cue and input action, for 1.0; Remote Control and performer gesture later | WP-16 | Sequencer cue and input action written, not yet built or tested; the rest planned |
| WP-3 | Performer clips as a cast source (ADR 0008): AnimSequence playback (rate, loop, start, time pin), calibration from a frame, re-solving a recorded take. Not needed for the show's entrances, which are creature clips | WP-1 | Done (#21) |
| WP-M1 | Wolf: puppet asset, profiles and calibration for the show's capture setup, run-in entrance (a clip authored on the Wolf) and hand-off; live session at the desk | WP-4, WP-5, WP-12, WP-13, WP-15, WP-16 | Planned |
| WP-M2 | Eagle: puppet asset, profiles and calibration, fly-in entrance (a clip authored on the Eagle) and hand-off; live session at the desk | WP-5, WP-6, WP-12, WP-13, WP-15, WP-16 | Planned |
| WP-2 | Calibration and profiles in the editor: calibrate button, save calibrations to assets, choice of reference pose, profile auto-mapping by name | WP-1 | Done (#24, #25, #26) |
| WP-7 | Prop-driven module (Live Link Transform role) and a multi-performer sample | WP-1 | Done (#28) |
| WP-8 | Setup assistant (finds chains, proposes modules), bone pickers bound to the target mesh, a session control panel | WP-1 | Done (#29, #30, #31, #33) |
| WP-9 | Fab readiness as Open3DBroadcast: packaging script (`fab-package.py`), exclusion lists, icon | WP-1 | Done (#34) |
| WP-9b | Fab readiness for 1.0: the graph node and the editor UI in separate modules (ADR 0014), the release descriptor, the 1.0 changelog section | WP-9 | In review |
| WP-10 | Control Rig adapter module (ADR 0010) | WP-1 | Done (#35) |
| WP-18 | Fan module: spreads a fan of sibling bones (the Eagle's tail feathers) from the bend of performer joints, averaged (the Eagle's elbows, so the tail opens as the wings spread); feathers from the middle outwards, spread angle, input range, smoothing; tests and a desk test step | WP-1 | Done (#42) |
| WP-22 | UE 5.9 beside UE 5.8 (ADR 0015): CI build and tests on both engines, per-engine Target.cs settings, one Fab source zip per engine | WP-9a, WP-9 | In review; not yet built on UE 5.9 |
| WP-20 | Performer drop-out (ADR 0013): hold the last pose or blend to the animation, per cast entry; the return without a jump; the loss logged and shown in the Puppet Session panel | WP-16 | In review |

Work packages are listed in the order they are planned. The Wolf and Eagle (design overview §10)
set that order: curves, digits and face first, because both characters use them, then the
anatomy modules each needs, and the entrances (clip, then hand-off to the performer). WP-2 can move
ahead when a session needs it.

## Next

Items that need a person at the desk or a maintainer decision. The maintainer's priority
(2026-10-27): user tests of each implemented feature, with recorded mannequin motion first, then
live with a Rokoko suit, before the production setup of WP-M1 and WP-M2. The Wolf and the Eagle
are test meshes for now. The [desk test plan](../guides/desk-test-plan.md) has the steps: parts
1 to 8 for WP-2, WP-3, WP-7 and WP-8, parts 9 to 18 for each module with recorded motion, part 19
live.

- WP-9b: ADR 0014 sign-off; the first UE build and test run of the split; then, at the desk, an
  animation Blueprint saved before it (the desk test plan's `ABP_PuppetTest`) opened, compiled and
  run with `-game`, and the Fab zip installed into a clean project under
  `Engine/Plugins/Marketplace`.
- Before the 1.0 submission, from the maintainer: whether 1.0 is marked Beta, the Fab listing
  (text, price tiers, media, category and tags) and the listing's address for the descriptor, a
  sample with content (Fab asks code plugins for a `Content` folder, and the plugin has none), and
  the live Fab technical requirements checked in a browser.
- WP-22: the first build and tests on UE 5.9 (needs the CI runner, which is the maintainer's
  desktop, or a local build), and a local `ProjectSandboxEditor` build on UE 5.9, which CI does not
  do; whether the Fab listing form offers UE 5.9.
- ADR 0013 sign-off (WP-20). Its default is confirmed (maintainer, 2026-12-28): a slot holds the last
  pose when its performer drops out, and blending to the animation is opt-in.
- WP-20 at the desk: a live performer's stream stopped and restarted
  ([desk test plan](../guides/desk-test-plan.md) part 19): tune the default hold and blend times.
- WP-10 at the desk: a Control Rig made in the Control Rig editor on a puppet's mesh, driven
  through the Control Rig module by a live performer (only a native rig built in code has been
  run through it): pick the rig in the module's details, set its variables, then drive it; profile the rig's
  forward solve with Unreal Insights.
- WP-18 at the desk: the Eagle's tail fan opening with the wings ([desk test plan](../guides/desk-test-plan.md)
  part 16, step 5): confirm the feather order across the fan, and set Spread Axis and Spread
  Angle for the mesh.
- WP-6 at the desk: a performer flapping and folding the Eagle's wings; set the fold poses and
  feather fold for the mesh, and tune the fold range and flap amplification.
- WP-5 at the desk: the Wolf's tail, ears and mane swinging as the performer walks, turns and
  stops; tune Stiffness, Damping and Amplitude per chain, and a curve playing Physics Weight.
- WP-4 at the desk: a performer walking and crouching driving a digitigrade leg, hind legs from
  the legs and front legs from the arms; tune the default Knee To Hock Ratio (0.5), Heel Lift and
  Contact Height on the Wolf.
- WP-13 at the desk: Live Link Face driving a jaw with Curve to Bone, a morph target with Curve
  Remap and the eyes with Eyes; tune the default ranges, smoothing and eye limits per creature.
- WP-12 at the desk: a glove or suit with finger bones driving a mannequin hand with the Digits
  module, and its `curl_*` curves reading 0 flat and about 1 in a fist, and the Wolf's paw toes once the mesh exists; tune the default gains.
- WP-15 at the desk: Rigid Body With Control after Puppet Solve on the Mamaawi Wolf and Eagle,
  with the limbs the [setup guide](../guides/physics-hand-off.md) proposes: stable at rest, a
  region going limp and recovering as its Physics Region curve plays, contact with the ground;
  check that the region curves reach the animation instance, and profile the node.
- ADR 0007 question 1: which regions of the Wolf and the Eagle are physical in the show. The
  Eagle's physics asset is not symmetric between the wings (setup guide §4).
- ADR 0008: which hand-off triggers the show uses (question 1).
- WP-17 at the desk: a hand-off keyed on a Level Sequence, scrubbed in the editor and played, and
  one from a key press in Play ([desk test plan](../guides/desk-test-plan.md) part 11, steps 7 and
  8).
- WP-2, WP-3, WP-7 and WP-8 at the desk: step by step in the [desk test plan](../guides/desk-test-plan.md);
  for WP-8, the bone pickers, Propose Modules on the mannequin and the Wolf, and the Puppet
  Session panel during a live session (calibrate, hand off, tune a module without the puppet
  snapping).
- WP-7 at the desk: a tracked rod (any capture system's rigid body) cast into a Tail slot, driving
  a creature's tail with Prop Chain while a performer plays the body, as the
  [multi-performer sample](../guides/multi-performer-sample.md) sets it up; tune Shape, Space,
  Amplification and Smoothing ([desk test plan](../guides/desk-test-plan.md) part 5).
- WP-2 at the desk: Capture a performer into a calibration asset, restart, and drive the puppet
  from it as the cast entry's Saved Calibration; Map From Live Link Subject on each capture system
  the show uses (the default naming schemes are the IKRig templates' names, not checked against
  live streams; correct them in Project Settings where they differ); an A-pose mesh with a T-pose
  Rest Pose clip.
- WP-3 at the desk: a recorded take (an FBX mocap take on a mannequin skeleton) cast into the
  Body slot of a puppet, calibrated from its first frame, playing, looping and scrubbed from
  Sequencer through the Cast pin, then handed to a live performer with a transition.
- WP-16 at the desk: a creature clip into a performer hand-off and back, and a manual re-centre,
  with a live performer; tune the default convergence time and moving speed.
- WP-11 at the desk: Live Link Face (ARKit curves) cast into a curve-only slot, its neutral
  calibrated, and output curves reaching the puppet's morph targets.
- WP-1 at the desk: a mannequin driven live through Live Link (Open3DBroadcast or a capture
  system), calibrated with the subsystem, with Root, Chain and Two-Bone Limb modules.
- Wolf and Eagle (WP-M1, WP-M2): the meshes are in the host project (2026-10-27; the Mamaawi
  copies, `GrayWolf_oneMat` and `BaldEagle_removedFeathers`; not committed, they are licensed
  assets). Still open: how each is performed (one performer upright, two performers, or another
  way), the entrance clips, and the design's mapping (§10) against the meshes. The Wolf has no
  morph targets (no snarl shapes) and no mane bones, and each ear is one bone; the Eagle has no
  eyelid or crest bones, its tail fan is 11 bones at one point, and its legs have three segments.
  The Bison plays an animation and is not a puppet for now.
