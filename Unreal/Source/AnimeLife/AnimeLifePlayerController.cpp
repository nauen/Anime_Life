#include "AnimeLifePlayerController.h"
#include "AnimeLifeGameMode.h"
#include "Engine/World.h"

void AAnimeLifePlayerController::PawnLeavingGame()
{
    // APlayerController may destroy its pawn before GameMode::Logout runs.
    if (HasAuthority() && GetWorld())
        if (AAnimeLifeGameMode* Mode = GetWorld()->GetAuthGameMode<AAnimeLifeGameMode>())
            Mode->SavePlayer(this);
    Super::PawnLeavingGame();
}
