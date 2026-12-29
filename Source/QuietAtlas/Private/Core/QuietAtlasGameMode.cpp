#include "Core/QuietAtlasGameMode.h"

#include "Player/QuietAtlasCharacter.h"
#include "GameFramework/PlayerController.h"

AQuietAtlasGameMode::AQuietAtlasGameMode()
{
    DefaultPawnClass = AQuietAtlasCharacter::StaticClass();
    PlayerControllerClass = APlayerController::StaticClass();
}
