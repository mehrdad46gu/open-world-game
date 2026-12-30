#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Animation/AnimNotifyQueue.h"
#include "Environment/FootstepSurfaceComponent.h"
#include "AnimNotify_QuietAtlasFootstep.generated.h"

/**
 * Animation-timed ground contact. Add one notify at each planted-foot frame
 * and select Left or Right; gameplay then samples the surface under that foot.
 */
UCLASS(meta = (DisplayName = "Quiet Atlas Footstep"))
class QUIETATLAS_API UAnimNotify_QuietAtlasFootstep final : public UAnimNotify
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Footstep")
    EQuietAtlasFoot Foot = EQuietAtlasFoot::Left;

    virtual void Notify(
        USkeletalMeshComponent* MeshComp,
        UAnimSequenceBase* Animation,
        const FAnimNotifyEventReference& EventReference) override;
};
