#include "Core/QuietAtlasGameMode.h"
#include "Player/QuietAtlasCharacter.h"
#include "GameFramework/PlayerController.h"
#include "UI/QuietAtlasHUD.h"

AQuietAtlasGameMode::AQuietAtlasGameMode()
{
    DefaultPawnClass = AQuietAtlasCharacter::StaticClass();
    PlayerControllerClass = APlayerController::StaticClass();
    HUDClass = AQuietAtlasHUD::StaticClass();
}
