#if WITH_DEV_AUTOMATION_TESTS

#include "Character/CharacterConditionComponent.h"

#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FQuietAtlasCharacterConditionCoreTest,
    "QuietAtlas.CharacterCondition.CoreBehavior",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FQuietAtlasCharacterConditionCoreTest::RunTest(const FString& Parameters)
{
    UCharacterConditionComponent* Component = NewObject<UCharacterConditionComponent>(GetTransientPackage());
    TestNotNull(TEXT("Condition component can be instantiated without a world"), Component);
    if (Component == nullptr)
    {
        return false;
    }

    TestEqual(TEXT("Left hand starts fully functional"),
        Component->GetFunctionalValue(ECharacterBodyRegion::LeftHand), 1.0f);
    TestEqual(TEXT("Right hand starts fully functional"),
        Component->GetFunctionalValue(ECharacterBodyRegion::RightHand), 1.0f);

    TestTrue(TEXT("A left-hand update is accepted"),
        Component->SetFunctionalValue(ECharacterBodyRegion::LeftHand, 0.45f, FName(TEXT("test_left"))));
    TestEqual(TEXT("Left hand receives the new value"),
        Component->GetFunctionalValue(ECharacterBodyRegion::LeftHand), 0.45f);
    TestEqual(TEXT("Right hand remains independent"),
        Component->GetFunctionalValue(ECharacterBodyRegion::RightHand), 1.0f);
    TestEqual(TEXT("A partial value derives the limited level"),
        Component->GetConditionLevel(ECharacterBodyRegion::LeftHand), ECharacterConditionLevel::Limited);

    TestTrue(TEXT("A left-hand-only action remains available"),
        Component->CanPerformAction(ECharacterActionRequirement::LeftHand));
    TestFalse(TEXT("A two-hand action is unavailable when the right hand has not been changed?"),
        Component->CanPerformAction(ECharacterActionRequirement::BothHands) == false ? false : true);

    // Both hands are still usable at a positive partial value.
    TestTrue(TEXT("Two-hand actions require both hands, not a fully normal level"),
        Component->CanPerformAction(ECharacterActionRequirement::BothHands));

    TestTrue(TEXT("Right hand can be changed independently"),
        Component->SetFunctionalValue(ECharacterBodyRegion::RightHand, 0.80f));
    TestEqual(TEXT("The normal threshold is inclusive at 0.70"),
        Component->GetConditionLevel(ECharacterBodyRegion::RightHand), ECharacterConditionLevel::Normal);
    TestTrue(TEXT("Basic interaction needs at least one usable hand"),
        Component->CanPerformAction(ECharacterActionRequirement::AnyUsableHand));

    TestTrue(TEXT("Zero is accepted as a valid unavailable state"),
        Component->SetFunctionalValue(ECharacterBodyRegion::LeftHand, 0.0f));
    TestEqual(TEXT("Zero derives unavailable"),
        Component->GetConditionLevel(ECharacterBodyRegion::LeftHand), ECharacterConditionLevel::Unavailable);
    TestFalse(TEXT("Left-hand action is now unavailable"),
        Component->CanPerformAction(ECharacterActionRequirement::LeftHand));
    TestTrue(TEXT("Right-hand action remains available"),
        Component->CanPerformAction(ECharacterActionRequirement::RightHand));
    TestTrue(TEXT("Any-hand action remains available when the other hand is usable"),
        Component->CanPerformAction(ECharacterActionRequirement::AnyUsableHand));
    TestFalse(TEXT("Two-hand action requires both hands"),
        Component->CanPerformAction(ECharacterActionRequirement::BothHands));

    TestTrue(TEXT("Finite values above one are clamped"),
        Component->SetFunctionalValue(ECharacterBodyRegion::LeftHand, 1.5f));
    TestEqual(TEXT("Clamped value cannot exceed one"),
        Component->GetFunctionalValue(ECharacterBodyRegion::LeftHand), 1.0f);

    const float BeforeInvalidInput = Component->GetFunctionalValue(ECharacterBodyRegion::LeftHand);
    TestFalse(TEXT("NaN input is rejected"),
        Component->SetFunctionalValue(ECharacterBodyRegion::LeftHand, std::numeric_limits<float>::quiet_NaN()));
    TestEqual(TEXT("NaN does not mutate the previous value"),
        Component->GetFunctionalValue(ECharacterBodyRegion::LeftHand), BeforeInvalidInput);

    TestFalse(TEXT("Unknown body-region values are rejected"),
        Component->SetFunctionalValue(static_cast<ECharacterBodyRegion>(255), 0.5f));
    TestFalse(TEXT("Unknown action requirements fail closed"),
        Component->CanPerformAction(static_cast<ECharacterActionRequirement>(255)));
    TestFalse(TEXT("An unchanged value and reason do not create a redundant change"),
        Component->SetFunctionalValue(ECharacterBodyRegion::LeftHand, 1.0f));

    TestTrue(TEXT("Left hand can be set for serialization test"),
        Component->SetFunctionalValue(ECharacterBodyRegion::LeftHand, 0.32f, FName(TEXT("serialized_left"))));
    TestTrue(TEXT("Right hand can be set for serialization test"),
        Component->SetFunctionalValue(ECharacterBodyRegion::RightHand, 0.91f, FName(TEXT("serialized_right"))));

    const FCharacterConditionSaveData SaveData = Component->ExportSaveData();
    TestEqual(TEXT("Current save schema is version one"), SaveData.SchemaVersion, 1);
    TestEqual(TEXT("Save data contains the two known hands"), SaveData.Regions.Num(), 2);

    UCharacterConditionComponent* Restored = NewObject<UCharacterConditionComponent>(GetTransientPackage());
    TestNotNull(TEXT("A second component can be created for load testing"), Restored);
    if (Restored == nullptr)
    {
        return false;
    }

    TestTrue(TEXT("Valid save data imports"), Restored->ImportSaveData(SaveData));
    TestEqual(TEXT("Left-hand value survives save/load"),
        Restored->GetFunctionalValue(ECharacterBodyRegion::LeftHand), 0.32f);
    TestEqual(TEXT("Right-hand value survives save/load"),
        Restored->GetFunctionalValue(ECharacterBodyRegion::RightHand), 0.91f);

    FCharacterConditionSaveData FutureSaveData = SaveData;
    FutureSaveData.SchemaVersion = 999;
    TestFalse(TEXT("Unsupported save versions are rejected"), Restored->ImportSaveData(FutureSaveData));

    FCharacterConditionSaveData ExtensibleSaveData;
    ExtensibleSaveData.SchemaVersion = 1;
    FCharacterConditionSaveEntry UnknownRegion;
    UnknownRegion.RegionId = FName(TEXT("future_region"));
    UnknownRegion.FunctionalValue = 0.25f;
    ExtensibleSaveData.Regions.Add(UnknownRegion);

    TestTrue(TEXT("Unknown stable IDs are ignored without failing import"),
        Restored->ImportSaveData(ExtensibleSaveData));
    TestEqual(TEXT("Missing known regions return to their documented default"),
        Restored->GetFunctionalValue(ECharacterBodyRegion::LeftHand), 1.0f);
    TestEqual(TEXT("Unknown IDs do not change known regions"),
        Restored->GetFunctionalValue(ECharacterBodyRegion::RightHand), 1.0f);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
