# Control Rig

Runs a Control Rig of your own as part of the puppet. Use it when no other module does what a
region needs, and you would rather build it in the Control Rig editor than in C++.

The rig starts from the pose the modules above have made. The performer moves the rig's controls,
the rig runs its forward solve, and the bones you list are taken from the result.

This module has been tested with a rig written in code, not with a rig asset from the Control Rig
editor. Try yours early.

## Set it up

1. Make a Control Rig on the character's mesh, with the controls you want the performer to drive.
2. Set **Rig** to it. Its public variables appear under **Variables**.
3. Add an entry to **Inputs** for each control.
4. List the bones the rig poses in **Bones**. A bone you leave out does not change, even if the
   rig moves it.
5. Put the module below the ones whose pose it should start from.

## Settings

Each entry in **Inputs** has:

| Setting | Default | What it does |
|---|---|---|
| **Control** | | The rig control's name. |
| **Input** | Joint Rotation | What drives it. See below. |
| **Performer Joint** | `head` | The joint to read, for the two joint inputs. |
| **Performer Curve** | `jawOpen` | The curve to read, for **Curve**. |
| **Scale** | 1 | Multiplies the joint's movement or the curve. It does not scale rotation. |

| Input | What the control gets | Types of control |
|---|---|---|
| **Joint Rotation** | The joint's turn since calibration, from the control's rest. | Transform, Euler Transform, Rotator |
| **Joint Transform** | The turn, and the joint's movement scaled to the character's size. | Transform, Euler Transform |
| **Curve** | The curve's change from neutral. | Float |

With **Joint Rotation** the control turns but stays at its rest position in the character's space, so it
does not travel with the character. In the rig, use only the control's rotation. If you set a bone's
whole transform from it, the bone is left behind when the character walks.

**Variables** sets the rig's public variables for this puppet, and applies live. After you add one
to the rig, press **Refresh Variables**; values you have set are kept.

**Curves** lists the rig's curves to copy to the character's curves of the same name.

## If it does not run

- `no Control Rig is set`: set **Rig**.
- `the Control Rig ... has no control 'X'` (or bone, curve, variable): the name differs from the
  one in the rig. For a variable, press **Refresh Variables**.
- `cannot take a joint rotation`, `cannot take a joint transform`, or `is not a float control`: the
  control's type does not suit the input. See the table.
