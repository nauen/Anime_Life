#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "AnimeLifeWorldState.generated.h"

UCLASS()
class ANIMELIFE_API AAnimeLifeWorldState : public AGameStateBase
{
    GENERATED_BODY()
public:
    AAnimeLifeWorldState();
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="World")
    float TimeOfDay = 8.f;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="World")
    int32 DayNumber = 1;

    UPROPERTY(EditAnywhere, Category="World")
    float RealSecondsPerGameDay = 1200.f;
};
