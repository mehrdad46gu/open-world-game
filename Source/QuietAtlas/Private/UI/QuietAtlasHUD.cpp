#include "UI/QuietAtlasHUD.h"
#include "Character/CharacterConditionComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Interaction/PlayerInteractionComponent.h"
#include "Interaction/QuietAtlasInteractableActor.h"
#include "GameFramework/Pawn.h"
#include "Journal/FieldJournalComponent.h"

namespace
{
    const TCHAR* ToConditionLabel(const ECharacterConditionLevel Level)
    {
        switch (Level)
        {
        case ECharacterConditionLevel::Normal:
            return TEXT("NORMAL");
        case ECharacterConditionLevel::Limited:
            return TEXT("LIMITED");
        case ECharacterConditionLevel::Unavailable:
            return TEXT("UNAVAILABLE");
        default:
            return TEXT("UNKNOWN");
        }
    }
}

void AQuietAtlasHUD::DrawHUD()
{
    Super::DrawHUD();

    if (Canvas == nullptr || PlayerOwner == nullptr || GEngine == nullptr)
    {
        return;
    }

    APawn* PlayerPawn = PlayerOwner->GetPawn();
    if (!IsValid(PlayerPawn))
    {
        return;
    }

    UFont* Font = GEngine->GetMediumFont();
    if (Font == nullptr)
    {
        return;
    }

    const UCharacterConditionComponent* Condition =
        PlayerPawn->FindComponentByClass<UCharacterConditionComponent>();

    if (IsValid(Condition))
    {
        const FString LeftText = FString::Printf(
            TEXT("LEFT HAND  %s"),
            ToConditionLabel(Condition->GetConditionLevel(ECharacterBodyRegion::LeftHand)));
        const FString RightText = FString::Printf(
            TEXT("RIGHT HAND  %s"),
            ToConditionLabel(Condition->GetConditionLevel(ECharacterBodyRegion::RightHand)));

        DrawText(LeftText, FLinearColor::White, 32.0f, 30.0f, Font, 1.0f, false);
        DrawText(RightText, FLinearColor::White, 32.0f, 58.0f, Font, 1.0f, false);
    }

    const UPlayerInteractionComponent* Interaction =
        PlayerPawn->FindComponentByClass<UPlayerInteractionComponent>();
    const AQuietAtlasInteractableActor* Focused =
        IsValid(Interaction) ? Interaction->GetFocusedInteractable() : nullptr;

    if (IsValid(Focused))
    {
        const FString Prompt = FString::Printf(TEXT("[E]  %s"),
            *Focused->GetInteractionName().ToString());
        float TextWidth = 0.0f;
        float TextHeight = 0.0f;
        Canvas->StrLen(Font, Prompt, TextWidth, TextHeight, false);
        DrawText(Prompt, FLinearColor::White,
            (Canvas->ClipX - TextWidth) * 0.5f,
            Canvas->ClipY - TextHeight - 72.0f,
            Font, 1.0f, false);
    }

    const UFieldJournalComponent* Journal =
        PlayerPawn->FindComponentByClass<UFieldJournalComponent>();
    if (IsValid(Journal))
    {
        const FString JournalCount = FString::Printf(
            TEXT("FIELD NOTES  %d"), Journal->GetEntryCount());
        DrawText(JournalCount, FLinearColor::White, 32.0f, 92.0f, Font, 0.85f, false);

        const FText LatestTitle = Journal->GetLatestEntryTitle();
        if (!LatestTitle.IsEmpty())
        {
            DrawText(FString::Printf(TEXT("LATEST: %s"), *LatestTitle.ToString()),
                FLinearColor::White, 32.0f, 120.0f, Font, 0.8f, false);
        }
    }

    DrawText(TEXT("F5  SAVE       F9  LOAD"), FLinearColor::White,
        Canvas->ClipX - 250.0f, Canvas->ClipY - 38.0f, Font, 0.75f, false);
}
