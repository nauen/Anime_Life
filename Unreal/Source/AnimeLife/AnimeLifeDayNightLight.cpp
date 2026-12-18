#include "AnimeLifeDayNightLight.h"
#include "AnimeLifeWorldState.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/World.h"

AAnimeLifeDayNightLight::AAnimeLifeDayNightLight()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    bAlwaysRelevant = true;
    SetReplicateMovement(false);
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Sunlight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sunlight"));
    Sunlight->SetupAttachment(RootComponent);
    Sunlight->SetMobility(EComponentMobility::Movable);
    Sunlight->Intensity = 8.f;
    Sunlight->SetCastShadows(true);
    Sunlight->SetAtmosphereSunLight(true);
    Sunlight->SetAtmosphereSunLightIndex(0);

    Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
    Atmosphere->SetupAttachment(RootComponent);

    AmbientSky = CreateDefaultSubobject<USkyLightComponent>(TEXT("AmbientSky"));
    AmbientSky->SetupAttachment(RootComponent);
    AmbientSky->SetMobility(EComponentMobility::Movable);
    AmbientSky->SetIntensity(1.f);
    AmbientSky->SetRealTimeCapture(true);

    NightFill = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("NightFill"));
    NightFill->SetupAttachment(RootComponent);
    NightFill->SetMobility(EComponentMobility::Movable);
    NightFill->SetRelativeRotation(FRotator(-45.f, 145.f, 0.f));
    NightFill->SetLightColor(FLinearColor(0.35f, 0.5f, 1.f));
    NightFill->SetIntensity(0.03f);
    NightFill->SetCastShadows(false);
}

void AAnimeLifeDayNightLight::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (GetNetMode() == NM_DedicatedServer) return;
    const AAnimeLifeWorldState* State = GetWorld() ? GetWorld()->GetGameState<AAnimeLifeWorldState>() : nullptr;
    if (!State) return;

    const float Hour = FMath::Fmod(State->TimeOfDay + 24.f, 24.f);
    // Noon = overhead; midnight = below the horizon.
    const float SunElevation = 90.f - FMath::Abs(Hour - 12.f) * 15.f;
    // Rotate continuously from east to west. Do not rotate the atmosphere or
    // skylight with the directional light.
    Sunlight->SetWorldRotation(FRotator(-(Hour - 6.f) * 15.f, -35.f, 0.f));

    const float Daylight = FMath::Clamp((SunElevation + 6.f) / 18.f, 0.f, 1.f);
    Sunlight->SetIntensity(FMath::Lerp(0.f, 8.f, Daylight));
    NightFill->SetIntensity(FMath::Lerp(0.35f, 0.03f, Daylight));
    Sunlight->SetLightColor(FLinearColor::LerpUsingHSV(
        FLinearColor(1.f, 0.44f, 0.28f),
        FLinearColor(1.f, 0.96f, 0.88f),
        FMath::Clamp(Daylight * 1.8f, 0.f, 1.f)));
}
