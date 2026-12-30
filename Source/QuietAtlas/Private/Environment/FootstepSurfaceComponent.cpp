#include "Environment/FootstepSurfaceComponent.h"

#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Player/QuietAtlasCharacter.h"

UFootstepSurfaceComponent::UFootstepSurfaceComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UFootstepSurfaceComponent::BeginPlay()
{
    Super::BeginPlay();
    CacheMudMaterialInstances();
}

void UFootstepSurfaceComponent::TickComponent(
    const float DeltaTime,
    const ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (DeltaTime <= 0.0f)
    {
        return;
    }

    AQuietAtlasCharacter* Character = Cast<AQuietAtlasCharacter>(GetOwner());
    if (!IsValid(Character))
    {
        return;
    }

    if (!bTriedCachingMudMaterials)
    {
        CacheMudMaterialInstances();
    }

    CurrentMovementSpeedMultiplier = FMath::FInterpTo(
        CurrentMovementSpeedMultiplier, TargetMovementSpeedMultiplier, DeltaTime, SurfaceResponseInterpSpeed);
    CurrentStrideLengthMultiplier = FMath::FInterpTo(
        CurrentStrideLengthMultiplier, TargetStrideLengthMultiplier, DeltaTime, SurfaceResponseInterpSpeed);
    CurrentFootingStability = FMath::FInterpTo(
        CurrentFootingStability, TargetFootingStability, DeltaTime, SurfaceResponseInterpSpeed);

    const float PreviousWetness = MudWetness;
    MudWetness = FMath::Max(0.0f, MudWetness - DeltaTime * MudWetnessDryingPerSecond);
    if (!FMath::IsNearlyEqual(PreviousWetness, MudWetness, 0.0005f))
    {
        ApplyMudToMaterials();
    }

    Character->SetSurfaceMovementMultiplier(CurrentMovementSpeedMultiplier, CurrentFootingStability);
}

UFootstepSurfaceComponent::FSurfaceResponse UFootstepSurfaceComponent::ResolveSurface(
    const EPhysicalSurface SurfaceType) const
{
    FSurfaceResponse Response;

    // SurfaceType1 = deep mud, SurfaceType2 = wet soil, SurfaceType3 = dry soil,
    // SurfaceType4 = sand, SurfaceType5 = loose gravel.
    switch (SurfaceType)
    {
    case SurfaceType1:
        Response.MovementMultiplier = 0.60f;
        Response.StrideMultiplier = 0.72f;
        Response.FootingStability = 0.58f;
        Response.FootprintOpacity = 0.98f;
        Response.ImprintDepth = 0.95f;
        Response.FadeDelay = 210.0f;
        Response.FadeDuration = 210.0f;
        Response.MudPerStep = MudPerStepOnMud;
        Response.MudWetnessImpact = 1.0f;
        Response.bSpawnFootprint = true;
        break;

    case SurfaceType2:
        Response.MovementMultiplier = 0.79f;
        Response.StrideMultiplier = 0.87f;
        Response.FootingStability = 0.73f;
        Response.FootprintOpacity = 0.72f;
        Response.ImprintDepth = 0.58f;
        Response.FadeDelay = 100.0f;
        Response.FadeDuration = 150.0f;
        Response.MudPerStep = MudPerStepOnWetSoil;
        Response.MudWetnessImpact = 0.68f;
        Response.bSpawnFootprint = true;
        break;

    case SurfaceType3:
        Response.MovementMultiplier = 0.96f;
        Response.StrideMultiplier = 0.97f;
        Response.FootingStability = 0.94f;
        Response.FootprintOpacity = 0.22f;
        Response.ImprintDepth = 0.16f;
        Response.FadeDelay = 12.0f;
        Response.FadeDuration = 26.0f;
        Response.bSpawnFootprint = true;
        break;

    case SurfaceType4:
        Response.MovementMultiplier = 0.89f;
        Response.StrideMultiplier = 0.91f;
        Response.FootingStability = 0.84f;
        Response.FootprintOpacity = 0.48f;
        Response.ImprintDepth = 0.42f;
        Response.FadeDelay = 35.0f;
        Response.FadeDuration = 55.0f;
        Response.bSpawnFootprint = true;
        break;

    case SurfaceType5:
        Response.MovementMultiplier = 0.94f;
        Response.StrideMultiplier = 0.96f;
        Response.FootingStability = 0.89f;
        Response.FootprintOpacity = 0.12f;
        Response.ImprintDepth = 0.08f;
        Response.FadeDelay = 8.0f;
        Response.FadeDuration = 18.0f;
        Response.bSpawnFootprint = true;
        break;

    default:
        break;
    }

    return Response;
}

