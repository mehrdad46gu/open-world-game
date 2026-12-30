#include "Interaction/QuietAtlasInteractableActor.h"
#include "Character/CharacterConditionComponent.h"
#include "Components/StaticMeshComponent.h"

AQuietAtlasInteractableActor::AQuietAtlasInteractableActor()
{
    PrimaryActorTick.bCanEverTick = false;
    InteractionMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InteractionMesh"));
    SetRootComponent(InteractionMesh);
    InteractionMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    InteractionMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
    InteractionMesh->SetGenerateOverlapEvents(false);
    InteractionName = NSLOCTEXT("QuietAtlas", "DefaultInteractionName", "Interact");
}

bool AQuietAtlasInteractableActor::CanBeInteractedWith(
    const UCharacterConditionComponent* ConditionComponent) const
{
    return bInteractionEnabled
        && IsValid(ConditionComponent)
        && ConditionComponent->CanPerformAction(RequiredAction);
}

void AQuietAtlasInteractableActor::Interact(AActor* InteractingActor)
{
    if (!IsValid(InteractingActor))
    {
        return;
    }

    const UCharacterConditionComponent* ConditionComponent =
        InteractingActor->FindComponentByClass<UCharacterConditionComponent>();

    if (CanBeInteractedWith(ConditionComponent))
    {
        OnInteracted(InteractingActor);
    }
}

bool AQuietAtlasInteractableActor::CanBePhysicallyHeld() const
{
    return bInteractionEnabled
        && bCanBePhysicallyHeld
        && IsValid(InteractionMesh)
        && InteractionMesh->IsSimulatingPhysics();
}

void AQuietAtlasInteractableActor::OnInteracted_Implementation(AActor* InteractingActor)
{
    // Intentionally empty: Blueprint children or native subclasses provide the response.
}
