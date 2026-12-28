# Two-Bone Limb

Drives an arm, or a leg shaped like a person's, and decides where the hand or foot ends up. The
elbow or knee points where the performer's does.

For animal hind legs, with a raised hock, use [Digitigrade Leg](digitigrade-leg.md).

## Set it up

Add one module per limb. The defaults are for the left arm.

| Limb | Upper | Lower | End | Effector Mode |
|---|---|---|---|---|
| Arm | `upperarm_l` | `lowerarm_l` | `hand_l` | **Scaled Reach** |
| Leg | `thigh_l` | `calf_l` | `foot_l` | **Pelvis Relative** |

Set these three for the performer, and the matching bones for the character.

The module does not turn the collarbones. For shoulders, add a [Chain](chain.md) with
`clavicle_l` as both start and end, above the arm in the list.

## Settings

| Setting | Default | What it does |
|---|---|---|
| **Effector Mode** | Scaled Reach | Where the hand or foot goes. See below. |
| **Pole Direction** | 0, 0, 0 | The way the elbow or knee points in the character's rest pose. Needed only when the limb is perfectly straight there. |
| **Allow Stretching** | Off | Lets the limb grow to reach a target that is too far away. |
| **Max Stretch Scale** | 1.2 | The longest it may get, as a multiple of its length. |

**Effector Mode:**

- **Forward Kinematics** copies the angles only. The hand or foot lands wherever the character's
  proportions put it. It is simple, but feet may slide or float.
- **Scaled Reach** measures from the shoulder or hip, scaled by the length of the limb. A straight
  arm on the performer is a straight arm on the character. Best for arms.
- **Pelvis Relative** measures from the pelvis, scaled by the character's size. It keeps feet
  planted on a taller or shorter character. Best for legs. It needs **Pelvis Bone** on the Puppet
  Asset.
- **Absolute** puts the hand or foot where the performer's is, with no scaling. For touching real
  objects with a character of about the performer's size. It works only if the performer calibrates at
  the origin of the capture space, since the rest of the character is placed relative to where they
  calibrated.

**Pole Direction** is in the character's own space, not the bone's. On a mesh that faces +Y, as the
mannequin does, a knee points along `0, 1, 0`, and an elbow in a T-pose along `0, -1, 0`. If the limb
is even slightly bent in the rest pose, that bend decides and this setting is ignored. To correct a
limb that is bent the wrong way, use a [Rest Pose](../quick-start.md#match-the-rest-poses).

## If it does not run

- `the puppet's limb is straight in its reference pose; set Pole Direction`: as above. If the puppet
  is running, then turn the module's **Enabled** off and on.
- `are not one limb (upper, then lower, then end)`: one of the three is not below the one before.
- `Pelvis Relative needs a pelvis on both the puppet and the performer`: set **Pelvis Bone**, or
  check that the performer's pelvis is mapped.
