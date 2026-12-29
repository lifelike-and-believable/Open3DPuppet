# Fan

Opens and closes a row of bones, such as tail feathers or a crest, as the performer bends their
joints. By default it reads both elbows, so a bird's tail opens as its wings spread.

The middle of the fan stays where it is, and the bones on each side turn outwards, the edges most.

## Set it up

1. List the bones in **Feathers**, in order from one edge to the other.
2. Set **Spread Axis** to the axis they turn about, in each bone's own space. If the fan twists or
   lifts instead of opening, try another axis.
3. Put the module below the one that moves the fan's parent.

The mesh's rest pose is the closed fan.

## Settings

| Setting | Default | What it does |
|---|---|---|
| **Performer Joints** | `lowerarm_l`, `lowerarm_r` | The joints whose bend is read. With several, the average is used. |
| **Open Bend** | 20° | At this bend or less, the fan is fully open. |
| **Closed Bend** | 120° | At this bend or more, it is closed. |
| **Spread Angle** | 30° | How far each edge turns when open, one each way. |
| **Spread Axis** | 0, 0, 1 | See above. |
| **Smoothing Time** | 0 s | Slows the fan down. It covers 63% of a change in this time. |

The defaults match the [Wing](wing.md)'s fold angles, so the two open together.

## If it does not run

- `the fan reads no performer joints`: add at least one joint.
- `the performer has no joint 'X'` or `the puppet has no feather bone 'X'`: a name is wrong, or the
  source does not send that joint.

If **Feathers** is empty, nothing moves and nothing is logged.
