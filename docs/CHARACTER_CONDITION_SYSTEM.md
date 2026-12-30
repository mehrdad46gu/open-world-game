# Character Condition System
## The Quiet Atlas — Technical Design Specification

**Status:** C++ implementation added; awaiting Unreal Engine 5.9 compilation and runtime verification  
**Target engine:** Unreal Engine 5.9  
**Primary language:** C++  
**Scope:** Local, single-player gameplay

---

## 1. Purpose

The Character Condition System represents the functional condition of individual character body parts and exposes that condition to movement, interaction, animation, UI, and saving systems.

The system must support independent left/right limb state. A change affecting one hand must not silently alter the other hand. The first playable implementation is intentionally narrow: left hand and right hand, with a structure that can later support additional body regions without redesigning the whole system.

All presentation must remain non-graphic. The game communicates condition through animation, posture, interaction availability, subtle audio/visual feedback, and concise UI text. It does not require wounds, blood, or detailed injury imagery.

## 2. Design principles

1. **Separation of concerns:** condition data is not owned by animation, UI, or interaction code.
2. **Independent state:** each body region has its own data record.
3. **Explicit effects:** gameplay systems query condition capabilities; they do not inspect arbitrary UI text or animation assets.
4. **Data-driven tuning:** thresholds and effect strengths should be configurable rather than scattered as constants.
5. **Deterministic saving:** the system stores stable identifiers and values, not transient pointers.
6. **Graceful fallback:** missing animation or UI assets must not break core gameplay.
7. **Testability:** state transitions and capability calculations should be testable without loading a full level.

## 3. Initial scope

### Included in the first implementation

- Left hand and right hand tracked independently.
- A normalized functional value for each hand.
- A small set of named condition levels.
- Capability queries for actions that require one or both hands.
- Events when a hand's condition level changes.
- Save/load support through a versioned save-data structure.
- Non-graphic UI and animation feedback hooks.

### Explicitly excluded from the first implementation

- Medical simulation.
- Detailed anatomy or wound simulation.
- Complex treatment or crafting systems.
- Multiplayer replication.
- Full-body physiological simulation.
- Permanent character death or irreversible progression rules.

These exclusions prevent the first version from becoming larger than the vertical slice requires.

## 4. Runtime architecture

The system should be implemented as a dedicated Actor Component attached to the player character:

- **Class:** `UCharacterConditionComponent`
- **Suggested module path:** `Source/QuietAtlas/Public/Character/CharacterConditionComponent.h`
- **Implementation path:** `Source/QuietAtlas/Private/Character/CharacterConditionComponent.cpp`

The component is the single runtime authority for condition values. Other systems communicate with it through public functions and delegates.

### Ownership

- The player character owns the component.
- The interaction system asks whether a required capability is available.
- The animation layer reads a compact condition snapshot or responds to change events.
- The UI displays a presentation derived from public condition data.
- The save system serializes the component's stable data representation.

No other system should directly modify the component's internal records.

## 5. Data model

### Body region identifier

The initial enum should contain:

- `EBodyRegion::LeftHand`
- `EBodyRegion::RightHand`

The enum should use an explicit underlying byte type where appropriate. New regions may be added later, but saved data must not rely on enum ordinal values as permanent identifiers.

### Condition level

Use a small, readable enum:

- `EConditionLevel::Normal`
- `EConditionLevel::Limited`
- `EConditionLevel::Unavailable`

These levels describe gameplay function, not a medical diagnosis.

### Per-region record

Each record should contain:

- Stable region identifier.
- Functional value in the inclusive range 0.0–1.0.
- Derived condition level.
- Optional short reason identifier for UI/logging.
- A data version when needed for migration.

The normalized functional value is the source of truth. The named level is derived from configured thresholds. Do not store two independently editable values that can disagree.

### Initial threshold policy

Use configurable thresholds with safe defaults:

- Normal: functional value at or above 0.70.
- Limited: value above 0.00 and below 0.70.
- Unavailable: value equal to 0.00.

Thresholds must be validated so that values remain ordered and within the normalized range.

## 6. Public API contract

The component should expose a small API. Exact signatures may be adjusted to Unreal conventions during implementation, but the responsibilities must remain stable.

