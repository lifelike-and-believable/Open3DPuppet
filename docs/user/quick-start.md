# Quick start

This page takes a character from a skeletal mesh to moving under a performer. It uses a recorded
animation first, because that shows whether the character is set up right before a capture system
is involved. If you want to go straight to live motion, do steps 1 to 3 and then
[step 5](#5-go-live).

You need a skeletal mesh with arms, legs and a spine. The Unreal mannequin from the Third Person
template works. The plugin has no sample content of its own.

## 1. Enable the plugin

1. Put the plugin in your project's `Plugins` folder, or install it to the engine. If you have the
   source rather than a built package, the project has to be compiled, which needs Visual Studio.
2. Open **Edit > Plugins**, search for `Open3DPuppet`, tick it, and restart the editor. It turns on
   the Live Link, Control Rig and Physics Control plugins it needs.

## 2. Describe the character

1. In the Content Browser, choose **Add > Puppet > Puppet Asset** and open the new asset.
2. Set **Target Mesh** to your skeletal mesh.
3. Under **Setup**, press **Propose Modules**.

**Setup Result** says what it made. For a person-shaped mesh, expect a root, a spine, a neck, two
arms, two legs, fingers if the mesh has them, and a swinging chain for a tail or ears.

If it says that no naming scheme names the mesh's bones, the mesh uses names the plugin does not
know. If it lists only a few modules, or swinging chains where the arms and legs should be, a few
names matched by chance: remove all the modules. In both cases, add them yourself:

1. Set **Pelvis Bone**.
2. Add **Root (Pelvis)**, a **Chain (FK)** for the spine, another for the neck, and a **Two-Bone
   Limb** for each arm and leg.
3. On each one, set the **Performer** joints as well as the **Puppet** bones. A new limb always reads
   the performer's left arm, and a new chain the spine. For the left leg, for example, the performer's
   joints are `thigh_l`, `calf_l` and `foot_l`; for the neck, `neck_01` to `head`.
4. On the legs, set **Effector Mode** to **Pelvis Relative**.

The [module pages](modules/README.md) explain each one.

Two things to check by eye:

- **Limbs that are perfectly straight** in the mesh's own pose need a **Pole Direction**. Without
  one the log says so and that limb does not move. See [Two-Bone Limb](modules/two-bone-limb.md).
- **Animal hind legs** get a Two-Bone Limb if the names match a person's. Replace it with a
  [Digitigrade Leg](modules/digitigrade-leg.md).

Save the asset.

## 3. Add it to an Animation Blueprint

1. Create an Animation Blueprint for your mesh's skeleton and open its **AnimGraph**.
2. Right-click, find **Puppet Solve** in the **Puppet** category, and add it.
3. Connect an idle animation to its **Source** pin, and its output to **Output Pose**. The idle is
   what the character does when nobody drives it.
4. Select the node and set **Puppet** to your Puppet Asset.
5. Add one entry to **Cast**. Leave its **Slot** as `Body`.
6. Compile.

## 4. Test it with an animation of a person

The cast entry can play a recorded performance in place of a live one. Use an animation on a
human skeleton with the UE5 mannequin's bone names. The walk from the Third Person template is a good
one.

1. In the cast entry, set **Source** to **Animation**, and **Animation** to the clip.
2. Set **Clip Calibration** to **Reference Pose**.
3. Compile, and look at the preview.

The character should walk, and travel as the clip does. When the clip loops, the character jumps
back to the start; that is the clip, not a fault. If it walks sideways, set **Calibration Alignment**
to a yaw of 90 or -90.

If the arms are held too high or too low all the time, the mesh and the clip's skeleton stand
differently in their reference poses. See [Match the rest poses](#match-the-rest-poses). If the
character does not move, open the Output Log, filter on `LogOpen3DPuppet`, and go to
[Troubleshooting](troubleshooting.md).

If the clip's skeleton has other bone names, such as a Mixamo clip, make a
[performer profile](capture-systems.md#match-the-bone-names) and set it as the entry's **Profile**.

## 5. Go live

If your mesh is modelled in an A-pose, as the UE5 mannequin is, [match the rest
poses](#match-the-rest-poses) first. Step 4 can look right without it, because the clip's skeleton and
the mesh then share the same A-pose. A live performer in a T-pose does not.

1. Connect your capture system to Unreal through Live Link. [Capture systems](capture-systems.md)
   has notes for each. Check that the subject has a green dot in **Window > Virtual Production >
   Live Link**.
2. In the cast entry, set **Source** to **Live Link** and **Subject** to your performer. If the
   system does not use the mannequin's bone names, set **Profile** too. Compile.
3. Place the character in a level with this Animation Blueprint, and open **Tools > Puppet
   Session** in the main menu bar.
4. Press **Play**. To work without playing, turn on **Update Animation in Editor** on the
   character's skeletal mesh component, and make the viewport real-time.
5. Ask the performer to stand on their start mark in a T-pose: standing straight, arms out to the
   sides, palms down, facing the front of the stage.
6. In the panel, press **Calibrate** on the performer's row.

The slot changes from **Not calibrated** to **Driving**, and the character follows. The character
stands at its actor's position when the performer is on the spot where they calibrated.

If the character moves to the side when the performer walks forward, the two face different ways.
Set **Alignment yaw** to 90, -90 or 180 and calibrate again. This is common, since most Unreal
characters are modelled facing the Y axis. Turning the actor in the level does not fix it.

## 6. Keep the calibration

A calibration lasts until you close the editor. To keep it:

1. Choose **Add > Puppet > Puppet Calibration Asset** in the Content Browser.
2. In the Puppet Session panel, choose the asset in **Save captures to**, and press **Save to
   asset** on the performer's row. This captures the performer again, so they must be in the T-pose.
3. Save the asset, and set it as the cast entry's **Saved Calibration**.

Next time, the character follows as soon as the performer streams. Calibrate again whenever the
suit has been taken off, or the performer changes.

## Match the rest poses

Calibration says "the performer in this pose is the character in its rest pose". So the performer's
T-pose has to correspond to a T-pose on the character. By default the character's rest pose is the
mesh's reference pose, and many meshes, the UE5 mannequin included, are modelled in an A-pose with
the arms lowered.

If your mesh is not in a T-pose, do one of these:

- **Give the puppet a T-pose.** Make an animation on the character's skeleton that holds a T-pose,
  and set it as **Rest Pose** on the Puppet Asset. **Rest Pose Time** picks the frame. The
  animation must not be additive. If the log then says that an arm is straight, set the arm's
  [Pole Direction](modules/two-bone-limb.md). To play a take on this puppet afterwards, calibrate it
  from a frame where the person is in a T-pose, not from an A-posed skeleton's **Reference Pose**.
- **Calibrate in the mesh's pose.** Ask the performer to stand as the mesh stands. This is quick
  but less repeatable, since an A-pose is hard to hold at the same angle twice.

## Where to go next

- [Tune the modules](performing.md#tune-while-it-runs) while the performer moves.
- [Add a face](capture-systems.md#faces), [a tail](modules/dynamic-chain.md), or
  [a second performer](performing.md#several-performers-on-one-character).
- [Start on an animation and hand over to the performer](performing.md#hand-over-between-an-animation-and-a-performer).
