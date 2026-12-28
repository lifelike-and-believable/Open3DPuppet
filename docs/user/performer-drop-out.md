# When a performer drops out

A suit loses its link, a camera loses the actor, a capture PC restarts. This page says what the
character does, and how to choose.

## What you see

The character holds the last pose it received. In the **Puppet Session** panel the slot reads
**Performer lost**, and the Output Log has a `performer lost` warning. Other performers on the same
character carry on.

When the performer comes back, the character moves smoothly from the held pose to theirs. It stays
where it was on the stage, then drifts to the performer's true position while they move, as it does
after a hand-over from an animation. No calibration is needed if the bones are the same.

## Choose what happens

On the **Puppet Solve** node, open the slot's cast entry:

| Setting | What it does |
|---|---|
| **Drop Out** | **Hold Last Pose** keeps the pose until the performer is back. **Blend To Animation** holds it for a moment, then blends to the animation connected to the node's **Source** pin. |
| **Drop Out Hold Time** | With **Blend To Animation**, how long the pose is held first. |
| **Drop Out Blend Time** | How long the blend to the animation takes, and the blend back to the performer. 0 cuts. |

- **Hold Last Pose** is the default. It needs no set-up and suits short losses.
- **Blend To Animation** suits long losses. Connect an animation that looks right at any moment, such
  as an idle, to **Source** first. Without one, the character goes to its reference pose.
- **Tails, wings and props** played by a second performer usually look better on **Blend To
  Animation**. A held wing keeps pointing the same way when the body turns.

A cast entry that plays a recorded take does not drop out, so these settings are hidden there.

## If it is not noticed, or noticed too often

Live Link decides when a performer is lost: after half a second without a frame. Change that in
**Project Settings > Plugins > Live Link > Time Without Frame to be Considered as Invalid**. Lower it
if the character jumps after very short losses. Raise it if a slow or uneven stream keeps reading as
lost.

- **A paused subject is not lost.** Pausing in Live Link holds the pose without a warning.
- **A virtual subject never reads as lost.** Live Link reports it as connected while it has any frame,
  even when the performer beneath it has stopped. Cast the performer's own subject instead.
- **Do not recalibrate or change the puppet's structure during a loss.** Either makes the character
  jump when the performer returns.
