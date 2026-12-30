# Local Save System
## The Quiet Atlas — Runtime Implementation

**Status:** Source implementation committed; Unreal 5.9 compile and runtime verification pending.

F5 stores the player world location, actor rotation, controller view rotation, body-condition snapshot, field-journal snapshot, save schema version, and UTC timestamp in the local QuietAtlas_Main slot.

F9 restores those values after validating the save version and transform numbers. Held physics objects are released before saving and after loading. Movement velocity is reset after position restore.

The field journal uses its own schema version so future discoveries can be migrated independently from player data.

Not yet stored: world actor states, doors, wildlife, inventory, quest state, or held objects. Those require stable IDs and explicit persistence rules.

No actual disk save/load, Unreal Header Tool, or C++ build has run in this environment. Runtime verification remains pending.
