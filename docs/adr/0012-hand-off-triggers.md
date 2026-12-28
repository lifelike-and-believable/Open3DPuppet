# 0012: Hand-off triggers: a keyed cue and an input action

- **Status:** Proposed (pending maintainer sign-off)
- **Date:** 2026-12-28
- **Related:** [ADR 0008](0008-animation-sources-and-handoffs.md) (item 4 and open question 1), [ADR 0011](0011-physics-module-in-the-plugin.md) (engine plugin dependencies), roadmap WP-17

## Context

ADR 0008 gives `UPuppetPerformanceComponent` the only entry point for hand-offs and leaves the
triggers to thin adapters: a Sequencer cue, an operator, a performer gesture. The 1.0 scope takes
the first two, for live shows and editor use, and leaves gestures for later (maintainer request,
2026-12-28).

ADR 0008 describes the Sequencer cue as "an event track calling the component". That already works
without new code, because the component's functions are BlueprintCallable, but it fits a show badly
(UE 5.8.4):

- An event fires when the playhead crosses it. Starting past it, or going back before it, does
  not put the slot in the state the sequence shows at that time, so a rehearsal that jumps to a
  later cue starts with the wrong side in control.
- Each event needs a function in the sequence's Director Blueprint, which runs in the editor
  outside Play only with **Call In Editor** ticked
  (`Engine/Source/Editor/MovieSceneTools/Private/MovieSceneDirectorBlueprintEndpointCustomization.cpp:156`).

For the operator, Enhanced Input is the engine's input system. It is a plugin that is enabled by
default (`Engine/Plugins/EnhancedInput/EnhancedInput.uplugin`, `EnabledByDefault`).

## Decision drivers

1. Repeatable in a rehearsal and in a show: the same place in the sequence gives the same side in
   control.
2. An operator can always step in.
3. As little new code as possible, and none that needs a custom Sequencer track.

## Options considered

### Sequencer: Option A, an event track only
- Pros: no code. Cons: the two points above.

### Sequencer: Option B, a keyable property on a small component (chosen)
- Pros: the engine's own float track gives keys, curves, scrubbing, sections and Keep or Restore
  State. The value at a time is the control blend at that time. The fade is drawn in Sequencer.
- Cons: one component per group of slots that hand over together, because Sequencer keys a
  property of one object. The transition's Duration, Easing and finished event do not apply.

### Sequencer: Option C, a custom hand-off track and section
- Pros: one track for every slot, with its own look in Sequencer. Cons: a runtime track, an
  evaluation system and a track editor to keep working on every engine version, for the same result.

### Input: a component with a list of actions (chosen), or a Blueprint recipe
A recipe is an Enhanced Input event wired to `TransitionToPerformer`. It needs a Blueprint graph
per puppet, and gets two things wrong unless the author knows to handle them: an action with no
trigger fires every frame while it is held, and toggling in the middle of a fade needs the side
the fade is heading for, not the blend. A component does both once.

## Decision

1. **`UPuppetHandoffCueComponent`** has `Slots` and an `Interp` float, `PerformerControl`, from 0
   (the animation) to 1 (the performer).
   - Its tick passes a *changed* value to `SetControlBlend` for each slot. When the value leaves
     0 it first calls `Recentre`, so a keyed hand-off anchors and converges as ADR 0008 item 5
     describes.
   - The first value it sees is applied as a starting state, with no re-centre.
   - An unchanged value is not applied again, so an operator's or a Blueprint's hand-off holds
     until the curve next moves.
   - The property has no setter. Sequencer then writes it, and restores it, straight to memory
     (`Engine/Source/Runtime/MovieScene/Private/EntitySystem/MovieScenePropertyRegistry.cpp:109`),
     so the tick is the one place that sees every change. Sequences are evaluated before actors
     tick (`Engine/Source/Runtime/Engine/Private/LevelTick.cpp:1680`). At Begin Play the cue makes
     the actor's skeletal meshes wait for its tick, so the puppet follows in the same frame.
2. **`UPuppetHandoffInputComponent`** has a list of bindings: an Input Action, an operation
   (Toggle, To Performer, To Animation, Re-centre), slots, duration and easing, and optionally a
   mapping context to add.
   - It pushes an input component of its own onto the first local player's stack at Begin Play,
     so the pawn's and the actor's input are untouched.
   - A binding fires once per actuation: on the first Triggered, and again only after Completed
     or Canceled. A Hold trigger on the action therefore guards against an accidental press.
   - Outside Play the editor has no player. The Puppet Session panel's buttons are the operator's
     control there.
3. **`UPuppetPerformanceComponent::IsPerformerInControl(Slot)`** says which side has a slot or is
   being handed it. Toggle reads it. `TransitionToPerformer` now re-centres only from control blend 0: above 0
   the performer already moves the puppet, and the Root module's anchor is the animation's pose, so
   a second press or a fade turned round would have jumped the puppet there.
4. **Enhanced Input is a private dependency of `Open3DPuppet`** and a plain plugin dependency in
   the `.uplugin`. It does not get a module of its own as Control Rig and Physics Control do:
   projects have it enabled already, and it is one small runtime module.
5. An event track calling the performance component stays supported, for a timed transition or for
   the finished event.

This adds to ADR 0008 item 4 and changes none of its decisions. Remote Control and performer
gestures stay in WP-17.

## Consequences

- A cue is part of the sequence: it scrubs, loops and renders with it. Going back before the cue
  cuts back to the animation.
- Level Sequences restore state by default when a section ends
  (`Engine/Config/BaseEngine.ini:3694`), which would hand the puppet back to whoever had it before
  the sequence. The user guide tells the user to set the section to Keep State.
- The convergence after a hand-off (ADR 0008 item 5) still runs in real time in the Root module,
  so scrubbing shows the blend at a time, not where the convergence had got to.

## Open questions for the maintainer

1. ~~Is a drawn fade the right control in Sequencer, or a keyed side (animation or performer) with
   a duration and easing on the component?~~ The drawn fade (maintainer, 2026-12-28).
2. ~~What should Re-centre do while the performer has the puppet: stay where it is, as the docs said,
   or move to the animation's position and converge from there, as the Root module (WP-16) does?~~
   Move to the animation's position (maintainer, 2026-12-28). It brings the puppet back to its mark;
   staying put would do nothing once the puppet has converged. The code is unchanged;
   #50 corrects the texts that said otherwise.
3. needs-verification at the desk: keying the cue on a Level Sequence in the editor and in a
   running show, and a real key press reaching the input component.
