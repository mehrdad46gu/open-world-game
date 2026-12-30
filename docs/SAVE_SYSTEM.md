# Local Save System
## The Quiet Atlas — Runtime Implementation

**Status:** Source implementation committed; Unreal 5.9 compile and runtime verification pending.

## Controls

- F5 saves the current player state to the local slot QuietAtlas_Main.
- F9 loads that slot when a valid save exists.

## Stored data

Version 1 stores:
- Player world location.
- Player actor rotation.
- Player controller rotation (camera/view direction).
- The versioned Character Condition snapshot for left and right hands.
- UTC save timestamp.

## Safety and consistency

- The component rejects missing owners, absent condition data, unsupported save versions, and non-finite transform values.
- Character-condition data is restored through UCharacterConditionComponent's validated import API.
- An object currently held through the Physics Handle is dropped before saving or after loading.
- Player movement velocity is stopped after the saved position is restored.
- Slot name and user index are configurable on the component; the initial project uses one local single-player slot.

## Deliberate scope limits

This first save version does not serialize world actors, doors, wildlife, inventory, quest state, or the state of a held object. Those systems need stable identifiers and explicit save records before they can be safely persisted. The save schema is versioned so later versions can add those records through migrations.

## Verification

The source implementation and input bindings are committed. Unreal Header Tool, C++ compilation, actual disk write/read, and Editor runtime behavior remain unverified until the project is opened in Unreal Engine 5.9.
