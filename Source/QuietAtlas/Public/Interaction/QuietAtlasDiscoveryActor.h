#pragma once
#include "CoreMinimal.h"
#include "Interaction/QuietAtlasInteractableActor.h"
#include "QuietAtlasDiscoveryActor.generated.h"

/** A world clue that adds a stable, readable entry to the player's field journal. */
UCLASS(Blueprintable)
class QUIETATLAS_API AQuietAtlasDiscoveryActor : public AQuietAtlasInteractableActor
{
    GENERATED_BODY()

public:
    AQuietAtlasDiscoveryActor();

protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Discovery")
    FName DiscoveryId = NAME_None;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Discovery")
    FText DiscoveryTitle;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Discovery", meta = (MultiLine = "true"))
    FText DiscoveryDescription;

    virtual void OnInteracted_Implementation(AActor* InteractingActor) override;
};