bool UFootstepSurfaceComponent::TraceFootContact(
    const EQuietAtlasFoot Foot,
    FHitResult& OutHit) const
{
    const AQuietAtlasCharacter* Character = Cast<AQuietAtlasCharacter>(GetOwner());
    UWorld* World = GetWorld();

    if (!IsValid(Character) || World == nullptr)
    {
        return false;
    }

    FVector FootLocation = Character->GetActorLocation();
    const USkeletalMeshComponent* Mesh = Character->GetMesh();
    const FName SocketName = Foot == EQuietAtlasFoot::Left
        ? FName(TEXT("foot_l"))
        : FName(TEXT("foot_r"));

    if (IsValid(Mesh) && Mesh->DoesSocketExist(SocketName))
    {
        FootLocation = Mesh->GetSocketLocation(SocketName);
    }
    else
    {
        const float Side = Foot == EQuietAtlasFoot::Left ? -1.0f : 1.0f;
        FootLocation += Character->GetActorRightVector() * (Side * 12.0f);
        if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
        {
            FootLocation.Z -= Capsule->GetScaledCapsuleHalfHeight();
        }
    }

    const FVector TraceStart = FootLocation + FVector(0.0f, 0.0f, 28.0f);
    const FVector TraceEnd = FootLocation - FVector(0.0f, 0.0f, 88.0f);

    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(QuietAtlasFootstep), false, Character);
    QueryParams.bReturnPhysicalMaterial = true;

    return World->LineTraceSingleByChannel(
        OutHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
}

void UFootstepSurfaceComponent::RegisterFootstep(const EQuietAtlasFoot Foot)
{
    FHitResult Hit;
    if (!TraceFootContact(Foot, Hit) || !Hit.bBlockingHit)
    {
        return;
    }

    EPhysicalSurface SurfaceType = SurfaceType_Default;
    if (const UPhysicalMaterial* PhysicalMaterial = Hit.PhysMaterial.Get())
    {
        SurfaceType = PhysicalMaterial->SurfaceType;
    }

    const FSurfaceResponse Response = ResolveSurface(SurfaceType);
    TargetMovementSpeedMultiplier = Response.MovementMultiplier;
    TargetStrideLengthMultiplier = Response.StrideMultiplier;
    TargetFootingStability = Response.FootingStability;

    const float PreviousMud = MudAccumulation;
    MudAccumulation = FMath::Clamp(MudAccumulation + Response.MudPerStep, 0.0f, 1.0f);
    MudWetness = FMath::Max(MudWetness, Response.MudWetnessImpact);

    if (!FMath::IsNearlyEqual(PreviousMud, MudAccumulation))
    {
        ApplyMudToMaterials();
    }
    else if (Response.MudWetnessImpact > 0.0f)
    {
        ApplyMudToMaterials();
    }

    const AQuietAtlasCharacter* Character = Cast<AQuietAtlasCharacter>(GetOwner());
    const float HorizontalSpeed = IsValid(Character) ? Character->GetVelocity().Size2D() : 0.0f;
    const float ImpactIntensity = FMath::GetMappedRangeValueClamped(
        FVector2D(0.0f, 640.0f),
        FVector2D(0.22f, 1.0f),
        HorizontalSpeed);

    OnFootstepContact.Broadcast(
        Foot,
        TEnumAsByte<EPhysicalSurface>(SurfaceType),
        Hit.ImpactPoint,
        Hit.ImpactNormal,
        ImpactIntensity,
        MudWetness);

    if (Response.bSpawnFootprint && Response.FootprintOpacity > 0.01f)
    {
        SpawnFootprint(Foot, Hit, Response);
    }
}

