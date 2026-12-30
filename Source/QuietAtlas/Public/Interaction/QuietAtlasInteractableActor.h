#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Character/CharacterConditionComponent.h"
#include "QuietAtlasInteractableActor.generated.h"

class UStaticMeshComponent;
class UCharacterConditionComponent;

/** Base world object that responds to player interaction. */
UCLASS(Blueprintable)
class QUIETATLAS_API AQuietAtlasInteractableActor : public AActor
{
    GENERATED_BODY()

public:
    AQuietAtlasInteractableActor();

    UFUNCTION(BlueprintPure, Category = "Interaction")
    bool CanBeInteractedWith(const UCharacterConditionComponent* ConditionComponent) const;

    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void Interact(AActor* InteractingActor);

    UFUNCTION(BlueprintPure, Category = "Interaction")
    bool CanBePhysicallyHeld() const;

    UFUNCTION(BlueprintPure, Category = "Interaction")
    FText GetInteractionName() const { return InteractionName; }

    UFUNCTION(BlueprintPure, Category = "Interaction")
    ECharacterActionRequirement GetRequiredAction() const { return RequiredAction; }

    UFUNCTION(BlueprintPure, Category = "Interaction")
    UStaticMeshComponent* GetInteractionMesh() const { return InteractionMesh; }

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
    TObjectPtr<UStaticMeshComponent> InteractionMesh;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction")
    FText InteractionName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction", meta = (MultiLine = "true"))
    FText InteractionDescription;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction")
    ECharacterActionRequirement RequiredAction = ECharacterActionRequirement::AnyUsableHand;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction")
    bool bInteractionEnabled = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction|Physics")
    bool bCanBePhysicallyHeld = false;

    UFUNCTION(BlueprintNativeEvent, Category = "Interaction")
    void OnInteracted(AActor* InteractingActor);
    virtual void OnInteracted_Implementation(AActor* InteractingActor);
};
