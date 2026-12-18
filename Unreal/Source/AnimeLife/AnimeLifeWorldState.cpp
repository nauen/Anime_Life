#include "AnimeLifeWorldState.h"
#include "Net/UnrealNetwork.h"

AAnimeLifeWorldState::AAnimeLifeWorldState()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
}

void AAnimeLifeWorldState::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority() || RealSecondsPerGameDay <= 0.f) return;
    TimeOfDay += DeltaSeconds * 24.f / RealSecondsPerGameDay;
    if (TimeOfDay >= 24.f)
    {
        const int32 DaysPassed = FMath::FloorToInt(TimeOfDay / 24.f);
        TimeOfDay = FMath::Fmod(TimeOfDay, 24.f);
        DayNumber += DaysPassed;
    }
}

void AAnimeLifeWorldState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AAnimeLifeWorldState, TimeOfDay);
    DOREPLIFETIME(AAnimeLifeWorldState, DayNumber);
}
