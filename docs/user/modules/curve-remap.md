# Curve Remap

Drives the character's own curves, such as morph targets and material parameters, from the
performer's curves. Use it for a face built from morph targets.

If the face uses bones, use [Curve to Bone](curve-to-bone.md).

## Set it up

1. Set **Performer Slot** to the slot the face is cast into. See
   [Faces](../capture-systems.md#faces).
2. Add an entry to **Mappings** for each pair of curves. Both names are typed by hand.

A character whose morph targets already have ARKit's names still needs the entries, with the same
name on both sides: the performer's curves do not pass through by themselves.

## Settings

Each mapping has:

| Setting | Default | What it does |
|---|---|---|
| **Performer Curve** | | The curve to read, by its ARKit name. |
| **Puppet Curve** | | The morph target or material parameter to write. |
| **Input Min**, **Input Max** | 0, 1 | The range of the performer's curve to use, measured from their neutral face. |
| **Dead Zone** | 0 | The first part of that range to ignore. |
| **Output Min**, **Output Max** | 0, 1 | The values to write at each end of the range. |

**Smoothing Time** (0 s) applies to all of them.

Several mappings can write the same puppet curve, and their values are added. That is how to build
one shape, such as a snarl, from more than one of the performer's.

## If it does not run

`the performer has no curve 'X'`: one missing curve stops the whole module, so all its mappings
stop. Fix the name, or move the curves that some performers lack into a second Curve Remap. Keep all
the mappings that write one puppet curve in the same module, since a later module replaces an
earlier one's value. A recorded take has no face curves, so the module does not run on one.
