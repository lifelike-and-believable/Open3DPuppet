# Digits

Drives fingers, or toes and talons, from the performer's fingers. Fingers are read relative to the hand,
so they curl the same way whatever the arm is doing.

The performer's source has to stream finger bones. See [Fingers](../capture-systems.md#fingers).

## Set it up

Add one module per hand, after the arm. A new module is filled in for the left hand of a
mannequin. For the right hand, change every `_l` to `_r`.

Each entry in **Digits** is one finger driving one digit:

| Setting | Default | What it does |
|---|---|---|
| **Performer Start**, **Performer End** | | The finger's first and last joint, such as `index_01_l` and `index_03_l`. |
| **Puppet Start**, **Puppet End** | | The digit's first and last bone. |
| **Curl Gain** | 1 | Scales the bend. 0 keeps the digit as it is at rest. |
| **Spread Gain** | 1 | Scales the movement sideways. 0 keeps the rest spread. |

The finger and the digit can have different numbers of bones. A creature with fewer digits leaves
fingers out. A creature with more can use one finger for several.

**Spread Axis** (default up) tells the module which part of a movement is spread: turning about this
axis is spread, and everything else is curl. It is also the axis that lines a finger up with a digit
that points another way, so it matters with gains of 1 too. Set it to the
direction the palm faces in the character's rest pose, in the character's space. Up suits a hand
held flat in a T-pose, and it makes no difference whether the axis points into or out of the palm.

## Digits that point another way

A digit does not have to point the way the performer's finger does. A toe or a talon that points
forward curls in its own direction, even though the performer's fingers point to the side in a T-pose.
The module works this out from the rest poses, turning about **Spread Axis**.

- A digit of one bone is taken to point away from its parent bone.
- A digit that points along **Spread Axis**, or close to it, is not turned.

## If it does not run

One bad entry stops the whole module.

- `has no chain from 'A' to 'B'`: a finger or digit is missing. If the performer has no fingers,
  turn the module off or remove it.
- `the spread axis is zero` or `it has no digits`: fill in what is missing.
