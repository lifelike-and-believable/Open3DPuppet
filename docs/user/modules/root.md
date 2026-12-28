# Root (Pelvis)

Moves and turns the character's pelvis with the performer's. Nearly every puppet has one, first in
the list.

The character's movement is scaled by its size: the height of its pelvis divided by the height of
the performer's. A character twice as tall takes steps twice as long. Movement is measured from the
spot where the performer calibrated.

## Set it up

1. Set **Pelvis Bone** on the Puppet Asset. The module has no bone setting of its own.
2. Add the module at the top of the list, on the slot named as **Root Slot**.

## Settings

| Setting | Default | What it does |
|---|---|---|
| **Drive Rotation** | On | Turns the pelvis with the performer. |
| **Drive Translation** | On | Moves the character with the performer. When off, crouches, jumps and **Height Offset** stop too. |
| **Horizontal Scale** | 1 | Multiplies movement across the stage. Above 1 covers more ground, but the feet slide. Use 0 to act on the spot. |
| **Vertical Scale** | 1 | Multiplies crouches and jumps. |
| **Height Offset** | 0 cm | Raises or lowers the pelvis. Use it when the feet float or sink. |

## After a hand-over

When a performer takes over from an animation, the character stays where the animation left it, and
then moves to the performer's true position and facing. These settings, under **Hand-off**,
control that. They work only on the root slot, and height is never offset.

| Setting | Default | What it does |
|---|---|---|
| **Convergence Time** | 2 s | How long the correction takes. 0 jumps at once. |
| **Converge Only While Moving** | On | Corrects only while the performer moves, so a standing character never slides. |
| **Moving Speed** | 50 cm/s | The walking speed at which the correction runs at full rate. Slower movement corrects more slowly. |
| **Moving Turn Rate** | 45°/s | The same for turning. |
| **Convergence Easing** | Ease In Out | The shape of the correction: Linear, Ease In, Ease Out or Ease In Out. |
| **Hold Offset** | Off | Never corrects. The character stays offset from the performer. |

With **Converge Only While Moving** on, the time counts only while the performer moves at full
rate, so the correction usually takes longer than **Convergence Time** by the clock.

Changing a tick box or a list on any module while a correction is running
[drops the offset](../performing.md#tune-while-it-runs), and the character jumps to the performer.

## If it does not run

- `the puppet has no pelvis bone`: **Pelvis Bone** is empty or not in the mesh.
- `the performer has no 'pelvis' joint`: the source calls it something else. Use a
  [performer profile](../capture-systems.md#match-the-bone-names).
- `only a module on the root slot may drive translation`: this module is on another slot. Turn off
  **Drive Translation**, or change the slot.
