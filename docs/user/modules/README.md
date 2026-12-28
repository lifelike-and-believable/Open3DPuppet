# Modules

A module drives one region of the character. Add modules to the **Modules** list on the Puppet
Asset, or let [Propose Modules](../quick-start.md#2-describe-the-character) make a first list.

| Module | Use it for |
|---|---|
| [Root (Pelvis)](root.md) | Moving and turning the whole character. |
| [Chain (FK)](chain.md) | Spine, neck and head. |
| [Two-Bone Limb](two-bone-limb.md) | Arms, and legs shaped like a person's. |
| [Digitigrade Leg](digitigrade-leg.md) | Animal legs with a raised hock. |
| [Digits](digits.md) | Fingers, toes, talons. |
| [Wing](wing.md) | A wing that flaps and folds with an arm. |
| [Fan](fan.md) | Tail feathers, a crest, a frill. |
| [Dynamic Chain (Tail)](dynamic-chain.md) | Tails, ears, hair that swing by themselves. |
| [Prop Chain](prop-chain.md) | A tail or trunk played with a tracked rod or a hand. |
| [Curve to Bone](curve-to-bone.md) | A jaw, eyelid or ear bone moved by a face curve. |
| [Curve Remap](curve-remap.md) | Morph targets and material parameters driven by face curves. |
| [Eyes](eyes.md) | Eye bones that follow the performer's gaze. |
| [Control Rig](control-rig.md) | A region you want to build yourself in Control Rig. |
| [Physics Region](physics-region.md) | Making part of the character limp under engine physics. |

## Settings every module has

| Setting | Default | What it does |
|---|---|---|
| **Enabled** | On | When off, the module is skipped and its bones keep what they had. |
| **Performer Slot** | `Body` | Whose motion the module reads. |
| **Weight** | 1 | Mixes the module's result over the pose it received: 0 has no effect, 1 is full. Curves are multiplied by it instead. |

A module does nothing until its slot has a calibrated performer. That includes
[Dynamic Chain](dynamic-chain.md), which reads no performer by default. The slot's hand-over mix [multiplies every module's weight](../performing.md#hand-over-between-an-animation-and-a-performer).

## Order matters

Modules run from the top of the list to the bottom, and moving a bone carries its children along.
Put a module after the ones that move its parent bones:

1. Root (Pelvis)
2. Spine and neck
3. Arms, legs and wings
4. Fingers, fans, face and eyes
5. Dynamic Chains, last, so that they swing with everything above

When two modules write the same bone, the later one wins, in proportion to its weight.

## Bone and joint names

- **Puppet** bones are your mesh's own. The lists show them once **Target Mesh** is set.
- **Performer** joints always use the UE5 mannequin's names, such as `upperarm_l`, whatever your
  capture system calls them. A [performer profile](../capture-systems.md#match-the-bone-names)
  does the translation. A tracked prop has a single joint called `prop`.
- **Curves** are typed by hand. Face curves use ARKit's names, such as `jawOpen`.

Keep left on left. The plugin cannot mirror a performance: giving the character's left arm the
performer's right joints does not reverse the movement.

## When a module cannot run

If a bone, joint or curve is missing, the module is skipped and the rest of the character carries
on. The Output Log says which module and why, for example `module ... cannot run: the puppet has no
bone 'tail_05'`. [Troubleshooting](../troubleshooting.md#a-module-cannot-run) lists the reasons.
