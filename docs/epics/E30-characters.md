# E30: characters

## The shape

The character pipeline must be deterministic and split in two: `advance(dt)`
changes a pose at the game's fixed step, and `show(t)` interpolates it for a
picture. A character is a stack of pose layers. Feet and hands may correct a
clip, but scene3d does not ask the physics engine where the ground is. A game
gives that answer.

The existing `Animator`, `PoseLayer`, `Clip`, `ModelInstance`, humanoid names
and two-bone `Footing` are the right foundations. The examples below are the
proposed public shape, not code to add in this document.

## 1. Feet on the ground

The game writes a ground query and adds a layer once:

```velt
feet.begin((at) => heightOf(at))
animator.add(feet)
```

`Ground` may instead ray-test and return a height and surface turn. On every
fixed step the layer finds the ground beneath each ankle, turns the foot with
the surface, lowers the hips for the lower foot, and solves the thigh and shin
with the pole direction. It does not search. A planted foot keeps its world
place; a foot with no ground in reach releases over a short, fixed time.

The test uses slopes, stairs, stones, a missing ground answer and several step
sizes. It asserts that feet do not slide while planted, knees do not bend
backwards, hips stay high enough for both legs, and the poses after equal total
time are equal whatever the picture rate. A golden compares the interpolated
picture too.

Cost is two-bone arithmetic and one ground query per foot per step, with no
allocation after settling. It cannot invent ground: a game that returns no
height gets the soft release, and a query that changes between steps is the
game's responsibility. The layer remains a `PoseLayer`, so it runs after the
clip and before display interpolation.

## 2. Borrowed movements

The game names the source and target plans and asks for a retargeted clip:

```velt
const walk = retarget(clip, sourcePlan, targetPlan)
animator.play(walk, { loop: true })
```

`sourcePlan` and `targetPlan` use the humanoid names and chains already known
by `ragdoll/names.velt`. Retargeting maps named joints, removes the source
rest pose, applies the target rest pose, and scales translations by the
corresponding target limb lengths. The root's movement is an explicit option;
it must not silently move a character that is being driven by the game.

The test uses different proportions, missing optional fingers, rotated rest
poses and a clip with named hips, feet and hands. It asserts that the named
feet and hands arrive at the corresponding places, the target remains in its
rest pose where the source has no track, and repeated runs produce the same
local transforms.

The first version costs one joint map and one retargeted track set per clip;
sampling remains linear in the target joints. It cannot guess an unnamed or
ambiguous required bone: the error names the missing name and the model.

## 3. Layers by body part

The game supplies a joint mask and chooses replacement or additive blending:

```velt
animator.add(clipLayer(aim, { bones: plan.above("chest"), mode: "replace" }))
animator.add(clipLayer(recoil, { bones: plan.arms, mode: "add" }))
```

Layers are ordered. An upper-body layer changes only its mask, while the walk
continues below it; an additive layer adds rotations or translations to the
pose already present. A layer must declare whether its values are local to the
joint or additive to the sampled value, and must not write an unmasked joint.

The test plays a walk with an upper-body aim and an additive recoil. It checks
that legs and root match walk alone, masked joints match the layer, and removing
the layer restores the same pose without a rebuild. It also checks two layers
with overlapping masks have documented order.

Cost is one sample and blend per affected track, not a second model. Masks are
shared immutable plans. It cannot make a physically plausible torso from any
arbitrary clip; the clip and mask must use the same retargeted joint plan.

## 4. Moments

A clip carries named moments, separate from transform tracks:

```velt
clip.moments = [{ id: "left-foot-down", at: 0.31 },
                { id: "blade-hit", at: 0.74 }]
animator.events // the list produced by advance(), read once by the game
```

`advance(dt)` reports every moment whose time boundary was crossed, including
several crossings in one long step. Looping wraps the interval; reverse playback
reports the same ids in reverse order. A moment is reported once per crossing,
not once per rendered picture. Events are a list read after the step, not
callbacks, keeping the E19 update order deterministic.

The test uses small and large `dt`, loop boundaries, reverse playback and a
clip with two moments at one boundary. It asserts the same crossing sequence,
with no duplicate from interpolation or display rate.

Cost is a cursor and a short event list per playing clip. It cannot promise a
physical hit: it tells the game what the authored clip crossed.

## 5. Walking to running

The game provides clips with the same foot phase and blends by speed:

```velt
animator.blend("locomotion", { speed, clips: [walk, run] })
```

The blend keeps matching left/right foot phases together and changes playback
speed or stride distance according to the chosen locomotion policy. The game
may use the existing `walk` state and pace, but the phase is data shared by the
clips, not inferred from picture time.

