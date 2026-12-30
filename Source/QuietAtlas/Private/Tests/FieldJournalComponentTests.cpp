#if WITH_DEV_AUTOMATION_TESTS

#include "Journal/FieldJournalComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FQuietAtlasFieldJournalCoreTest,
    "QuietAtlas.Journal.CoreBehavior",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FQuietAtlasFieldJournalCoreTest::RunTest(const FString& Parameters)
{
    UFieldJournalComponent* Journal = NewObject<UFieldJournalComponent>(GetTransientPackage());
    TestNotNull(TEXT("Journal component can be instantiated without a world"), Journal);
    if (Journal == nullptr)
    {
        return false;
    }

    const FName DiscoveryId(TEXT("mehdasht_old_river_marker"));
    const FText Title = FText::FromString(TEXT("The old river crossing"));
    const FText Description = FText::FromString(TEXT("A marker beside the water."));

    TestEqual(TEXT("Journal starts empty"), Journal->GetEntryCount(), 0);
    TestFalse(TEXT("Unknown discovery is not present"), Journal->HasDiscovery(DiscoveryId));

    TestTrue(TEXT("A new discovery is accepted"),
        Journal->AddDiscovery(DiscoveryId, Title, Description));
    TestEqual(TEXT("One discovery creates one entry"), Journal->GetEntryCount(), 1);
    TestTrue(TEXT("Discovery is indexed by stable ID"), Journal->HasDiscovery(DiscoveryId));
    TestTrue(TEXT("Latest title is available"),
        Journal->GetLatestEntryTitle().EqualTo(Title));
    TestTrue(TEXT("Latest description is available"),
        Journal->GetLatestEntryDescription().EqualTo(Description));

    TestFalse(TEXT("Duplicate discovery IDs are rejected"),
        Journal->AddDiscovery(DiscoveryId, Title, Description));
    TestEqual(TEXT("Duplicate discovery does not grow the journal"), Journal->GetEntryCount(), 1);

    TestFalse(TEXT("Empty discovery IDs are rejected"),
        Journal->AddDiscovery(NAME_None, Title, Description));
    TestFalse(TEXT("Empty titles are rejected"),
        Journal->AddDiscovery(FName(TEXT("empty_title")), FText::GetEmpty(), Description));
    TestFalse(TEXT("Empty descriptions are rejected"),
        Journal->AddDiscovery(FName(TEXT("empty_description")), Title, FText::GetEmpty()));

    const FQuietAtlasJournalSaveData SaveData = Journal->ExportSaveData();
    TestEqual(TEXT("Journal schema is version one"), SaveData.SchemaVersion, 1);
    TestEqual(TEXT("Export contains one entry"), SaveData.Entries.Num(), 1);

    UFieldJournalComponent* Restored = NewObject<UFieldJournalComponent>(GetTransientPackage());
    TestNotNull(TEXT("A fresh journal can be created for import"), Restored);
    if (Restored == nullptr)
    {
        return false;
    }

    TestTrue(TEXT("Valid journal data imports"), Restored->ImportSaveData(SaveData));
    TestEqual(TEXT("Import restores entry count"), Restored->GetEntryCount(), 1);
    TestTrue(TEXT("Import restores stable discovery ID"), Restored->HasDiscovery(DiscoveryId));
    TestTrue(TEXT("Import restores title"), Restored->GetLatestEntryTitle().EqualTo(Title));

    FQuietAtlasJournalSaveData UnsupportedData = SaveData;
    UnsupportedData.SchemaVersion = 999;
    TestFalse(TEXT("Unsupported journal schema is rejected"),
        Restored->ImportSaveData(UnsupportedData));
    TestEqual(TEXT("Rejected import does not mutate prior entries"), Restored->GetEntryCount(), 1);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
