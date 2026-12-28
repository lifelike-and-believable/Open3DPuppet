# Physics Region

Makes part of the character go limp, or stiffen again, under Unreal's own physics, while you
perform. The module moves nothing by itself. It sends an amount to the engine's **Rigid Body With
Control** node, which does the simulating.

For a tail or ears that only need to swing, use a [Dynamic Chain](dynamic-chain.md), which needs
none of this setup.

This has not yet been tried on a character in a running editor.

## Set it up

You need a physics asset on the mesh with bodies on the bones that should be physical. You make
bodies in the Physics Asset editor.

1. In the AnimGraph, add **Rigid Body With Control** after Puppet Solve.
2. On that node, under **Character Setup Data**, add a limb for each region. Give it a **Limb
   Name**, such as `Tail`, and a **Start Bone**, the bone of the region nearest the body. A limb
   takes every body below its start bone that no earlier limb has taken, so list tails, legs and
   head before a limb that starts at the pelvis.
3. Set the limb's default strength and damping to hold the performer's pose. The module works from
   those values.
4. Add **Make Physics Region Parameters**. Set **Anim Instance** to **Self**, and list the limb
   names in **Regions**. Connect it to the node's **Control and Modifier Parameters** pin.
5. On the Puppet Asset, add one Physics Region module per limb, below the modules that pose it,
   with **Region** set to the limb's name.

## Settings

| Setting | Default | What it does |
|---|---|---|
| **Region** | `Tail` | The limb's name, spelled the same as on the node. |
| **Physics Weight** | 0 | 0 holds the pose as set up. 1 lets the region go limp. |
| **Damping** | 0 | Extra damping. 1 doubles it. |

**Physics Weight** and **Damping** each have a **Weight** for a fixed amount, and a **Curve**, so a
performer can play it, for example with a [finger curl](../capture-systems.md#fingers).

## Good to know

- The physics follows a change one frame late.
- If the Output Log fills with `Failed to find control with name`, a name in **Regions** does not
  match a limb.
- A region left out of **Regions** has no effect, and nothing is logged.
- Like every module, it works only while its slot has a calibrated performer.
- Engine physics does not repeat exactly. If you record a performance to play back later, record
  the character's final pose as well as the performer.
- Do not put a Dynamic Chain on the same bones.
