# Open3DPuppet user guide

Open3DPuppet lets performers drive a character in Unreal Engine live, from motion capture, or from
a recorded take. You describe the character once, as a list of modules (root, spine, arms, legs,
tail, face), and connect a performer. The character does not have to be shaped like the performer.

You need Unreal Engine 5.8 or 5.9 on Windows (Win64), a skeletal mesh, and a capture system with
a Live Link source. To try it without a capture system, use any animation of a person.

| Page | Read it when |
|---|---|
| [Quick start](quick-start.md) | You have a character and want to see it move. |
| [Capture systems](capture-systems.md) | You are connecting a suit, cameras, a face app, or a tracked prop. |
| [Performing](performing.md) | You are running a session: calibrating, tuning, handing the character between an animation and a performer, using several performers. |
| [When a performer drops out](performer-drop-out.md) | You want to choose what the character does when a performer's stream stops. |
| [Modules](modules/README.md) | You want to know what a module does and what its settings change. |
| [Troubleshooting](troubleshooting.md) | The character does not move, or moves wrongly. |

## The words used here

- **Performer:** the person or tracked object whose motion drives the character. It arrives as a
  Live Link subject, or as an animation of a person.
- **Puppet:** your character. The **Puppet Asset** holds its setup.
- **Module:** one part of the setup, driving one region of the character: a leg, the spine, a tail.
- **Slot:** a role a performer plays on the puppet. Most puppets have one, `Body`. A second
  performer who plays the tail gets a second slot.
- **Cast:** who plays each slot. It is set on the Puppet Solve node, so two actors can share one
  Puppet Asset and have different performers.
- **Calibration:** a capture of the performer standing in a known pose. All motion is measured
  from it, so a slot does nothing until its performer is calibrated.
- **Source pose:** the pose that goes into the Puppet Solve node, for example an idle animation.
  Bones that no module writes keep it.

## What has not been tested yet

This is an early version. The solvers have automated tests, but the plugin has not yet been
through a full session with live performers. In particular:

- The bone names in the built-in [naming schemes](capture-systems.md#match-the-bone-names) come
  from Unreal's own skeleton templates, or from another plugin's source. None was checked against a
  live stream.
- Menu names and button names were taken from the plugin's code and may differ slightly from what
  you see.
- The plugin has been built and tested on Unreal Engine 5.8 only so far, not yet on 5.9.
- The plugin has not been run in a packaged game. It does not load on a dedicated server.

If something here does not match what you see, please
[open an issue](https://github.com/lifelike-and-believable/Open3DPuppet/issues).
