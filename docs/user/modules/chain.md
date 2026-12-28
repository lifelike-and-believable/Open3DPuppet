# Chain (FK)

Turns a row of bones with a row of the performer's joints. Use one for the spine and another for
the neck and head.

The two rows do not need the same number of bones. Each of the character's bones follows the
performer at the same distance along the row, so a five-bone spine can be driven by a performer
with three, and a long neck bends along its whole length.

Each bone follows the way the performer's joint is turned on the stage, not just its bend from the
bone below. So a head on its own chain looks where the performer looks, even if the spine's motion
has been exaggerated.

## Settings

| Setting | Default | What it does |
|---|---|---|
| **Performer Start**, **Performer End** | `spine_01`, `spine_05` | The performer's first and last joint. |
| **Puppet Start**, **Puppet End** | `spine_01`, `spine_05` | The character's first and last bone. |
| **Amplification** | 1 | Scales the bend. Below 1 calms it, above 1 exaggerates it. See below. |

For the neck, use `neck_01` to `head` on both sides.

**Amplification** scales the whole turn since calibration, including the turn of the performer's
body. If the performer turns 90 degrees to the side at 1.5, the spine twists 45 degrees further than
the pelvis. Keep it close to 1 for a performer who turns around, and use larger values for one who
faces the front.

## If it does not run

`has no chain from 'A' to 'B'` means that the last bone is not below the first in the skeleton, or
that one of them is missing. The message says whether it is the performer's or the puppet's.
