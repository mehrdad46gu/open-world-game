# Environmental Motion, Footsteps and Mud Response
## The Quiet Atlas

**Implementation status:** Native source foundation added. Unreal 5.9 compilation, Animation Blueprint setup, material authoring and in-editor behavior tests remain pending.

## 1. Design rule

Foot contacts are gameplay events, not effects guessed from movement speed. The animation must call `UFootstepSurfaceComponent::RegisterFootstep` from a left- or right-foot AnimNotify placed exactly on the contact frame. Do not call it every Tick: that would create sliding footprints and unrealistic mud accumulation.

## 2. Physical Materials and prototype test area

The Mehdasht Editor script creates and saves these Physical Material assets under `/Game/World/Physics`:

| Asset | Surface type | Prototype use |
|---|---|---|
| `PM_DeepMud` | `DeepMud` / Surface Type 1 | Deep mud patch |
| `PM_WetSoil` | `WetSoil` / Surface Type 2 | Wet soil patch |
| `PM_DrySoil` | `DrySoil` / Surface Type 3 | Main ground |
| `PM_Sand` | `Sand` / Surface Type 4 | Sand patch |
| `PM_LooseGravel` | `LooseGravel` / Surface Type 5 | Loose gravel patch |

The prototype test course places separate, collision-enabled patches of deep mud, wet soil, sand and loose gravel away from the cabin and river. The remaining ground slab uses dry soil. The Editor script assigns each Physical Material through the Static Mesh Component's physical-material override. These are graybox test patches, not the finished terrain art.

## 3. Physical surface response

Assign Physical Materials to landscape layers and meshes in Unreal Project Settings / Physics:

| Physical Surface | Quiet Atlas meaning | Movement multiplier | Stride multiplier | Footprint |
|---|---|---:|---:|---|
| Surface Type 1 | Deep mud | 0.60 | 0.72 | Strong, deep, long fade |
| Surface Type 2 | Wet soil | 0.79 | 0.87 | Clear, medium-long fade |
| Surface Type 3 | Dry soil | 0.96 | 0.97 | Faint, short fade |
| Surface Type 4 | Sand | 0.89 | 0.91 | Medium, moderate fade |
| Surface Type 5 | Loose gravel | 0.94 | 0.96 | Very faint, short fade |
| Default | Rock, wood, concrete or unclassified hard surface | 1.00 | 1.00 | No visible print by default |

These values are initial tuning values, not final balance. The component interpolates movement, stride and footing values instead of snapping instantly between materials. The character applies this response to walk/sprint/crouch speed, acceleration, braking, ground friction and yaw-turn rate, so soft ground changes the overall movement response rather than only reducing top speed.

## 4. Footprint material contract

Assign a Deferred Decal Material to `FootprintDecalMaterial` on the character's Footstep Surface component. It should support these scalar parameters:

- `FootprintOpacity`
- `ImprintDepth`
- `FootSide` (0 = left, 1 = right)
- `Wetness`

The master material should blend a boot-sole mask into the underlying surface without creating a flat opaque stamp. Mud prints should have a darker/wetter center, a soft displaced rim and slight irregularity. Dry-soil prints should be low-contrast and fade quickly.

A cap limits active decals to 500 by default. Mud impressions remain visible for about seven minutes before fading; wet soil remains visible for several minutes; dry soil and gravel are intentionally faint and short-lived. These are level-runtime decals and are not yet serialized across a save/load or world restart.


The component also broadcasts OnFootstepContact with the foot side, Physical Surface type, impact point, impact normal, approximate impact intensity and current mud wetness. Blueprint can use this event for surface-specific footstep audio and small dust/mud effects. No sound or particle asset is assigned yet.

## 5. Mud accumulation on clothing

The component increases normalized `MudAmount` on muddy or wet-soil foot contacts. It creates dynamic material instances only for skeletal-mesh slots whose names contain `pant`, `trouser`, `boot` or `footwear`.

Trousers and boot master materials should expose:

- `MudAmount` (scalar, 0..1)
- `MudTint` (vector)
- `MudRoughnessBoost` (scalar)
- `MudWetness` (scalar, 0..1; dries over time while deposited dirt remains)

Use a vertically weighted mask so dirt gathers around boot seams, lower trouser legs, hems and folds. The material should reveal layered splashes and smears as the value rises; do not uniformly recolor the whole character. Accumulation currently persists for the active character instance; water-based cleaning and save-game persistence are later tasks.

## 6. Animation Blueprint integration

The native AnimInstance now exposes:

- `WindStrength` and `WindDirectionLocal`
- `GaitStrideMultiplier`
- `FootingStability`
- `MudAccumulation` and `MudWetness`
- `GaitPlayRateMultiplier` and `SurfaceMovementMultiplier`
- the existing movement, stamina, aim and hand-condition values

Add the native `Quiet Atlas Footstep` AnimNotify to locomotion clips and select Left or Right in its details. It calls `RegisterFootstep` on the character's Footstep Surface component. Use stride multiplier for Stride Warping or BlendSpace rate/stride correction, and use footing stability for subtle balance and foot-placement changes. Foot IK should trace and plant the foot during stance; it must not slide with the capsule.

The Blender character rig receives a three-bone ponytail secondary chain: `hair_01`, `hair_02`, `hair_03`. In the AnimGraph, apply a Spring Controller or AnimDynamics chain to those bones. Feed it local wind direction, strength and gust strength, and use damping/inertia so the ponytail lags behind a gust and settles naturally. `UQuietAtlasWindSubsystem` now generates a continuously varying ambient breeze and irregular Perlin-noise gusts. `SetWind` supplies a smoothed manual weather override; `ClearWindOverride` returns control to ambient wind. The AnimInstance smooths local-space wind values. This provides the wind signal, but visible ponytail motion still requires a Spring Controller or AnimDynamics node in an Animation Blueprint.

## 7. Important realism constraints

- Footstep notifies must be synchronized to actual foot contact, not arbitrary loop fractions.
- Mud affects stride length, acceleration, balance and foot lift gradually. Avoid making the character appear to walk in slow motion on every wet surface.
- A planted foot must stay planted during stance; use foot locking/IK to prevent sliding.
- Wind should be smoothed and gusts should have attack/release curves. Avoid rapid random bone rotation.
- Mud should accumulate locally on lower garments and footwear, not tint the face, hair or coat indiscriminately.
- Different ground types need different sole masks, opacity, depth and fade durations.
- Footprints are currently runtime decals, not saved world-state records.

## 8. Verification boundary

The source has not yet been compiled by Unreal Header Tool or exercised in Editor. The Blender workflow must verify that the three ponytail bones and their vertex weights are present in the exported FBX. Final movement and visual quality cannot be confirmed until a real Animation Blueprint, material instances, Physical Materials and test terrain are configured in Unreal 5.9.
