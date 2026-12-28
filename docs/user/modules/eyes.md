# Eyes

Turns the character's eye bones with the performer's gaze, within limits you set.

## Set it up

1. Set **Input** for what your source sends:
   - **Curves** (the default) reads ARKit's eye-look curves from a face app. All eight are needed:
     `eyeLookIn`, `eyeLookOut`, `eyeLookUp` and `eyeLookDown`, each for `Left` and `Right`.
   - **Bones** reads the performer's eye joints, **Performer Left Eye** and **Performer Right Eye**
     (`eye_l`, `eye_r`), relative to the head. On a character that faces +Y, as the mannequin and
     most Unreal characters do, this gives left and right but not up and down. Use **Curves** if you
     can.
2. For **Curves**, set **Performer Slot** to the slot the face is cast into.
   [Propose Modules](../quick-start.md#2-describe-the-character) puts Eyes on `Body`, where a suit
   alone sends no eye curves.
3. Pick **Puppet Left Eye** and **Puppet Right Eye**.
4. Check the directions. If the eyes roll or go the wrong way, change the axes below.

## Settings

| Setting | Default | What it does |
|---|---|---|
| **Yaw Axis** | 0, 0, 1 | The axis for looking left and right, in the eye bone's own space. |
| **Pitch Axis** | 0, -1, 0 | The axis for looking up and down. |
| **Max Yaw** | 30° | The furthest the eyes turn sideways. |
| **Max Pitch** | 20° | The furthest they turn up or down. |
| **Convergence** | 0 | 0 moves each eye by itself. 1 moves both by the average, which steadies a noisy track. |

To reverse a direction, reverse the sign of its axis. With **Curves**, the default **Yaw Axis** looks
the wrong way on an eye bone whose Z axis points up: use `0, 0, -1` there.

## If it does not run

- `the performer has no curve 'eyeLook...'`: the slot has no eye curves. See step 2.
- `the performer has no joint 'eye_l'`: with **Bones**, map the source's eye joints in the
  [performer profile](../capture-systems.md#match-the-bone-names).
- `the yaw or pitch axis is zero`: set the axis.
