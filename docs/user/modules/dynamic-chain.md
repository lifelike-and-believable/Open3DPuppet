# Dynamic Chain (Tail)

Makes a row of bones swing and settle as the character moves: a tail, ears, a mane, a strap. It
needs no physics asset, and nobody has to play it. It does need its slot to have a calibrated
performer, and it stops swinging when that slot is handed over to an animation.

The chain is pulled towards the pose it receives, by springs, while gravity and the character's
movement swing it. To aim it by hand, use a [Prop Chain](prop-chain.md) above it in the list, and
the swing goes on top.

## Set it up

1. Add it at the end of the list, so that it swings with everything above.
2. Set **Puppet Start** and **Puppet End**. The base of the first bone stays attached. The
   last bone does not bend by itself; it turns with the one before. So the chain needs at least two
   bones.
3. Move the character, and tune **Stiffness**, then **Damping**.

## Settings

| Setting | Default | What it does |
|---|---|---|
| **Stiffness** | 0.1 | The pull towards the pose. 0 swings freely, 1 does not swing. For a loose tail, try values well below the default, such as 0.01. |
| **Damping** | 2 | How fast the swing dies away. |
| **Gravity** | 0, 0, -980 | In the character's own space. Set it to zero for a tail held up. |
| **Amplitude** | 1 | Scales the swing. Below 1 calms it, above 1 exaggerates it. |
| **Physics Weight** | 1 | How much it swings at all: 0 follows the pose. Its **Curve** lets a performer's curve play it. |

**Mixing in a performer.** Set **Performer Start** and **Performer End** to a row of joints, and
raise **Input Mix** from 0 to 1. The chain then swings around the performer's motion instead of the
pose it receives.

**Collision.** Each entry in **Collision Bones** is a ball of the given **Radius** (10 cm) around a
bone, which the chain stays out of, such as the hind legs for a tail. **Collide with Ground** (off)
keeps the chain above **Ground Height** (0 cm), measured from the character's origin. The module's own
**Radius** (2 cm) is the thickness of the chain.

## Good to know

- The swing starts again when the actor jumps further than **Teleport Distance** (200 cm, on the
  Puppet Asset) in one frame, so moving it for a cut does not whip the tail. A jump in the
  performer's tracking still does.
- Editing a name or a list restarts it too. Numbers do not.
- Do not put a [Physics Region](physics-region.md) on the same bones.

## If it does not run

- `the puppet has no chain from 'A' to 'B'`: check the two bones. The second must be below the first.
- `the performer has no chain from 'A' to 'B'`: clear **Performer Start** and **Performer End** if you
  do not use them.
- `the puppet has no bone 'X' to collide with`: a name in **Collision Bones** is wrong.
- `the performer has no curve 'X' for the physics weight`: clear the **Curve** under **Physics
  Weight**, or correct it.
