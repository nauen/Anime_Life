#include "AnimeLifeWorldState.h"
#include "AnimeLifeRules.h"
#include "Net/UnrealNetwork.h"

AAnimeLifeWorldState::AAnimeLifeWorldState()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
}

void AAnimeLifeWorldState::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority()) return;
    AnimeLifeRules::AdvanceClock(DayNumber, TimeOfDay, DeltaSeconds, RealSecondsPerGameDay);
}

void AAnimeLifeWorldState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AAnimeLifeWorldState, TimeOfDay);
    DOREPLIFETIME(AAnimeLifeWorldState, DayNumber);
}
