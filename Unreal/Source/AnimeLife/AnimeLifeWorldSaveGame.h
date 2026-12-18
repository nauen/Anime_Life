#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "AnimeLifeWorldSaveGame.generated.h"

UCLASS()
class ANIMELIFE_API UAnimeLifeWorldSaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(SaveGame)
    int32 SchemaVersion = 1;

    UPROPERTY(SaveGame)
    int32 DayNumber = 1;

    UPROPERTY(SaveGame)
    float TimeOfDay = 8.f;
};
