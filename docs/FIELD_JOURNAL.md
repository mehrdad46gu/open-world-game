# دفترچهٔ میدانی — Field Journal

**Status:** Source implementation committed; Unreal 5.9 compile and runtime verification pending.

## Gameplay behavior

Some objects are discoveries rather than ordinary pickups. A player aims at a discovery and presses E. The discovery actor adds a journal entry to the player's UFieldJournalComponent.

Each entry has a stable DiscoveryId, title, readable description, and UTC discovery timestamp. Repeatedly examining the same discovery does not create duplicate entries. The HUD displays the number of field notes and the title of the latest discovery.

## Save/load

The field journal exports schema version 1. UQuietAtlasSaveGame stores the journal snapshot alongside player transform and Character Condition data. F5 saves the journal; F9 restores it.

World actor states are not yet saved. A discovery actor remains in the map, but the journal will not add its stable ID twice after loading a save that already contains it.

## First discovery

The prototype map generator places an old river marker on the riverbank beside the bridge. Examining it records a short description about an earlier river crossing and the settlement's history. This is the first small piece of the exploration loop, not the complete narrative.

## Automated coverage

QuietAtlas.Journal.CoreBehavior covers initial state, discovery registration, duplicate rejection, invalid entries, export/import, stable IDs, and unsupported schema rejection. The test is authored but has not yet been run in Unreal Editor.
