#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AnimeLifeGameMode.generated.h"

UCLASS()
class ANIMELIFE_API AAnimeLifeGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AAnimeLifeGameMode();
    virtual void BeginPlay() override;
private:
    void SpawnBlock(const FVector& Position, const FVector& Scale, FName Tag = NAME_None);
};
