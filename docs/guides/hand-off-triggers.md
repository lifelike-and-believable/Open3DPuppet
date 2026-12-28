# Triggering hand-offs from Sequencer and from a key

A hand-off passes a performer slot between an animation and the performer: a creature runs in on a
clip, then the performer takes it over. This page sets up two ways to trigger one, a cue in a
Level Sequence and an operator's key, button or pedal. The decision behind them is
[ADR 0012](../adr/0012-hand-off-triggers.md).

## Before you start

1. The Animation Blueprint's **Puppet Solve** node has the animation connected to its **Source**
   pin, and the performer in its **Cast**.
2. The puppet's actor has a **Puppet Performance** component (Add > Puppet Performance). Both
   triggers work through it, and it must be on the same actor.

A slot is the performer slot named in the puppet asset, `Body` by default.

## From Sequencer

1. Add a **Puppet Hand-off Cue** component to the puppet's actor. List the **Slots** it hands
   over. Slots that change hands at different times each need a cue component of their own.
2. Add the actor to the Level Sequence, then add the cue component under it, and add a track for
   **Performer Control**.
3. Key it. 0 is the animation, 1 is the performer, and the curve between them is the fade:

   | Time | Performer Control | What happens |
   |---|---|---|
   | Start of the sequence | 0 | The animation plays. |
   | The cue | 0 | The fade starts here. The puppet stays where the animation left it. |
   | Two seconds later | 1 | The performer has the puppet. |

   Always key the start. Before its first key a curve has that key's value, so a single key at 1
   gives the performer control from the beginning.
4. Right-click the section and set **When Finished** to **Keep State**. The engine's default,
   Restore State, puts the value back when the sequence ends, and the puppet jumps back to
   whoever had it before.

For the exit, key the way back: 1, then 0.

Things worth knowing:

- Scrubbing shows the fade at every frame, in the editor too. Going back before the cue cuts back
  to the animation.
- After a hand-off, the puppet's place converges on the performer's over the Root module's
  Convergence Time, in real time. Scrubbing does not show that part.
- The cue's value when play starts decides who has the slots, whatever **Slots Starting On
  Animation** says on the Puppet Performance component.
- The cue acts only when its value changes. On a flat stretch of the curve an operator can take
  the puppet over, and keeps it until the curve moves again. If they took it early, the cue then
  cuts back to the animation and fades from there.

To start a hand-off of a fixed length, or to hear when it ends (**On Transition Finished**), use an
Event track that calls **Transition To Performer** or **Transition To Animation** on the Puppet
Performance component instead. Tick **Call In Editor** on the event to rehearse it outside Play. An
event fires only when the playhead crosses it, so jumping past one skips the hand-off.

## From a key, button or pedal

This uses the engine's Enhanced Input.

1. Create an **Input Action** (Add > Input), for example `IA_HandOff`. Leave its value type as
   Digital (bool).
2. Create an **Input Mapping Context**, for example `IMC_Show`, and map `IA_HandOff` to a key or a
   gamepad button. A foot pedal that sends a key press works as that key.
3. Add a **Puppet Hand-off Input** component to the puppet's actor. Set **Mapping Context** to
   `IMC_Show`, or leave it empty if your project adds the context itself.
4. Add an entry to **Bindings**:

   | Field | What it does |
   |---|---|
   | Action | `IA_HandOff`. |
   | Operation | **Toggle** gives the slots to the performer, or back to the animation. **To Performer** and **To Animation** go one way, so pressing twice is safe. **Re-centre** moves the puppet at once to where the **Source** animation is, then lets it converge on the performer again. |
   | Slots | The slots it acts on. Toggle takes them all where it takes the first. |
   | Duration, Easing | The fade. 0 seconds is a cut. |

5. Press **Play**, click in the viewport so it has the keyboard, and press the key.

Things worth knowing:

- One press is one hand-off, however long the key is held. Pressing Toggle during a fade turns it
  round.
- To guard against an accidental press in a show, add a **Hold** trigger to the Input Action.
- It listens to the first local player, from the moment play starts: in Play In Editor and in a
  running game. In the editor without Play, use the buttons in **Window > Tools > Puppet
  Session**.
- Several puppets can share one action and one mapping context.

## If nothing happens

Look in the Output Log for `LogOpen3DPuppet`.

| What you see | What to do |
|---|---|
| `the actor has no Puppet Performance component` | Add one to the same actor as the trigger. |
| `no local player to take input from` | This copy of the world has no player, for example a dedicated server. Run it where the operator plays, or use the Puppet Session panel. |
| No message, and the key does nothing | Use Play, not Simulate. Check that the viewport has the keyboard, that the mapping context maps the key to the action in the binding, and that no context with a higher priority uses the same key. |
| The blend changes and the puppet does not | Check that the slot name matches the puppet asset's, and that the performer is cast and calibrated. The Puppet Session panel shows each slot's state. |
| The puppet jumps back when the sequence ends | Set the section's **When Finished** to **Keep State**. |
