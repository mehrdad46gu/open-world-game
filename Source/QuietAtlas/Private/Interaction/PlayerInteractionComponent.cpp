#include "Interaction/PlayerInteractionComponent.h"
#include "Character/CharacterConditionComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Interaction/QuietAtlasInteractableActor.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"

UPlayerInteractionComponent::UPlayerInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 0.02f;
}

void UPlayerInteractionComponent::BeginPlay()
{
    Super::BeginPlay();

    if (AActor* Owner = GetOwner())
    {
        ConditionComponent = Owner->FindComponentByClass<UCharacterConditionComponent>();
        PhysicsHandle = Owner->FindComponentByClass<UPhysicsHandleComponent>();
    }
}

void UPlayerInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    DropHeldObject();
    SetFocusedInteractable(nullptr);
    Super::EndPlay(EndPlayReason);
}

void UPlayerInteractionComponent::TickComponent(
    const float DeltaTime,
    const ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (HeldInteractable.IsValid())
    {
        UpdateHeldObject();
    }
    else
    {
        UpdateFocus();
    }
}

void UPlayerInteractionComponent::UpdateFocus()
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    AController* Controller = OwnerPawn != nullptr ? OwnerPawn->GetController() : nullptr;

    if (!IsValid(Controller) || !GetWorld() || !IsValid(ConditionComponent))
    {
        SetFocusedInteractable(nullptr);
        return;
    }

    FVector ViewLocation;
    FRotator ViewRotation;
    Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
    const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * FMath::Max(0.0f, TraceDistance);

    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(QuietAtlasInteraction), false);
    QueryParams.AddIgnoredActor(GetOwner());

    FHitResult Hit;
    const FCollisionShape TraceShape = FCollisionShape::MakeSphere(FMath::Max(0.0f, TraceRadius));
    const bool bHit = GetWorld()->SweepSingleByChannel(
        Hit,
        ViewLocation,
        TraceEnd,
        FQuat::Identity,
        InteractionChannel,
        TraceShape,
        QueryParams);

    AQuietAtlasInteractableActor* Candidate =
        bHit ? Cast<AQuietAtlasInteractableActor>(Hit.GetActor()) : nullptr;

    if (Candidate == nullptr || !Candidate->CanBeInteractedWith(ConditionComponent))
    {
        FocusImpactPoint = FVector::ZeroVector;
        SetFocusedInteractable(nullptr);
        return;
    }

    FocusImpactPoint = Hit.ImpactPoint;
    SetFocusedInteractable(Candidate);
}

void UPlayerInteractionComponent::UpdateHeldObject()
{
    AQuietAtlasInteractableActor* HeldActor = HeldInteractable.Get();
    if (!IsValid(HeldActor) || !IsValid(PhysicsHandle) || !IsValid(ConditionComponent))
    {
        DropHeldObject();
        return;
    }

    if (!HeldActor->CanBeInteractedWith(ConditionComponent)
        || !HeldActor->CanBePhysicallyHeld())
    {
        DropHeldObject();
        return;
    }

    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    AController* Controller = OwnerPawn != nullptr ? OwnerPawn->GetController() : nullptr;
    if (!IsValid(Controller))
    {
        DropHeldObject();
        return;
    }

    FVector ViewLocation;
    FRotator ViewRotation;
    Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
    const FVector TargetLocation = ViewLocation + ViewRotation.Vector() * FMath::Max(80.0f, HoldDistance);

    PhysicsHandle->SetTargetLocationAndRotation(TargetLocation, HeldActor->GetActorRotation());
}

void UPlayerInteractionComponent::SetFocusedInteractable(AQuietAtlasInteractableActor* NewInteractable)
{
    AQuietAtlasInteractableActor* Previous = FocusedInteractable.Get();
    if (Previous == NewInteractable)
    {
        return;
    }

    FocusedInteractable = NewInteractable;
    const FText NewName = IsValid(NewInteractable)
        ? NewInteractable->GetInteractionName()
        : FText::GetEmpty();

    OnInteractionFocusChanged.Broadcast(NewInteractable, NewName);
}

void UPlayerInteractionComponent::TryInteract()
{
    if (HeldInteractable.IsValid())
    {
        DropHeldObject();
        return;
    }

    UpdateFocus();
    AQuietAtlasInteractableActor* Target = FocusedInteractable.Get();

    if (!IsValid(Target) || !Target->CanBeInteractedWith(ConditionComponent))
    {
        return;
    }

    if (Target->CanBePhysicallyHeld() && IsValid(PhysicsHandle))
    {
        UPrimitiveComponent* TargetMesh = Target->GetInteractionMesh();
        if (IsValid(TargetMesh))
        {
            PhysicsHandle->GrabComponentAtLocationWithRotation(
                TargetMesh,
                NAME_None,
                FocusImpactPoint,
                Target->GetActorRotation());

            HeldInteractable = Target;
            SetFocusedInteractable(nullptr);
            OnHeldObjectChanged.Broadcast(Target, true);
            return;
        }
    }

    Target->Interact(GetOwner());
}

void UPlayerInteractionComponent::DropHeldObject()
{
    AQuietAtlasInteractableActor* PreviousHeldActor = HeldInteractable.Get();

    if (IsValid(PhysicsHandle))
    {
        PhysicsHandle->ReleaseComponent();
    }

    HeldInteractable.Reset();

    if (IsValid(PreviousHeldActor))
    {
        OnHeldObjectChanged.Broadcast(PreviousHeldActor, false);
    }
}

AQuietAtlasInteractableActor* UPlayerInteractionComponent::GetFocusedInteractable() const
{
    return FocusedInteractable.Get();
}

AQuietAtlasInteractableActor* UPlayerInteractionComponent::GetHeldInteractable() const
{
    return HeldInteractable.Get();
}

FText UPlayerInteractionComponent::GetInteractionPrompt() const
{
    const AQuietAtlasInteractableActor* Target = FocusedInteractable.Get();
    return IsValid(Target) ? Target->GetInteractionName() : FText::GetEmpty();
}
