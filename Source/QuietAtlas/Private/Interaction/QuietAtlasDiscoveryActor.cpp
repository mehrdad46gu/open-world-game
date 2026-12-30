#include "Interaction/QuietAtlasDiscoveryActor.h"
#include "Journal/FieldJournalComponent.h"

AQuietAtlasDiscoveryActor::AQuietAtlasDiscoveryActor()
{
    InteractionName = NSLOCTEXT("QuietAtlas", "DiscoveryInteractionPrompt", "Examine");
    DiscoveryTitle = NSLOCTEXT("QuietAtlas", "DefaultDiscoveryTitle", "A trace from the past");
    DiscoveryDescription = NSLOCTEXT(
        "QuietAtlas",
        "DefaultDiscoveryDescription",
        "The object carries a small detail worth recording.");
}

void AQuietAtlasDiscoveryActor::OnInteracted_Implementation(AActor* InteractingActor)
{
    if (!IsValid(InteractingActor) || DiscoveryId.IsNone())
    {
        return;
    }

    UFieldJournalComponent* Journal =
        InteractingActor->FindComponentByClass<UFieldJournalComponent>();

    if (IsValid(Journal))
    {
        Journal->AddDiscovery(DiscoveryId, DiscoveryTitle, DiscoveryDescription);
    }
}
