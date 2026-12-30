#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "FootstepSurfaceComponent.generated.h"

class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

UENUM(BlueprintType)
enum class EQuietAtlasFoot : uint8
{
    Left,
    Right
};

/**
 * Converts animation-timed foot contacts into surface response:
 * footprints, gradual mud accumulation, gait parameters and movement speed.
 */
UCLASS(ClassGroup = (QuietAtlas), meta = (BlueprintSpawnableComponent))
class QUIETATLAS_API UFootstepSurfaceComponent final : public UActorComponent
{
    GENERATED_BODY()

public:
    UFootstepSurfaceComponent();

    /** Call from a left/right foot AnimNotify at the actual ground-contact frame. */
    UFUNCTION(BlueprintCallable, Category = "Character|Ground Response")
    void RegisterFootstep(EQuietAtlasFoot Foot);

    UFUNCTION(BlueprintPure, Category = "Character|Ground Response")
    float GetMovementSpeedMultiplier() const { return CurrentMovementSpeedMultiplier; }

    UFUNCTION(BlueprintPure, Category = "Character|Ground Response")
    float GetStrideLengthMultiplier() const { return CurrentStrideLengthMultiplier; }

    UFUNCTION(BlueprintPure, Category = "Character|Ground Response")
    float GetFootingStability() const { return CurrentFootingStability; }

    UFUNCTION(BlueprintPure, Category = "Character|Ground Response")
    float GetMudAccumulation() const { return MudAccumulation; }

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(
        float DeltaTime,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

    /** Deferred Decal master material; required parameters are documented in the system guide. */
    UPROPERTY(EditDefaultsOnly, Category = "Ground Response|Footprints")
    TObjectPtr<UMaterialInterface> FootprintDecalMaterial;

    UPROPERTY(EditDefaultsOnly, Category = "Ground Response|Footprints", meta = (ClampMin = "32", ClampMax = "1200"))
    int32 MaxPersistentFootprints = 500;

    UPROPERTY(EditDefaultsOnly, Category = "Ground Response|Mud", meta = (ClampMin = "0.0", ClampMax = "0.2"))
    float MudPerStepOnMud = 0.042f;

    UPROPERTY(EditDefaultsOnly, Category = "Ground Response|Mud", meta = (ClampMin = "0.0", ClampMax = "0.1"))
    float MudPerStepOnWetSoil = 0.016f;

    UPROPERTY(EditDefaultsOnly, Category = "Ground Response|Movement", meta = (ClampMin = "1.0", ClampMax = "12.0"))
    float SurfaceResponseInterpSpeed = 4.5f;

    /** Material slot-name fragments limiting mud to trousers and footwear. */
    UPROPERTY(EditDefaultsOnly, Category = "Ground Response|Mud")
    TArray<FName> MudAffectedSlotTokens = {
        FName(TEXT("pant")),
        FName(TEXT("trouser")),
        FName(TEXT("boot")),
        FName(TEXT("footwear"))
    };

private:
    struct FSurfaceResponse
    {
        float MovementMultiplier = 1.0f;
        float StrideMultiplier = 1.0f;
        float FootingStability = 1.0f;
        float FootprintOpacity = 0.0f;
        float ImprintDepth = 0.0f;
        float FadeDelay = 0.0f;
        float FadeDuration = 0.0f;
        float MudPerStep = 0.0f;
        bool bSpawnFootprint = false;
    };

    FSurfaceResponse ResolveSurface(EPhysicalSurface SurfaceType) const;
    bool TraceFootContact(EQuietAtlasFoot Foot, FHitResult& OutHit) const;
    void SpawnFootprint(EQuietAtlasFoot Foot, const FHitResult& Hit, const FSurfaceResponse& Response);
    void CacheMudMaterialInstances();
    void ApplyMudToMaterials();

    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> MudDynamicMaterials;

    TArray<TWeakObjectPtr<UDecalComponent>> ActiveFootprints;

    float TargetMovementSpeedMultiplier = 1.0f;
    float CurrentMovementSpeedMultiplier = 1.0f;
    float TargetStrideLengthMultiplier = 1.0f;
    float CurrentStrideLengthMultiplier = 1.0f;
    float TargetFootingStability = 1.0f;
    float CurrentFootingStability = 1.0f;
    float MudAccumulation = 0.0f;
    bool bTriedCachingMudMaterials = false;
};
