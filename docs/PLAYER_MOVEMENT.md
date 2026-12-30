# Player Movement — Walk, Sprint, Crouch and Camera

**Status:** Source implementation committed; Unreal 5.9 compile and runtime verification pending.

## Controls

- WASD: move relative to the camera.
- Mouse: look around.
- Space: jump.
- Left Shift: sprint while moving on the ground.
- Left Ctrl: toggle crouch.
- E: interact, pick up, or release.
- F5 / F9: save / load.

## Movement feel

The character uses tuned acceleration, ground friction, braking, rotation speed and air control. The spring arm uses collision testing plus camera position/rotation lag. Field of view blends smoothly between the normal and sprint values.

## Stamina

Sprint drains a finite stamina pool. Recovery starts after a short delay once sprinting stops. When the pool is exhausted, sprint remains locked until the player releases and presses Shift again; this prevents automatic sprint pulsing while the key is held.

The stamina pool is a gameplay resource and is currently session-only. It is not yet stored by SaveGame.

## Crouching

Crouch uses Unreal Character Movement's capsule-height and movement-mode support. The current configuration reduces movement speed and collision half-height. The movement component prevents standing up if an overhead collision blocks the full capsule.

## Verification

Movement tuning and input bindings are present in C++/Config. The code has not yet been compiled or played in Unreal Engine 5.9. Sprint drain, crouch clearance, camera lag, and controller feel require Play-in-Editor testing.
