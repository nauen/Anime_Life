#include "AnimeLifeDayNightLight.h"
#include "AnimeLifeWorldState.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

AAnimeLifeDayNightLight::AAnimeLifeDayNightLight()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    SetReplicateMovement(false);
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Sunlight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sunlight"));
    Sunlight->SetupAttachment(RootComponent);
    Sunlight->SetMobility(EComponentMobility::Movable);
    Sunlight->Intensity = 8.f;
    Sunlight->SetCastShadows(true);
}

void AAnimeLifeDayNightLight::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const AAnimeLifeWorldState* State = GetWorld() ? GetWorld()->GetGameState<AAnimeLifeWorldState>() : nullptr;
    if (!State) return;

    const float Hour = FMath::Fmod(State->TimeOfDay + 24.f, 24.f);
    // Noon = overhead; midnight = below the horizon.
    const float SunElevation = 90.f - FMath::Abs(Hour - 12.f) * 15.f;
    SetActorRotation(FRotator(-SunElevation, -35.f, 0.f));

    const float Daylight = FMath::Clamp((SunElevation + 6.f) / 18.f, 0.f, 1.f);
    Sunlight->SetIntensity(FMath::Lerp(0.01f, 8.f, Daylight));
    Sunlight->SetLightColor(FLinearColor::LerpUsingHSV(
        FLinearColor(1.f, 0.44f, 0.28f),
        FLinearColor(1.f, 0.96f, 0.88f),
        FMath::Clamp(Daylight * 1.8f, 0.f, 1.f)));
}
