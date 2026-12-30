#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerSaveComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FQuietAtlasSaveOperationCompleted,
    bool, bSucceeded,
    FText, Message);

class UCharacterConditionComponent;
class UFieldJournalComponent;
class UPlayerInteractionComponent;

/** Local single-player save/load for position, view direction, body condition, and field discoveries. */
UCLASS(ClassGroup = (Player), meta = (BlueprintSpawnableComponent))
class QUIETATLAS_API UPlayerSaveComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPlayerSaveComponent();

    UFUNCTION(BlueprintCallable, Category = "Save")
    bool SaveToSlot();

    UFUNCTION(BlueprintCallable, Category = "Save")
    bool LoadFromSlot();

    UFUNCTION(BlueprintPure, Category = "Save")
    bool HasSaveData() const;

    void SaveFromInput();
    void LoadFromInput();

    UPROPERTY(BlueprintAssignable, Category = "Save|Events")
    FQuietAtlasSaveOperationCompleted OnSaveOperationCompleted;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Save")
    FName SlotName = FName(TEXT("QuietAtlas_Main"));

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Save", meta = (ClampMin = "0", ClampMax = "0"))
    int32 UserIndex = 0;

private:
    UPROPERTY(Transient)
    TObjectPtr<UCharacterConditionComponent> ConditionComponent;

    UPROPERTY(Transient)
    TObjectPtr<UFieldJournalComponent> JournalComponent;

    UPROPERTY(Transient)
    TObjectPtr<UPlayerInteractionComponent> InteractionComponent;

    void CompleteOperation(bool bSucceeded, const FText& Message);
};
