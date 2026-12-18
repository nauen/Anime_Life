#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "AnimeLifeSaveGame.generated.h"

UCLASS()
class ANIMELIFE_API UAnimeLifeSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame)
    int32 SchemaVersion = 2;

    UPROPERTY(SaveGame)
    int32 Energy = 100;

    UPROPERTY(SaveGame)
    int32 Coins = 120;

    UPROPERTY(SaveGame)
    bool bOwnsHome = false;

    UPROPERTY(SaveGame)
    bool bOwnsCafe = false;
};
