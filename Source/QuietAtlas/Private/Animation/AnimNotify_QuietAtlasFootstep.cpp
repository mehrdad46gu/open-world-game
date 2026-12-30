#include "Animation/AnimNotify_QuietAtlasFootstep.h"

#include "Components/SkeletalMeshComponent.h"
#include "Environment/FootstepSurfaceComponent.h"
#include "GameFramework/Actor.h"

void UAnimNotify_QuietAtlasFootstep::Notify(
    USkeletalMeshComponent* MeshComp,
    UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    Super::Notify(MeshComp, Animation, EventReference);

    if (!IsValid(MeshComp))
    {
        return;
    }

    AActor* Owner = MeshComp->GetOwner();
    if (!IsValid(Owner))
    {
        return;
    }

    if (UFootstepSurfaceComponent* SurfaceResponse =
        Owner->FindComponentByClass<UFootstepSurfaceComponent>())
    {
        SurfaceResponse->RegisterFootstep(Foot);
    }
}
