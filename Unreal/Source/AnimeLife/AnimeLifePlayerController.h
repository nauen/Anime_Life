#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AnimeLifePlayerController.generated.h"

UCLASS()
class ANIMELIFE_API AAnimeLifePlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    virtual void PawnLeavingGame() override;
};
