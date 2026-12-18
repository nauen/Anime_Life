#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
#include "AnimeLifeGameMode.generated.h"

UCLASS()
class ANIMELIFE_API AAnimeLifeGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AAnimeLifeGameMode();
    virtual void BeginPlay() override;
    virtual void StartPlay() override;
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
private:
    void SaveOnlinePlayers();
    void SavePlayer(AController* Controller);
    void LoadPlayer(APlayerController* Controller);
    FString GetProfileSlot(AController* Controller) const;
    FTimerHandle AutosaveTimer;

    void SpawnBlock(const FVector& Position, const FVector& Scale, FName Tag = NAME_None);
};
