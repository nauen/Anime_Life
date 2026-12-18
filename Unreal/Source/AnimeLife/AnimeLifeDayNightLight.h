#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AnimeLifeDayNightLight.generated.h"

class UDirectionalLightComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;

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

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UDirectionalLightComponent> NightFill;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USkyAtmosphereComponent> Atmosphere;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USkyLightComponent> AmbientSky;
};
