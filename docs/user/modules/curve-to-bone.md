# Curve to Bone

Turns or moves one bone with one of the performer's curves: a jaw with `jawOpen`, an eyelid with
`eyeBlinkLeft`, an ear with a raised eyebrow.

If your character's face uses morph targets instead of bones, use [Curve Remap](curve-remap.md).

## Set it up

1. Set **Performer Slot** to the slot the face is cast into. See
   [Faces](../capture-systems.md#faces).
2. Type the curve in **Performer Curve**, and pick the bone in **Puppet Bone**.
3. Set **Rotation** to the bone's turn when the curve is at its full value.

## Settings

| Setting | Default | What it does |
|---|---|---|
| **Performer Curve** | `jawOpen` | An ARKit curve name, or a [finger curl](../capture-systems.md#fingers) such as `curl_index_l`. |
| **Puppet Bone** | `jaw` | The bone it drives. |
| **Input Min**, **Input Max** | 0, 1 | The range of the curve to use. At **Input Min** the bone is at rest; at **Input Max** it has moved fully. |
| **Dead Zone** | 0 | The first part of that range to ignore, so small twitches do nothing. |
| **Rotation** | pitch (Y) -20° | The bone's full turn, about its own axes. |
| **Translation** | 0, 0, 0 | The bone's full move, in its parent's space. |
| **Smoothing Time** | 0 s | Calms a jittery curve. The bone covers 63% of a change in this time. |

The curve is measured from the performer's neutral face, as captured at calibration. If the
character's mouth opens only partway, lower **Input Max** to the most that the performer's curve rises
above neutral.

## If it does not run

`the performer has no curve 'X'`: check the spelling, and that the module's slot is the one the
face is cast into. If the source names its curves differently, map them in the
[performer profile](../capture-systems.md#faces). A recorded take has no face curves, only finger
curls.