- `GetFunctionalValue(Region)`: returns the normalized value.
- `GetConditionLevel(Region)`: returns the derived level.
- `CanUseHand(Region)`: returns whether the hand can perform a basic hand-dependent action.
- `CanPerformAction(Requirement)`: evaluates a declared capability requirement.
- `SetFunctionalValue(Region, NewValue, Reason)`: the controlled mutation entry point.
- `GetConditionSnapshot()`: returns a read-only snapshot suitable for UI/animation.
- `ExportSaveData()` and `ImportSaveData(Data)`: convert to/from versioned save data.

All inputs must be validated. Values outside the normalized range must be clamped or rejected consistently, with the chosen policy documented and tested. Unknown region identifiers must fail safely.

## 7. Capability requirements

Avoid hard-coding condition checks in individual interaction actors. Define action requirements centrally.

Initial examples:

| Capability | Requirement |
|---|---|
| Basic one-hand interaction | At least one usable hand |
| Two-hand interaction | Both hands usable |
| Left-hand-specific action | Left hand usable |
| Right-hand-specific action | Right hand usable |

An interaction definition should declare its requirement. The interaction system asks the component to evaluate it.

The first implementation does not need a complex rule language. A small enum or compact requirement struct is sufficient.

## 8. Events and update flow

When a functional value changes:

1. Validate the region and incoming value.
2. Read the previous value and derived level.
3. Store the new normalized value.
4. Derive the new level.
5. If the value or level changed, broadcast a change event.
6. Consumers update their own presentation or cached capability state.

The component must not directly play sounds, change widgets, or select animation montages. Those are responsibilities of presentation systems.

Repeatedly setting the same value must not produce unnecessary change events.

## 9. Animation integration

Animation integration should be optional and data-driven.

The animation layer may use:

- A compact left-hand functional value.
- A compact right-hand functional value.
- The corresponding condition levels.
- Optional booleans for broad animation decisions.

Examples of permitted non-graphic presentation:

- A hand is held closer to the body.
- An interaction animation uses a simpler motion.
- A two-hand action is unavailable while a one-hand alternative remains available.
- Character posture communicates temporary limitation.

The condition component must not depend on a specific skeleton, animation blueprint, montage, or asset name.

## 10. Interaction integration

The interaction system owns action execution. The condition component only answers capability questions.

Expected flow:

1. The player targets an interactable.
2. The interactable declares its hand requirement.
3. The interaction system asks the condition component to evaluate that requirement.
4. If allowed, the normal interaction proceeds.
5. If unavailable, the interaction system presents a clear, non-graphic explanation.

Do not duplicate condition thresholds inside interactable actors.

## 11. UI integration

The UI should communicate functional consequences, not medical detail.

Requirements:

- Show left and right hand independently.
- Use text and simple icons that remain understandable without color.
- Do not rely on red/green alone.
- Avoid alarming or graphic imagery.
- Display only useful information; do not expose raw internal identifiers.
- Update from component events rather than polling every frame.

The UI is a view of the system, not its authority.

## 12. Save/load contract

Save data must be independent of UObject pointers and transient runtime state.

Recommended structure:

- Save schema version.
- Stable region identifier for each record.
- Normalized functional value.
- Optional reason identifier if required by gameplay.
- No direct references to animation, widget, or actor instances.

On load:

1. Validate the schema version.
2. Map stable identifiers to supported regions.
3. Clamp or reject invalid values according to the documented validation policy.
4. Apply values through the component's controlled import path.
5. Recompute derived condition levels.
6. Broadcast one consolidated state-restored event after import.

Unknown future region identifiers should be ignored safely. Unsupported older save versions should use explicit migration functions or fail with a clear error; they must not silently corrupt state.

## 13. Debugging and observability

Development builds should provide a compact debug view or log output containing:

- Region identifier.
- Functional value.
- Derived level.
- Capability result for a requested action.
- Reason identifier for the latest change, when present.

Debug information must not become a required dependency of shipping gameplay.

## 14. Testing strategy

### Unit-level tests

