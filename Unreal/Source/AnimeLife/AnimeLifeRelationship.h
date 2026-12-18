#pragma once

#include "CoreMinimal.h"
#include "AnimeLifeRelationship.generated.h"

// Resident identity must not change when a display name is localized or edited.
USTRUCT(BlueprintType)
struct ANIMELIFE_API FAnimeLifeRelationship
{
    GENERATED_BODY()

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Life")
    FName ResidentId = NAME_None;

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Life")
    int32 Affinity = 0;
};