void UFootstepSurfaceComponent::SpawnFootprint(
    const EQuietAtlasFoot Foot,
    const FHitResult& Hit,
    const FSurfaceResponse& Response)
{
    UWorld* World = GetWorld();
    if (World == nullptr || !IsValid(FootprintDecalMaterial) || MaxPersistentFootprints <= 0)
    {
        return;
    }

    while (ActiveFootprints.Num() >= MaxPersistentFootprints)
    {
        if (UDecalComponent* Oldest = ActiveFootprints[0].Get())
        {
            Oldest->DestroyComponent();
        }
        ActiveFootprints.RemoveAt(0);
    }

    const AActor* Character = GetOwner();
    FVector Forward = IsValid(Character) ? Character->GetActorForwardVector() : FVector::ForwardVector;
    Forward = FVector::VectorPlaneProject(Forward, Hit.ImpactNormal).GetSafeNormal();
    if (Forward.IsNearlyZero())
    {
        Forward = FVector::ForwardVector;
    }

    // Deferred decals project along local +X. Point that axis into the
    // surface, while keeping local +Z aligned with the character's heading.
    const FVector ProjectionDirection = -Hit.ImpactNormal.GetSafeNormal();
    const FQuat GroundAlignment = FRotationMatrix::MakeFromXZ(
        ProjectionDirection,
        Forward).ToQuat();
    const FQuat RandomTwist(
        ProjectionDirection,
        FMath::DegreesToRadians(FMath::FRandRange(-5.0f, 5.0f)));
    const FRotator DecalRotation = (RandomTwist * GroundAlignment).Rotator();
    const FVector DecalLocation = Hit.ImpactPoint + Hit.ImpactNormal * 1.4f;

    UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(
        World,
        FootprintDecalMaterial,
        FVector(30.0f, 16.0f, 26.0f),
        DecalLocation,
        DecalRotation,
        0.0f);

    if (!IsValid(Decal))
    {
        return;
    }

    Decal->SetFadeOut(Response.FadeDelay, Response.FadeDuration, true);

    if (UMaterialInstanceDynamic* DynamicMaterial = Decal->CreateDynamicMaterialInstance())
    {
        DynamicMaterial->SetScalarParameterValue(TEXT("FootprintOpacity"), Response.FootprintOpacity);
        DynamicMaterial->SetScalarParameterValue(TEXT("ImprintDepth"), Response.ImprintDepth);
        DynamicMaterial->SetScalarParameterValue(
            TEXT("FootSide"), Foot == EQuietAtlasFoot::Left ? 0.0f : 1.0f);
        DynamicMaterial->SetScalarParameterValue(
            TEXT("Wetness"), Response.MudWetnessImpact);
    }

    ActiveFootprints.Add(Decal);
}

void UFootstepSurfaceComponent::CacheMudMaterialInstances()
{
    const AQuietAtlasCharacter* Character = Cast<AQuietAtlasCharacter>(GetOwner());
    USkeletalMeshComponent* Mesh = IsValid(Character) ? Character->GetMesh() : nullptr;

    if (!IsValid(Mesh) || Mesh->GetNumMaterials() <= 0)
    {
        return;
    }

    bTriedCachingMudMaterials = true;
    const TArray<FName> SlotNames = Mesh->GetMaterialSlotNames();
    int32 MatchedSlotCount = 0;

    for (int32 MaterialIndex = 0;
         MaterialIndex < Mesh->GetNumMaterials() && MaterialIndex < SlotNames.Num();
         ++MaterialIndex)
    {
        FString SlotName = SlotNames[MaterialIndex].ToString();
        SlotName.ToLowerInline();

        const bool bMudAffectedSlot = MudAffectedSlotTokens.ContainsByPredicate(
            [&SlotName](const FName Token)
            {
                return !Token.IsNone() && SlotName.Contains(Token.ToString().ToLower());
            });

        if (!bMudAffectedSlot)
        {
            continue;
        }

        if (UMaterialInstanceDynamic* DynamicMaterial =
            Mesh->CreateAndSetMaterialInstanceDynamic(MaterialIndex))
        {
            MudDynamicMaterials.Add(DynamicMaterial);
            ++MatchedSlotCount;
        }
    }

    if (MatchedSlotCount == 0)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("QuietAtlas: no mud-responsive material slots found. Name trouser/boot slots with 'pant', 'trouser', 'boot', or 'footwear'."));
    }

    ApplyMudToMaterials();
}

void UFootstepSurfaceComponent::ApplyMudToMaterials()
{
    static const FLinearColor MudTint(0.105f, 0.071f, 0.038f, 1.0f);

    for (UMaterialInstanceDynamic* Material : MudDynamicMaterials)
    {
        if (!IsValid(Material))
        {
            continue;
        }

        Material->SetScalarParameterValue(TEXT("MudAmount"), MudAccumulation);
        Material->SetScalarParameterValue(TEXT("MudRoughnessBoost"), 0.45f * MudAccumulation);
        Material->SetScalarParameterValue(TEXT("MudWetness"), MudWetness);
        Material->SetVectorParameterValue(TEXT("MudTint"), MudTint);
    }
}