The test moves speed slowly through walk, the blend and run, including a speed
change mid-step. It checks that feet do not jump phase, root distance is
continuous, and fixed-step replay is identical. A clip with incompatible
moments is rejected or must declare its remapping.

Cost is the samples and blends of the two neighbouring clips. It cannot solve
an authored run whose contacts are not marked in the same phase.

## 6. The chart is a data file

Character states belong in the same data-file rule as levels: one JSON thing
per line, a stable id, and links by id. For example:

```json
{"id":"standing","kind":"character-state","clip":"stand"}
{"id":"walking","kind":"character-state","clip":"walk"}
{"id":"jumping","kind":"character-state","clip":"jump"}
{"id":"stand-walk","kind":"character-rule","from":"standing","to":"walking","when":"speed > 0.1"}
```

The game opens/follows the file and supplies the values used by `when`; the
chart owns no code and cannot call game functions. A state machine advances
once per game step, chooses one rule deterministically, and exposes the active
state and transition to the editor. Stable ids make a changed line a changed
thing, so the running game can follow it without a build.

The test reads, follows and edits the file while running: standing to walking,
walking to jumping, an invalid link, two true rules and a repeated edit. It
checks one chosen transition, useful errors with file/line/id, no duplicate
transition, and the same result from text and the shipped form. It also checks
that a chart with no change costs no new state objects.

Cost is one parsed rule table and the active state's small working set; the
file is not recompiled. It cannot contain arbitrary expressions, loops or
cross-player state. Those limits keep it mergeable, inspectable and safe to
follow while the game runs.

## 7. Hands and faces

Hands use the same named chains, masks and two-bone correction as feet. A
future `Reach` layer should take a target and a pole, preserve the hand when it
is holding, and release softly when the target disappears. Scene3d needs the
joint pose and target transform, not an inventory or interaction rule.

Faces use glTF morph-target names and weights as another layer. Scene3d needs
the model's morph buffers and interpolation; the game decides expressions and
phonemes. Tests should verify that a facial layer does not alter body joints
and that missing optional morphs are reported without breaking body animation.

## How others do it

- [Unity Animator](https://docs.unity.com/en-us/engine/6000.7/manual/animation-section/animation-mecanim/class-animator)
  separates controller playback, update mode and culling. We take the explicit
  update/display boundary, but keep the game API smaller than a controller
  asset.
- [Unity humanoid retargeting](https://docs.unity.com/en-us/engine/6000.7/manual/animation-section/animation-mecanim/avatar-creationand-setup/retargeting)
  reuses clips through configured Avatars and a standard hierarchy. We take
  named plans and rest-pose mapping, without requiring a separate editor asset.
- [Unity Animation Rigging](https://docs.unity3d.com/Packages/com.unity.animation.rigging@1.2/manual/index.html)
  uses ordered constraint rigs for procedural and world interaction. We take
  ordered pose layers and use the app's ground function instead of a rig graph.
- [Unreal IK Rig and retargeting](https://dev.epicgames.com/documentation/en-us/unreal-engine/ik-rig-animation-retargeting-in-unreal-engine)
  maps source and target rigs of different proportions and uses IK for hand and
  foot contact. We take explicit source/target plans and contact correction;
  runtime retargeting is a later choice.
- [Godot AnimationTree](https://docs.godotengine.org/en/stable/tutorials/animation/animation_tree.html)
  provides blend trees, state machines and filtered tracks. We take masks and
  data-driven transitions, but keep the chart in the E26 line format.
- [Godot skeleton retargeting](https://docs.godotengine.org/en/stable/tutorials/assets_pipeline/retargeting_3d_skeletons.html)
  uses bone names, rest poses and profiles, including scale normalisation. We
  take those validation rules and the named humanoid plan.
- [ozz-animation runtime](https://guillaumeblanc.github.io/ozz-animation/documentation/animation_runtime/)
  samples, blends and converts local poses with data-oriented jobs; its
  [blend example](https://github.com/guillaumeblanc/ozz-animation/tree/master/samples/blend)
  keeps walk and run in sync and supports partial blending. We take local pose
  sampling, phase synchronisation and joint weights, while retaining Velt's
  fixed-step `advance`/`show` contract.

## Order and decisions

1. Feet: medium; one pose layer, ground contract and golden tests.
2. Retargeting: medium; named plans, rest poses and validation.
3. Body-part layers: medium; masks, additive blending and ordering.
4. Moments: small; authored crossings and event-list tests.
5. Walk/run: medium; phase data and speed blend.
6. Chart: medium; reader, live follow and state-rule tests.
7. Hands/faces: small contracts first; implementation follows the earlier layers.

The owner need only confirm whether root motion is opt-in (recommended) and
whether chart conditions may use a fixed set of comparisons (recommended).
Everything else follows the existing E19 and E26 contracts. No implementation
is included until this plan is approved.
