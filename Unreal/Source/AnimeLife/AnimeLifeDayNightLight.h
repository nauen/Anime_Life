#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AnimeLifeDayNightLight.generated.h"

class UDirectionalLightComponent;

UCLASS()
class ANIMELIFE_API AAnimeLifeDayNightLight : public AActor
{
    GENERATED_BODY()
public:
    AAnimeLifeDayNightLight();
    virtual void Tick(float DeltaSeconds) override;

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UDirectionalLightComponent> Sunlight;
};
