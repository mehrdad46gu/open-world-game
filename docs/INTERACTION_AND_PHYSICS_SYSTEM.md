# Interaction and Physics Pickup System
## The Quiet Atlas — Runtime Implementation

**Status:** Source implementation committed; Unreal 5.9 compile and runtime verification pending.

## Player controls

- **WASD:** move.
- **Mouse:** rotate the camera.
- **Space:** jump.
- **E:** interact with the focused object; when holding a physics object, E releases it.

The player interaction component traces from the active player viewpoint rather than the character's feet. A small sphere sweep makes targeting more forgiving than a single mathematical ray.

## World objects

Create a Blueprint child of AQuietAtlasInteractableActor, assign a Static Mesh, and configure:

- Interaction Name: the short label shown in the HUD.
- Required Action: AnyUsableHand, BothHands, LeftHand, or RightHand.
- Interaction Enabled: whether the player may use it.
- Can Be Physically Held: enable only for an object intended to be carried.

For a physical pickup, enable physics simulation on the Blueprint Static Mesh component and set Can Be Physically Held to true. The physics handle follows a point in front of the camera. Press E again to release the object.

For a non-physical interaction, implement the Blueprint event OnInteracted. This can trigger a door, inspectable object, lever, dialogue start, or another world action without changing the interaction component.

## Hand-condition rules

Every interaction asks UCharacterConditionComponent to evaluate the object's declared action requirement. The interaction layer does not duplicate hand thresholds.

- AnyUsableHand permits the action when either hand is usable.
- BothHands requires both hands.
- LeftHand and RightHand require the named hand.

If a held object's required capability becomes unavailable, the component releases it rather than keeping an invalid interaction active.

## Runtime presentation

AQuietAtlasHUD displays the current left/right functional state and the focused interaction label. It is intentionally a small native HUD so the first gameplay test does not depend on authored UMG assets. It can later be replaced with a designed UI while keeping the component events and interaction API.

## Current limitations

- The interaction component is single-player and local.
- Physics pickup uses the object's existing Static Mesh collision and physics settings.
- No inventory, item stacking, hand sockets, custom carry animations, or save persistence for held objects are included yet.
- Blueprint child assets and a real test map still need to be created in Unreal Editor.
- Source has been statically reviewed and read back from GitHub, but Unreal Header Tool, C++ compile, Editor play, and physics behavior have not been verified in this environment.
