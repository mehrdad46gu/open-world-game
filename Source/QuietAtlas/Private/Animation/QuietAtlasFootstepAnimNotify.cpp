#include "Animation/QuietAtlasFootstepAnimNotify.h"

#include "Components/SkeletalMeshComponent.h"
#include "Environment/FootstepSurfaceComponent.h"
#include "Player/QuietAtlasCharacter.h"

void UQuietAtlasFootstepAnimNotify::Notify(
    USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    Super::Notify(MeshComp, Animation, EventReference);

    if (!IsValid(MeshComp))
    {
        return;
    }

    AQuietAtlasCharacter* Character = Cast<AQuietAtlasCharacter>(MeshComp->GetOwner());
    if (!IsValid(Character))
    {
        return;
    }

    if (UFootstepSurfaceComponent* SurfaceResponse = Character->GetFootstepSurfaceComponent())
    {
        SurfaceResponse->RegisterFootstep(Foot);
    }
}

FString UQuietAtlasFootstepAnimNotify::GetNotifyName_Implementation() const
{
    return Foot == EQuietAtlasFoot::Left
        ? TEXT("Footstep - Left")
        : TEXT("Footstep - Right");
}
