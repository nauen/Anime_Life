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
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void InitGameState() override;
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;

    // Called before the player controller destroys its departing pawn.
    void SavePlayer(AController* Controller);

private:
    void SaveOnlinePlayers();
    void BuildIsland();
    void LoadWorld();
    void SaveWorld();
    FString GetWorldSlot() const;
    bool bWorldSaveReady = false;
    TSet<FString> ReadOnlySlots;
    void LoadPlayer(APlayerController* Controller);
    FString GetProfileSlot(AController* Controller) const;
    FTimerHandle AutosaveTimer;

    void SpawnBlock(const FVector& Position, const FVector& Scale, const FLinearColor& Tint);
};
