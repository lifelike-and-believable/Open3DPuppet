# Performing

How to run a session: the panel you work from, tuning, playing takes, handing the character between
an animation and a performer, and using several performers on one character.

## The Puppet Session panel

Open it from **Tools > Puppet Session** in the main menu bar. While you play in the editor it shows the
characters in the play world; otherwise it shows the ones in the level.

**Performers and calibration** lists every Live Link subject and every subject that has been
calibrated.

- **Calibrate** captures the performer's current pose. Have them take the reference pose first.
- **Alignment yaw** is the turn from the way the performer faces to the way the character faces. It
  is recorded when you calibrate, so set it before.
- **Save captures to** and **Save to asset** capture into a Puppet Calibration Asset.
- **Clear** forgets the calibration.

A performer who is using a **Saved Calibration** from the cast entry still reads **Not calibrated**
in this list, because the list shows only calibrations made or applied since the editor started.
Look at the slot's state below it instead.

**Running puppets** has a row for each slot, with the performer and one of these states:

| State | Meaning |
|---|---|
| **No data** | The performer has sent nothing yet, or the slot has no cast entry. |
| **Not calibrated** | Motion is arriving. Calibrate to start. |
| **Calibrated on another skeleton** | The performer's bones have changed since the calibration. Calibrate again. |
| **Driving** | The performer drives the character. |
| **Performer lost** | The performer's stream has stopped. The character holds the last pose, or blends to the animation. See [When a performer drops out](performer-drop-out.md). |

The list of performers does not show a lost stream: a subject reads **Streaming** for as long as Live
Link knows about it. Look at the slot's state, or at the subject's coloured dot in **Window >
Virtual Production > Live Link**, which is green only while data arrives.

## Tune while it runs

Press **Tune** on a running puppet to see its Puppet Asset in the panel. Numbers such as **Weight**,
**Amplification**, **Stiffness** and a finger's gain apply on the next frame.

Other changes, such as a bone name, a direction, a tick box, or a list, set the puppet up again. That is safe,
but it restarts swinging chains and smoothing, and drops any offset left from a hand-over, so the
character may jump to the performer's position. The Puppet Asset's own numbers, such as **Teleport
Distance**, do the same, and so does calibrating again. Avoid all of these in front of an audience.

Edits change the asset. Save it to keep them.

## Play a recorded take

A cast entry can play an animation of a person in place of a live subject. The modules treat it as
they treat a live performer, so you can set up and tune without anyone in a suit.

Set **Source** to **Animation**, then:

| Setting | What it does |
|---|---|
| **Animation** | The take, on the performer's own skeleton. It cannot be an additive animation. |
| **Play Rate** | Speed. Negative plays backwards. |
| **Loop** | When off, the take stops on its last frame. |
| **Start Time** | Where playback begins, in seconds. |
| **Use Time**, **Time** | Shows the frame at **Time** and does not play. |
| **Clip Calibration** | What counts as the take's rest pose: **Frame** uses the frame at **Calibration Time**, for a take that starts in a T-pose. **Reference Pose** uses the skeleton's own. |
| **Calibration Alignment** | Turns the take to face the way the character faces. |
| **Profile** | Maps the skeleton's bone names, if they are not the mannequin's. |

Only the take's bones are used. Its curves are ignored, so a face does not play this way. The
[finger curls](capture-systems.md#fingers) still work, because they come from the finger bones. If
the character walks on the spot, check that **Force Root Lock** is off in the animation.

To scrub a take from Sequencer, turn on **Use Time**. Each cast entry has a pin of its own on the
node, such as **Cast 0**. Connect a **Make Puppet Cast Entry** node to it, fill in the rest of the entry
there, and take its **Time** from a float variable marked **Expose to Cinematics**, which Sequencer can
keyframe.

An animation made for the character itself, on its own skeleton, is not a performer. Connect it to
the **Source** pin.

## Hand over between an animation and a performer

A character can enter on an animation and then come under the performer's control. Add a **Puppet
Performance** component to the character's actor, and connect the animation to Puppet Solve's
**Source** pin.

1. Add the slot's name, such as `Body`, to the component's **Slots Starting on Animation**. The
   character now plays the animation, whatever the performer does.
2. Call **Transition to Performer** with the slot, a duration in seconds, and an easing. You can
   also press **To performer** in the Puppet Session panel.
3. Call **Transition to Animation** to give it back.

| Function | What it does |
|---|---|
| **Transition to Performer** | Blends from the animation to the performer. |
| **Transition to Animation** | Blends from the performer to the animation. |
| **Set Control Blend** | Sets the mix at once: 0 is the animation, 1 the performer. It does not line the two up first, so the character slides or jumps between their positions. The **Control** slider in the panel does the same. |
| **Get Control Blend**, **Is Transitioning** | Report where the slot is. |
| **Recentre** (**Re-centre** in the panel) | Moves the character to where the source animation has it, then lets it drift to the performer's position. While the performer is in control, expect a jump. |
| **On Transition Finished** | An event, with the slot and the direction. |

Before you hand over, check that the slot reads **Driving**. If the performer is not streaming or not
calibrated, the character stays on the animation.

When the performer takes over, they are rarely standing where the animation left the character. So
the character stays where it is, then drifts to the performer's true position while they move. The
[Root module](modules/root.md#after-a-hand-over) sets how fast, or tells it to keep the offset.

To hand over from Sequencer or from a key, without Blueprint, see
[Hand-off triggers](../guides/hand-off-triggers.md).

Transitions run while you play. In the editor they also run if the viewport is real-time. Without
the component, every slot is always under its performer.

## Several performers on one character

Each performer has a slot. For a creature with one person as the body and another playing the tail
with a tracked rod:

1. On the Puppet Asset, add `Tail` to **Performer Slots**. Keep **Root Slot** as `Body`: one slot
   only moves the character through the world.
2. On each module, set **Performer Slot** to the slot that drives it. Here a
   [Prop Chain](modules/prop-chain.md) on the tail reads `Tail`, and everything else reads `Body`.
3. On the Puppet Solve node, add a cast entry for each slot.
4. Calibrate each performer. The person holding the rod holds it still, in the position where the
   tail should be at rest.

Until the rod is calibrated, the tail keeps the source pose and the body works as usual. Hand-overs
are per slot too, so an animation can play the tail while a person plays the body.

A [Root module](modules/root.md) on any slot but the root slot must have **Drive Translation** off.

A separate face capture is another performer: add a `Face` slot, and put the face modules on it.