- Default state initializes both hands independently.
- Updating the left hand does not change the right hand.
- Updating the right hand does not change the left hand.
- Values are constrained to the normalized range.
- Threshold boundaries produce the expected condition levels.
- Reapplying an unchanged value does not broadcast a redundant event.
- Unknown region identifiers fail safely.
- Capability checks return the expected result for one-hand and two-hand requirements.

### Save/load tests

- Export then import preserves both hand values.
- Invalid values are handled according to policy.
- Unknown saved identifiers do not crash loading.
- Older supported schema versions migrate correctly.
- Import emits a consolidated restore event rather than a sequence of misleading intermediate events.

### Integration tests

- An action requiring the left hand responds only to left-hand state.
- An action requiring the right hand responds only to right-hand state.
- A two-hand action requires both hands.
- UI and animation consumers update after a state change.
- Missing optional presentation assets do not prevent gameplay capability checks.

## 15. Acceptance criteria

The first implementation is not complete until all of the following are true:

- The component compiles in the project's target Unreal Engine version.
- The player character owns exactly one condition component.
- Left and right hand state can be changed independently.
- Capability checks work without UI or animation assets.
- Interactable actions can declare a hand requirement.
- Condition changes notify consumers without per-frame polling.
- Save/load round-trip tests pass.
- Invalid input and unknown identifiers fail safely.
- No graphic injury representation is required.
- The system has been tested in an actual Unreal Editor session.

## 16. Implementation sequence

1. Add enums and plain data structures.
2. Implement the component and validation rules.
3. Add automated tests for state and capability logic.
4. Attach the component to the player character.
5. Add interaction requirement evaluation.
6. Add optional animation and UI hooks.
7. Add versioned save-data conversion.
8. Compile and run the acceptance tests in Unreal Engine 5.9.

Do not implement all presentation features before the core state and capability tests pass.

## 17. Current verification status

This document is a design specification only. It does not mean the system has been implemented, compiled, or tested. Those statuses must be updated only after the corresponding work is actually completed and verified.


---

## 18. Implemented source layout

The first runtime implementation is now present in the repository:

- Header: \`Source/QuietAtlas/Public/Character/CharacterConditionComponent.h\`
- Implementation: \`Source/QuietAtlas/Private/Character/CharacterConditionComponent.cpp\`
- Automation tests: \`Source/QuietAtlas/Private/Tests/CharacterConditionComponentTests.cpp\`
- Player ownership: \`AQuietAtlasCharacter\` creates exactly one \`UCharacterConditionComponent\` default subobject.

### Implemented behavior

- Left and right hands initialize independently at 1.0.
- Input values must be finite; finite values are clamped to [0.0, 1.0].
- The default Normal threshold is 0.70. Zero is Unavailable; positive values below the threshold are Limited.
- A positive value means the hand remains usable for capability checks. A Limited hand can still perform basic actions; action requirements do not silently equate Limited with Unavailable.
- Basic one-hand actions accept either usable hand. Two-hand actions require both hands. Left/right-specific requirements check only the named hand.
- Repeating the same value and reason is a no-op. A changed value or reason broadcasts \`OnConditionChanged\`.
- Import is atomic from consumers' perspective and broadcasts one \`OnConditionStateRestored\` event after applying the restored snapshot.
- Save schema version 1 uses stable \`left_hand\` and \`right_hand\` identifiers rather than enum ordinals. Unknown IDs and non-finite entries are ignored; unsupported schema versions are rejected.

## 19. Automated tests added

The automation test \`QuietAtlas.CharacterCondition.CoreBehavior\` covers default state, independence, level boundaries, capability requirements, clamping, NaN and unknown-enum rejection, redundant updates, save/load round-trip, unsupported schema versions, and forward-compatible unknown IDs.

Run it in Unreal Editor from **Tools → Test Automation** by searching for \`QuietAtlas.CharacterCondition.CoreBehavior\`, or through the Unreal automation command-line interface after the project has compiled.

## 20. Verification state

The source files and test definition have been committed to GitHub. They have been reviewed statically for consistency, but no Unreal Header Tool run, C++ compile, Editor launch, or automation test execution has occurred in this environment. Therefore the implementation is **written, not yet compile-verified**. The first Windows/Unreal session must compile the project and run the named automation test before this system can be marked verified.
