# Troubleshooting

Start with the Output Log (**Window > Output Log**), filtered on `LogOpen3DPuppet`. The plugin
reports each change once, so look back to when you compiled or pressed Play. Then look at the
slot's state in **Tools > Puppet Session**.

- [The character does not move at all](#the-character-does-not-move-at-all)
- [It moves, but wrongly](#it-moves-but-wrongly)
- [Part of it does not move](#part-of-it-does-not-move)
- [A module cannot run](#a-module-cannot-run)
- [During a session](#during-a-session)
- [Setting up](#setting-up)

## The character does not move at all

| What you see | Cause and fix |
|---|---|
| The character is not listed under **Running puppets** | Its Animation Blueprint is not running, or has no Puppet Solve node. Check the mesh component's **Anim Class**. If you are not playing, turn on **Update Animation in Editor** on the component. |
| `no performer data`, or **No data** | Nothing has arrived. Check that the subject has a green dot in the Live Link window, that the cast entry's **Subject** is spelled the same, and that its **Slot** is one of the Puppet Asset's **Performer Slots**. |
| `performer not calibrated`, or **Not calibrated** | [Calibrate](quick-start.md#5-go-live). Calibrations are forgotten when the editor closes, unless you [save them](quick-start.md#6-keep-the-calibration). |
| `calibration is from a different skeleton` | The performer's bones have changed, for example because of an export setting or a different actor in the capture software. Calibrate again, and save it again if you use a **Saved Calibration**. |
| `driving`, but the character stands still | See below. |

If the slot is driving and nothing moves:

- The performer may have stopped streaming. A slot stays on **Driving** and holds the last pose.
  Check the dot in the Live Link window.
- The slot may be under the animation. In the Puppet Session panel, check that **Control** is at 1.
- The modules may not be running. Look in the log for [`cannot run`](#a-module-cannot-run), and
  check **Enabled** and **Weight** on each.
- Puppet Solve's output may not be connected to **Output Pose**, or a later node may overwrite it.

**Calibrating fails** with `Cannot calibrate ...`: `the subject has no frame` means that the name is
wrong, or that the subject is not streaming yet.

## It moves, but wrongly

| What you see | Cause and fix |
|---|---|
| Walks sideways or backwards when the performer walks forward, or leans to the side when they lean forward | The performer faced another way when they calibrated. Set **Alignment yaw** to 90, -90 or 180 and calibrate again. For a take, set **Calibration Alignment** on the cast entry. |
| Arms always too high or too low | The performer's calibration pose and the character's rest pose differ. See [Match the rest poses](quick-start.md#match-the-rest-poses). |
| Everything twisted or bent, all the time | The performer was not in the T-pose when captured. Calibrate again. With a take, check **Clip Calibration**. |
| The character stands far from its actor | It is placed relative to where the performer calibrated. Calibrate again with the performer on their start mark. |
| Feet slide | Set **Effector Mode** to **Pelvis Relative** on both legs, and leave **Horizontal Scale** on the [Root module](modules/root.md) at 1. |
| Feet float or sink | Adjust **Height Offset** on the Root module. |
| Strides far too long or short, or the character hovers | Check **Pelvis Bone** on the Puppet Asset. The character's scale comes from its height. |
| Hands do not meet when the performer's do | Expected if the proportions differ. Try **Pelvis Relative** or **Absolute** as the arm's [Effector Mode](modules/two-bone-limb.md). |
| An elbow or knee bends the wrong way | If the limb is straight in the mesh's own pose, set **Pole Direction** on it, then turn its **Enabled** off and on. If it is slightly bent the wrong way there, give the puppet a [Rest Pose](quick-start.md#match-the-rest-poses). |
| Left and right are swapped | Check the profile, and that each left module names the performer's left joints. Mirroring on purpose is not possible. |
| The spine twists too far when the performer turns around | Bring the [Chain](modules/chain.md)'s **Amplification** back towards 1. |
| The eyes look left when the performer looks right | Reverse the sign of **Yaw Axis** on the [Eyes module](modules/eyes.md). |
| The head tilts or the neck stretches oddly | Check that the profile's `spine_05` is the last bone below the neck, and that `neck_01` and `head` are right. |
| Fingers swing sideways or roll instead of curling | The character's fingers do not point the way the performer's did at calibration. See [Digits](modules/digits.md#the-digits-must-point-the-same-way-as-the-fingers). |
| A take plays, but the character walks on the spot | Turn off **Force Root Lock** in the animation, and check **Drive Translation** on the Root module. |
| The character jumps back every few seconds | The take is looping. Turn off **Loop**, or use a longer one. |

## Part of it does not move

- Look for [`cannot run`](#a-module-cannot-run) in the log.
- Check the module's **Performer Slot**. A module on `Face` waits for the face to stream and be
  calibrated.
- `reads slot 'X', which the puppet does not declare`: the module's **Performer Slot** is not in
  the Puppet Asset's **Performer Slots**. Add it there, or change the module.
- Another module further down the list may write the same bones.
- **A face does not move:** check that the character has the curve or bone, that the names are
  ARKit's, and that the Live Link Face app is in ARKit mode. Takes played from an animation carry no
  face.

## A module cannot run

The log says `Puppet ...: module ... cannot run:` and one of these reasons. The other modules carry
on. The puppet tries again when you change the setup or calibrate.

| Reason | What to do |
|---|---|
| `the performer has no joint 'X'` | The source has no such joint, or calls it something else. Map it in a [profile](capture-systems.md#match-the-bone-names). |
| `the performer has no curve 'X'` | Check the spelling, and that the module is on the slot the face is cast into. |
| `the performer has no chain from 'A' to 'B'` | One of the two is missing, or the second is not below the first. For Digits, the source may have no fingers. |
| `the puppet has no bone 'X'`, `the puppet has no chain from 'A' to 'B'` | The mesh has no such bones. Set **Target Mesh**, and pick from the lists. |
| `the puppet has no pelvis bone` | Set **Pelvis Bone** on the Puppet Asset. |
| `the puppet's limb is straight in its reference pose` | Set **Pole Direction** on the [limb](modules/two-bone-limb.md), then turn its **Enabled** off and on. |
| `only a module on the root slot may drive translation` | Turn off **Drive Translation** on that Root module, or move it to the root slot. |

For the rest, see "If it does not run" on the [module's page](modules/README.md).

## During a session

**A performer drops out.** The character holds the last pose. When the stream returns under the same
name with the same bones, it carries on, and no calibration is needed. If a drop-out would look bad, hand
the slot to an animation with [**To animation**](performing.md#hand-over-between-an-animation-and-a-performer).

**The character jumps when a setting changes.** Tick boxes, names and lists set the puppet up again
and drop the offset kept from a hand-over. So does calibrating again. Numbers on a module do not. See
[Tune while it runs](performing.md#tune-while-it-runs).

**A hand-over does nothing.** The actor needs a **Puppet Performance** component, and the slot's
name must match exactly. The slot must read **Driving**: with no calibrated performer, the character
stays on the animation. If you are not playing, the viewport must be real-time.

**After a hand-over the character stands off its mark.** That is the offset being worked off, only
while the performer moves. Ask them to walk, or shorten **Convergence Time** on the
[Root module](modules/root.md#after-a-hand-over).

**A profile change has no effect.** Stop and start play, or recompile the Animation Blueprint.

**A new calibration is ignored, or an old one is used.** A calibration made or applied since the
editor started always wins over **Saved Calibration**. Press **Clear** in the Puppet Session panel
to return to the saved one.

**A tail does not swing.** It needs its slot to have a calibrated performer, and it follows the slot
when that is handed over to an animation. See [Dynamic Chain](modules/dynamic-chain.md).

**A tail whips or resets on a cut.** The swing restarts when the actor moves further than
**Teleport Distance** in one frame. Lower it if your cuts are shorter than 200 cm, or raise it if the
actor moves that fast by itself.

## Setting up

| What you see | Cause and fix |
|---|---|
| **Puppet** is not in the Add menu, or there is no Puppet Solve node | The plugin is not enabled, or the project was not compiled with it. |
| `Set Target Mesh first.` | Propose Modules reads the mesh's bones. |
| `Propose Modules fills an empty module list` | Remove the modules to start over. |
| `No naming scheme ... names the mesh's bones` | Add the modules by hand, or add a scheme for your rig in [Project Settings](capture-systems.md#match-the-bone-names). |
| `Live Link subject 'X' has sent no bones yet` | The subject is not streaming, or it is a face or a prop, which need no bone names mapped. |
| `rest pose ... cannot be used` | **Rest Pose** is an additive animation, or has no skeleton. Use a normal one. The mesh's own pose is used until then. |
| `animation ... cannot play as a performer` | The same, for the take in the cast entry. |

## Ask for help

[Open an issue](https://github.com/lifelike-and-believable/Open3DPuppet/issues) with the lines from
`LogOpen3DPuppet`, your Unreal version, the capture system and its plugin version, and what the
Puppet Session panel shows. A capture system's real bone names are especially welcome, since the
built-in ones have not been checked against live streams.
