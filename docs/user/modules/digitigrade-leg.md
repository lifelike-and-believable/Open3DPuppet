# Digitigrade Leg

Drives an animal's leg, where the heel is raised off the ground as a hock and the animal stands on
its toes. A person's leg has one bend fewer, so the module works out the extra one.

The paw follows the performer's ankle, scaled by the length of the leg. The hock bends along with
the performer's knee. While the paw is on the ground, it stays level.

## Set it up

Add one per leg. **Performer Upper**, **Lower** and **End** are the performer's thigh, calf and
foot. On the character, pick four bones:

| Setting | Bone | Default |
|---|---|---|
| **Puppet Upper** | Thigh | `thigh_l` |
| **Puppet Lower** | Shin, from knee to hock | `calf_l` |
| **Puppet Metatarsal** | From hock to paw | `foot_l` |
| **Puppet Paw** | Paw | `ball_l` |

For an animal's front legs, the performer's arms can play them: use `upperarm_l`, `lowerarm_l` and
`hand_l` as the performer's joints. The performer then has to calibrate with their arms hanging down,
as the front legs do, and not in a T-pose.

## Settings

| Setting | Default | What it does |
|---|---|---|
| **Stride Scale** | 1 | Scales steps forward, back and sideways. Lifting the leg is not scaled. |
| **Knee to Hock Ratio** | 0.5 | How much the hock bends with the performer's knee. 0 keeps the hock's angle. |
| **Heel Lift** | 0° | Raises the hock by turning the bone below it towards upright. |
| **Contact Height** | 2 cm | How near its resting height the paw counts as on the ground, and stays level. |
| **Pole Direction** | 0, 0, 0 | The way the knee points in the rest pose, in the character's space. Needed only if hip, knee and hock are in one line. |

The leg does not stretch. If the paw floats or sinks, use **Height Offset** on the
[Root module](root.md). If it slides, use **Stride Scale**. Above **Contact Height** the paw turns with
the performer's foot; if it snaps as it lifts, change that height.

## If it does not run

- `the puppet's hock is straight in its reference pose`: the module needs a bent hock to know which
  way it bends. If the mesh is modelled with straight legs, set a **Rest Pose** on the Puppet Asset
  in which they are bent, or use [Two-Bone Limb](two-bone-limb.md).
- `the puppet's hip, knee and hock are in a line`: set **Pole Direction**.
- `are not one leg (upper, lower, metatarsal, then paw)`: one of the bones is not below the one
  before.
