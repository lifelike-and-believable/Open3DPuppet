# Capture systems

Open3DPuppet takes performers from Unreal's Live Link. Any system that can stream to Live Link
works, usually through a plugin from its maker. This page says what the puppet needs from the
stream, how to match bone names, and what to know about each system.

## What the puppet reads

| Live Link role | What it is | How the puppet sees it |
|---|---|---|
| Animation | A skeleton: a body, with or without fingers | Joints, and any curves sent with them |
| Transform | One tracked object: a rod, a prop | A single joint called `prop` |
| Basic | Values only: a face app | Curves |

Each subject goes into one slot through a cast entry, and each is calibrated separately.

## Connect a performer

1. Install the maker's Unreal plugin, made for your version of Unreal. Check this first. Plugins
   often arrive weeks or months after an Unreal release.
2. Start streaming, and add the source in **Window > Virtual Production > Live Link**. The subject
   should have a green dot.
3. [Match the bone names](#match-the-bone-names), if they are not the mannequin's.
4. On the Puppet Solve node, set the cast entry's **Subject**, and its **Profile** if you made one.
5. [Calibrate](quick-start.md#5-go-live) in the T-pose.

## Match the bone names

Modules ask for joints by the UE5 mannequin's names: `pelvis`, `spine_01`, `upperarm_l`. If your
system uses other names, a **Puppet Performer Profile** translates.

1. Choose **Add > Puppet > Puppet Performer Profile** in the Content Browser.
2. While the performer streams, set **Source Subject** and press **Map from Live Link Subject**. For
   a recorded take, set **Source Skeleton** and press **Map from Skeleton**.
3. Read **Mapping Result**. It names the scheme that fitted best, and any joints it did not find.
4. Look through **Canonical to Source** and fix what is wrong. The left column is the mannequin's
   name, the right column is the source's. If a bone is not in the list, set **Source Skeleton** to an
   imported skeleton that has it, or add the name to a scheme in Project Settings (below).
5. Set the profile on the cast entry.

If the result is "The bones already use canonical names", you do not need a profile, unless
`spine_05` is among the joints not found. In that case map `spine_05` to the top bone of the source's
spine, which is `spine_03` on the older UE4 mannequin. Missing eyes are normal.

**Do this mapping with the real stream before a show day.** The built-in names come from Unreal's
own templates for each system's skeleton (for VMC, from another plugin's source). None has been
checked against a live stream, and systems change their names between versions and export settings.

To correct a scheme for the whole project, or to add your own, open **Project Settings > Plugins >
Open3DPuppet > Naming Schemes**. Then press the map button again.

After you change a profile that a running puppet is using, stop and start play, or recompile the
Animation Blueprint. The change is not picked up until then.

### The built-in schemes

| Scheme | Spine, bottom and top | Fingers | Eyes |
|---|---|---|---|
| UE5 Mannequin | `spine_01`, `spine_05` | Yes | Yes |
| Xsens | `Spine`, `Spine3` | Yes | No |
| OptiTrack / Motive | `spine_01`, `spine_02` | No | No |
| Rokoko | `Spine1`, `Spine4` | Yes | No |
| Vicon | `Spine`, `Spine3` | Yes | No |
| Qualisys | `Spine`, `Spine2` | Yes | No |
| Sony Mocopi | `torso_1`, `torso_7` | No | No |
| Move One | `Spine`, `Spine1` | Yes | No |
| HumanIK / Motionbuilder | `Spine`, `Spine3` | Yes | No |
| Mixamo | `Spine`, `Spine2` | Yes | No |
| Unity humanoid / VMC | `Spine`, `UpperChest` | Yes | Yes |

Several of these share most of their names, so **Mapping Result** may name a different system from
yours, or two at once. That is fine as long as the bones are right. Capital letters, a prefix such
as `mixamorig:`, and a prefix that every bone shares are ignored.

"No" for fingers means only that the scheme has no names for them. If your stream has fingers, add
them to the profile by hand.

## Notes for each system

What follows is what the makers' own pages said in December 2026. We have not tested these systems
with Open3DPuppet. The makers' pages are the place for installation and network settings.

| System | Maker's page | Good to know |
|---|---|---|
| Rokoko | [Streaming to Unreal](https://support.rokoko.com/hc/en-us/sections/4410471709201-Unreal-Plugin) | Rokoko's guide takes the face from a Live Link Face source and joins it to the body in a virtual subject. |
| Xsens MVN | [Unreal integration](https://www.xsens.com/integrations/unreal-engine) | Finger data is streamed. Each prop is a subject of its own, with the Transform role. |
| Vicon | [Unreal plugin](https://www.vicon.com/software/plugins-integrations/unreal-engine/) | Props and objects can be streamed with the Transform role, each as its own subject. |
| OptiTrack Motive | [Live Link plugin](https://docs.optitrack.com/plugins/optitrack-unreal-engine-plugin/unreal-engine-optitrack-live-link-plugin) | Set **Bone Naming Convention** to **UnrealEngine** in Motive. The built-in scheme assumes it. |
| Qualisys | [Unreal integration](https://www.qualisys.com/integrations/unreal-engine/) | Skeletons and rigid bodies each arrive under the name they have in QTM. Rigid bodies have the Transform role. |
| Sony mocopi | [Unreal setup](https://xyn.sony.net/en/developer/setup/mocopi/unrealengine/moveactor) | The subject is called `MocopiSkeleton` unless you change it. The built-in scheme has no fingers. |
| Move AI | [Streaming from Move Live](https://docs.move.ai/knowledge/streaming-data-from-move-live-to-unreal-engine) | This page covers Move Live. We found none for streaming from Move One, whose naming scheme is still useful for its exported takes. |
| VMC protocol | Depends on the Live Link plugin you use | For apps that send VMC, common with VR avatars. The scheme uses Unity's humanoid bone names. |

**Mixamo** is not a capture system, but its animations make good test performers. Import one with
its skeleton, make a profile with **Map from Skeleton**, and
[play it as a take](performing.md#play-a-recorded-take).

**Live Link Hub**, Epic's separate app, can collect several sources and pass them on to Unreal. It
can also join two subjects into one. See
[Epic's page](https://dev.epicgames.com/documentation/unreal-engine/live-link-hub-in-unreal-engine).

## Faces

Face modules read curves named as ARKit names them: `jawOpen`, `eyeBlinkLeft`, `browInnerUp`.
Epic's Live Link Face app sends these in its **ARKit** mode; see
[Epic's instructions](https://dev.epicgames.com/documentation/unreal-engine/recording-face-animation-on-ios-device-in-unreal-engine?lang=en-US).
The app's MetaHuman Animator mode is a different route, and we have not tried it with a puppet.

1. On the Puppet Asset, add `Face` to **Performer Slots**.
2. Add [Curve to Bone](modules/curve-to-bone.md), [Curve Remap](modules/curve-remap.md) or
   [Eyes](modules/eyes.md) modules, with **Performer Slot** set to `Face`.
3. Add a cast entry for `Face`, with the face subject.
4. Calibrate the face subject while the performer looks straight ahead with a relaxed face. Curves
   are measured from that, so a performer whose resting mouth is slightly open does not open the
   character's.

If the face and the body arrive as one subject, joined by the capture system or by a Live Link
virtual subject, leave the face modules on `Body`. The performer then needs a relaxed face as well
as a T-pose when calibrating.

If your source uses other names for its curves, add them by hand to **Curve Canonical to Source**
in the profile. The map buttons do not fill it in.

## Fingers

If the body subject includes finger bones, the [Digits](modules/digits.md) module reads them. Some
gloves stream as a subject of their own. Give that a slot, with the Digits module on it, and
calibrate it separately, with the hand flat.

Fingers also give you ten extra controls. For each finger with all three joints, the plugin makes a
curve from how far it is bent: `curl_index_l`, and so on for `thumb`, `middle`, `ring` and `pinky`,
with `_l` or `_r`. It is 0 as calibrated and 1 when each joint has bent 90 degrees. Use it wherever
a module asks for a performer curve, to open a beak or let a tail go limp.

## Tracked props

A rod or other rigid body needs the Transform role. The puppet sees one joint, `prop`. Give it a
slot, use a [Prop Chain](modules/prop-chain.md), and calibrate it while it is held at rest.

If your system sends props only as bones in the body's skeleton, choose a joint from the list and
map it to the prop's bone in the profile.

## Unreal's side

- **Timing** is set per source, in the Live Link window. If a face runs ahead of a body, that is
  where to line them up.
- **Several machines:** Windows Firewall often blocks the first connection. If nothing arrives,
  allow Unreal through it and check that both machines are on the same network.
