#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerInteractionComponent.generated.h"

class AQuietAtlasInteractableActor;
class UCharacterConditionComponent;
class UPhysicsHandleComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FQuietAtlasInteractionFocusChanged,
    AQuietAtlasInteractableActor*, FocusedActor,
    FText, InteractionName);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FQuietAtlasHeldObjectChanged,
    AQuietAtlasInteractableActor*, HeldActor,
    bool, bIsHeld);

/** Camera-based interaction and Physics Handle pickup/drop component. */
UCLASS(ClassGroup = (Player), meta = (BlueprintSpawnableComponent))
class QUIETATLAS_API UPlayerInteractionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPlayerInteractionComponent();

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void TryInteract();

    UFUNCTION(BlueprintCallable, Category = "Interaction|Physics")
    void DropHeldObject();

    UFUNCTION(BlueprintPure, Category = "Interaction")
    AQuietAtlasInteractableActor* GetFocusedInteractable() const;

    UFUNCTION(BlueprintPure, Category = "Interaction|Physics")
    AQuietAtlasInteractableActor* GetHeldInteractable() const;

    UFUNCTION(BlueprintPure, Category = "Interaction")
    FText GetInteractionPrompt() const;

    UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
    FQuietAtlasInteractionFocusChanged OnInteractionFocusChanged;

    UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
    FQuietAtlasHeldObjectChanged OnHeldObjectChanged;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void TickComponent(
        float DeltaTime,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "50.0", ClampMax = "1000.0"))
    float TraceDistance = 350.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "0.0", ClampMax = "40.0"))
    float TraceRadius = 8.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction|Physics", meta = (ClampMin = "80.0", ClampMax = "350.0"))
    float HoldDistance = 175.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction")
    TEnumAsByte<ECollisionChannel> InteractionChannel = ECC_Visibility;

private:
    UPROPERTY(Transient)
    TObjectPtr<UCharacterConditionComponent> ConditionComponent;

    UPROPERTY(Transient)
    TObjectPtr<UPhysicsHandleComponent> PhysicsHandle;

    TWeakObjectPtr<AQuietAtlasInteractableActor> FocusedInteractable;
    TWeakObjectPtr<AQuietAtlasInteractableActor> HeldInteractable;
    FVector FocusImpactPoint = FVector::ZeroVector;

    void UpdateFocus();
    void UpdateHeldObject();
    void SetFocusedInteractable(AQuietAtlasInteractableActor* NewInteractable);
};
