# Prop Chain

Lets a puppeteer play a tail, trunk or tentacle with a tracked rod, or lets a performer play it
with a hand.

The turn of the rod since it was calibrated is spread along the chain, or applied to the whole
chain as one piece. Only the rod's rotation is used, not its position.

## Set it up

1. Give the puppeteer a [slot](../performing.md#several-performers-on-one-character), such as
   `Tail`, and set **Performer Slot** on the module to it.
2. Cast the rod's Live Link subject into that slot. Leave **Performer Joint** as `prop`.
3. Set **Puppet Start** and **Puppet End** to the chain's base and tip.
4. Hold the rod where the tail should be at rest, and calibrate its subject.

To play the chain with the body performer's hand instead, keep the slot as `Body` and set
**Performer Joint** to `hand_l`, and **Space** to **Stage**. With **Parent**, a turn of the performer's
body would count twice, since the hand turns with the body.

## Settings

| Setting | Default | What it does |
|---|---|---|
| **Shape** | Bend | **Bend**: the base keeps still and the tip turns fully with the rod. **Rigid**: the whole chain turns as one. |
| **Space** | Parent | **Parent**: the rod's motion is added to the body's, so the tail goes along when the body turns. **Stage**: the tip points where the rod points, whatever the body does. |
| **Amplification** | 1 | Scales the rod's turn, so that a small movement of the wrist can make a large one of the tail. |
| **Smoothing** | 0 s | Calms a jittery track. About two thirds of a change arrives in this time, so higher values lag. |

To add some swing of its own, put a [Dynamic Chain](dynamic-chain.md) on the same bones, below this
module in the list.

## If it does not run

`the performer has no joint 'prop'` means that the slot is cast with something that is not a
tracked prop. The subject must have the Transform role. For a subject with bones, choose one of its
joints.
