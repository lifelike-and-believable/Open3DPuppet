# Wing

Drives a wing from the performer's arm. Raising the arm flaps the wing, and bending the elbow folds
it, closing the feathers like a fan.

The flap is read relative to the chest, so leaning over does not flap the wings.

## Set it up

Add one per wing. The defaults are for the left side.

1. Set **Performer Upper** and **Performer Lower** to the upper arm and forearm.
2. Set **Puppet Upper**, **Puppet Lower** and **Puppet Hand** to the wing's three bones. Each must
   be the direct child of the one before, with no twist bones between.
3. List the feather bones in **Feathers**, in order across the fan. The first stays still and the
   last closes the most.
4. Have the performer bend an elbow fully, or use a take that does, and set the three fold
   rotations until the folded wing looks right.

## Settings

| Setting | Default | What it does |
|---|---|---|
| **Flap Amplification** | 1 | Scales the flap. |
| **Fold Start Angle** | 20° | The elbow bend at which folding starts. Below it the wing is spread. |
| **Fold End Angle** | 120° | The elbow bend at which the wing is fully folded. |
| **Forearm Fold** | yaw (Z) -120° | The forearm's turn when folded. |
| **Hand Fold** | yaw (Z) 140° | The hand's turn when folded. |
| **Feather Fold** | yaw (Z) -20° | The last feather's turn when folded. The others turn by their share. |

The fold rotations are about each bone's own axes, so their values depend on how the mesh was
rigged. Expect to change all three. The other wing often needs the opposite signs.

The wing is spread in the mesh's rest pose. If yours is modelled folded, give the puppet a **Rest
Pose** with the wings out.

## If it does not run

- `the puppet's wing bones are not one chain`: the three bones are not direct parent and child.
- `the puppet has no feather bone 'X'`: a name in **Feathers** is wrong.
