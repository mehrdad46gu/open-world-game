#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Environment/FootstepSurfaceComponent.h"
#include "QuietAtlasFootstepAnimNotify.generated.h"

UCLASS(meta = (DisplayName = "Quiet Atlas Footstep"))
class QUIETATLAS_API UQuietAtlasFootstepAnimNotify final : public UAnimNotify
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Footstep")
    EQuietAtlasFoot Foot = EQuietAtlasFoot::Left;

    virtual void Notify(
        USkeletalMeshComponent* MeshComp,
        UAnimSequenceBase* Animation,
        const FAnimNotifyEventReference& EventReference) override;

    virtual FString GetNotifyName_Implementation() const override;
};
