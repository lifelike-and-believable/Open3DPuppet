# 0013: Performer drop-out

- **Status:** Proposed (the default is confirmed, maintainer 2026-12-28; the rest is pending maintainer sign-off)
- **Date:** 2026-12-28
- **Related:** [ADR 0004](0004-multiple-performers.md) (its open question 1), [ADR 0008](0008-animation-sources-and-handoffs.md) (hand-offs and the offset), [ADR 0002](0002-puppet-module-architecture.md) (the solve context), WP-20

## Context

In a live show a performer's stream can stop: a suit loses its wireless link, an optical system
loses the actor, a capture PC restarts. ADR 0004 left open what the slot does then, asking whether
it should fall back to another slot.

Before this decision the slot kept its last pose, with three problems:

- Nothing reported the loss. The slot still read as driving, in the log and in the Puppet Session
  panel.
- The puppet stayed frozen until someone acted, whatever the moment in the show.
- When the stream came back, the puppet snapped to wherever the performer now stood, and to their
  new pose, in one frame.

Live Link already decides when a subject has stopped. A subject whose last frame is older than the
project setting **Time Without Frame to be Considered as Invalid** (half a second by default) is
`Unresponsive`, and it still evaluates to its last frame
(`Engine/Plugins/Animation/LiveLink/Source/LiveLink/Private/LiveLinkSubject.cpp:1133`,
`LiveLinkSettings.cpp:23`, UE 5.8.4). `ILiveLinkClient::GetSubjectState`
(`Engine/Source/Runtime/LiveLinkInterface/Public/ILiveLinkClient.h:226`) reports it, along with
subjects that were removed or disabled.

## Decision drivers

1. Nothing looks broken to an audience: no T-pose, no jump to the origin, no snap on return.
2. The default is safe on a puppet nobody has set up for a drop-out.
3. The operator can see it happened.
4. Simple enough to trust in a show (maintainer's 1.0 scope: "a simple fallback, such as hold the
   last pose or blend to the clip").

## Options considered

### Option A: hold the last pose

- Pros: needs no set-up; a short loss passes almost unseen; already what the puppet did.
- Cons: a long loss leaves a frozen puppet, mid-gesture.

### Option B: hold briefly, then blend to the animation

The slot blends to the Puppet Solve node's input pose, as in a hand-off back to the animation.

- Pros: the puppet looks alive through a long loss. The input pose is local to its parents, so a
  tail or wing on this option follows the body.
- Cons: needs an animation in the node's Source pose that suits any moment. Without one, a root slot
  would take the puppet to its reference pose at the actor's origin, the worst of the outcomes in driver 1.

### Option C: fall back to another slot

What ADR 0004 asked about: the body's performer takes over the tail.

- Pros: no animation needed.
- Cons: a slot's modules name the joints of the performer they were set up for. A tail driven by a
  rod's `prop` joint finds no `prop` on the body's performer, so each module would need a second
  mapping and a second calibration. The case in the question, a tail that follows the body, is
  already covered by option B.

## Decision

1. **Per cast entry, with option A as the default and option B as a choice.** `FPuppetCastEntry`
   gains **Drop Out** (`Hold Last Pose` or `Blend To Animation`), **Drop Out Hold Time** (1 s, used by
   option B) and **Drop Out Blend Time** (1 s). They apply to Live Link subjects only; a clip does not
   drop out. Option A is the default because option B is only safe once somebody has connected an
   animation. The maintainer confirmed this default on 2026-12-28.
2. **Live Link says who is lost.** The node reads each subject's state on the game thread in
   `PreUpdate`. `Connected` and `Paused` count as sending: a paused subject was stopped on purpose.
   A slot is lost only if its performer has driven it before.
3. **The return blends, and the puppet does not jump.** Over the blend time, the performer's local
   transforms and curves blend from the held ones. Their place and facing on the stage are theirs
   from the first frame, and the Root module captures a new hand-off offset that keeps the puppet
   where it was held. That offset then converges as after a hand-off (ADR 0008), by default only
   while the performer moves. A puppet without a Root module blends facing with the rest of the pose.
4. **A return after the fallback has finished is a hand-off.** The puppet is on the animation by
   then, so the slot re-centres (ADR 0008) and blends back up.
5. **It is reported.** The node logs the loss as a warning and the return as a normal line, once
   each. The slot's status carries `bPerformerLost`, and the Puppet Session panel shows it.
6. **No option C in 1.0.**

The module contract (ADR 0002) gains one field: `FPuppetSolveContext::bPerformerReturned`, set for
the frame the performer is back. Only the Root module reads it. Other modules need no change.

## Consequences

- Existing puppets keep their behaviour during a loss, and stop snapping after it.
- Casting an understudy into a lost slot blends in too, if they stream the same skeleton. Their
  calibration binds the slot again, though, so the puppet slides to their place over the blend time
  instead of staying where it was held.
- A performer who returns with other bones starts afresh: there is nothing to blend from, and the
  slot needs a calibration for the new skeleton, as before.
- A held slot that places its bones on the stage rather than under the body (a Prop Chain in Stage
  space, or wings, which follow the performer's own facing) keeps pointing the same way while the
  body turns. Such slots are better on `Blend To Animation`.
- A loss shorter than Live Link's setting is not detected, so a performer who moves far within half a
  second still snaps. Lowering the setting catches shorter losses.
- **Virtual subjects hide a loss.** Live Link reports a virtual subject as connected while it has any
  frame (`Engine/Source/Runtime/LiveLinkInterface/Private/LiveLinkVirtualSubject.cpp:93`), so a slot
  cast to one holds its pose and says nothing. Cast the performer's own subject where this matters.
- Editing the puppet asset's structure or calibrating during a loss binds the puppet again and forgets
  the held place, as it forgets the hand-off offset.

## Open questions for the maintainer

1. Is `Hold Last Pose` the right default, rather than `Blend To Animation`?
   **Answered (maintainer, 2026-12-28): yes.**
2. Are 1 second of hold and 1 second of blend right on stage? To be tuned at the desk.
3. Should losing a performer also raise a Blueprint event, so that a show can cue a light or an
   understudy? Not built; the Puppet Performance Component would be its place.
