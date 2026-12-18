#include "AnimeLifeGameMode.h"
#include "AnimeLifeCharacter.h"
#include "AnimeLifePlayerController.h"
#include "AnimeLifeBlock.h"
#include "AnimeLifeNPC.h"
#include "AnimeLifeWorldState.h"
#include "AnimeLifeDayNightLight.h"
#include "AnimeLifeInteractionSpot.h"
#include "AnimeLifeSaveGame.h"
#include "AnimeLifeWorldSaveGame.h"
#include "AnimeLifeRules.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/SecureHash.h"
#include "TimerManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AAnimeLifeGameMode::AAnimeLifeGameMode()
{
    DefaultPawnClass = AAnimeLifeCharacter::StaticClass();
    PlayerControllerClass = AAnimeLifePlayerController::StaticClass();
    GameStateClass = AAnimeLifeWorldState::StaticClass();
}

void AAnimeLifeGameMode::SpawnBlock(const FVector& Position, const FVector& Scale, const FLinearColor& Tint)
{
    const FTransform Transform(FRotator::ZeroRotator, Position, Scale);
    AAnimeLifeBlock* Block = GetWorld()->SpawnActorDeferred<AAnimeLifeBlock>(
        AAnimeLifeBlock::StaticClass(), Transform, nullptr, nullptr,
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Block) return;
    Block->FinishSpawning(Transform);
    Block->SetLayoutScale(Scale);
    Block->SetLayoutTint(Tint);
}

void AAnimeLifeGameMode::InitGameState()
{
    Super::InitGameState();
    if (HasAuthority())
    {
        LoadWorld();
        BuildIsland();
    }
}

void AAnimeLifeGameMode::BeginPlay()
{
    Super::BeginPlay();
    if (!HasAuthority()) return;
    GetWorldTimerManager().SetTimer(AutosaveTimer, this, &AAnimeLifeGameMode::SaveOnlinePlayers, 60.f, true);
}

void AAnimeLifeGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (HasAuthority())
    {
        GetWorldTimerManager().ClearTimer(AutosaveTimer);
        SaveWorld();
    }
    Super::EndPlay(EndPlayReason);
}

FString AAnimeLifeGameMode::GetWorldSlot() const
{
    return GetNetMode() == NM_Standalone ? TEXT("AnimeLife_World_Local") : TEXT("AnimeLife_World_Server");
}

void AAnimeLifeGameMode::LoadWorld()
{
    AAnimeLifeWorldState* State = GetGameState<AAnimeLifeWorldState>();
    if (!State) return;
    const FString Slot = GetWorldSlot();
    if (UGameplayStatics::DoesSaveGameExist(Slot, 0))
    {
        const UAnimeLifeWorldSaveGame* Save = Cast<UAnimeLifeWorldSaveGame>(
            UGameplayStatics::LoadGameFromSlot(Slot, 0));
        if (!Save || Save->SchemaVersion != 1)
        {
            UE_LOG(LogTemp, Warning, TEXT("AnimeLife: invalid world save; writes disabled for %s"), *Slot);
            return;
        }
        State->DayNumber = FMath::Max(1, Save->DayNumber);
        State->TimeOfDay = FMath::IsFinite(Save->TimeOfDay) && Save->TimeOfDay >= 0.f && Save->TimeOfDay < 24.f
            ? Save->TimeOfDay : 8.f;
    }
    bWorldSaveReady = true;
}

void AAnimeLifeGameMode::SaveWorld()
{
    if (!bWorldSaveReady) return;
    const AAnimeLifeWorldState* State = GetGameState<AAnimeLifeWorldState>();
    if (!State) return;
    UAnimeLifeWorldSaveGame* Save = Cast<UAnimeLifeWorldSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UAnimeLifeWorldSaveGame::StaticClass()));
    if (!Save) return;
    Save->DayNumber = State->DayNumber;
    Save->TimeOfDay = State->TimeOfDay;
    if (!UGameplayStatics::SaveGameToSlot(Save, GetWorldSlot(), 0))
        UE_LOG(LogTemp, Warning, TEXT("AnimeLife: failed to save world calendar"));
}

void AAnimeLifeGameMode::BuildIsland()
{
    // Game state initialization precedes login and pawn spawning. Several
    // starts allow concurrent joins without a single occupied spawn point.
    for (int32 Index = 0; Index < 8; ++Index)
    {
        const float Angle = Index * (2.f * PI / 8.f);
        GetWorld()->SpawnActor<APlayerStart>(
            FVector(220.f * FMath::Cos(Angle), 220.f * FMath::Sin(Angle), 120.f),
            FRotator::ZeroRotator);
    }

    // A small pastel coastal-village palette. Temporary collision geometry,
    // with an exposed sandy perimeter and grass-covered center.
    const FLinearColor Sand(0.82f, 0.68f, 0.48f);
    const FLinearColor Grass(0.23f, 0.55f, 0.31f);
    const FLinearColor Road(0.52f, 0.57f, 0.65f);
    const FLinearColor Cream(0.91f, 0.79f, 0.62f);
    const FLinearColor Peach(0.91f, 0.52f, 0.43f);
    const FLinearColor Mint(0.36f, 0.75f, 0.66f);
    const FLinearColor Lavender(0.58f, 0.59f, 0.83f);
    const FLinearColor Roof(0.19f, 0.38f, 0.52f);
    const FLinearColor Wood(0.42f, 0.24f, 0.13f);
    const FLinearColor Leaves(0.18f, 0.46f, 0.26f);

    SpawnBlock(FVector(0, 0, -55), FVector(70, 70, 1), Sand);
    SpawnBlock(FVector(0, 0, -3), FVector(64, 64, 0.04f), Grass);
    SpawnBlock(FVector(0, 0, -4), FVector(5, 65, 0.08f), Road);
    SpawnBlock(FVector(0, 0, -3), FVector(65, 5, 0.08f), Road);

    // Buildings, houses, workplace and purchasable lots.
    SpawnBlock(FVector(1200, 1100, 220), FVector(6, 5, 4.4f), Cream);
    SpawnBlock(FVector(-1200, 1100, 170), FVector(5, 5, 3.4f), Peach);
    SpawnBlock(FVector(1200, -1200, 170), FVector(5, 5, 3.4f), Mint);
    SpawnBlock(FVector(-1200, -1100, 250), FVector(7, 5, 5), Lavender);
    SpawnBlock(FVector(1200, 1100, 470), FVector(7, 6, 0.5f), Roof);
    SpawnBlock(FVector(-1200, 1100, 360), FVector(6, 6, 0.5f), Roof);
    SpawnBlock(FVector(1200, -1200, 360), FVector(6, 6, 0.5f), Roof);

    for (int32 I = 0; I < 26; ++I)
    {
        const float Angle = I * 2.39996323f;
        const float Radius = 1800.f + (I % 4) * 360.f;
        const FVector P(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0);
        SpawnBlock(P + FVector(0, 0, 150), FVector(0.6f, 0.6f, 3), Wood);
        SpawnBlock(P + FVector(0, 0, 360), FVector(2.4f, 2.4f, 1.5f), Leaves);
    }

    const FVector Neighbors[] = {
        FVector(350, 600, 0), FVector(-400, 650, 0),
        FVector(550, -550, 0), FVector(-650, -450, 0)
    };
    const TCHAR* Names[] = { TEXT("Mika"), TEXT("Ren"), TEXT("Aoi"), TEXT("Hana") };
    const TCHAR* Jobs[] = { TEXT("Artist"), TEXT("Student"), TEXT("Surfer"), TEXT("Gardener") };
    const TCHAR* ResidentIds[] = {
        TEXT("island.mika"), TEXT("island.ren"), TEXT("island.aoi"), TEXT("island.hana")
    };
    const TCHAR* Topics[] = {
        TEXT("The morning light makes me want to paint."),
        TEXT("I'd love to study marine ecology someday."),
        TEXT("The waves are always different. That's what I love."),
        TEXT("Have you noticed how the trees change in the evening?")
    };
    const int32 Gains[] = { 8, 6, 10, 7 };
    const FVector WorkAnchors[] = {
        FVector(-1750, 650, 0), FVector(600, 1100, 0),
        FVector(2500, -1800, 0), FVector(-1800, -1700, 0)
    };
    const FVector LeisureAnchors[] = {
        FVector(-1800, 1800, 0), FVector(1700, 1900, 0),
        FVector(2400, 900, 0), FVector(-2200, 400, 0)
    };
    for (int32 I = 0; I < 4; ++I)
    {
        AAnimeLifeNPC* Neighbor = GetWorld()->SpawnActor<AAnimeLifeNPC>(Neighbors[I], FRotator::ZeroRotator);
        if (Neighbor)
        {
            Neighbor->ResidentId = FName(ResidentIds[I]);
            Neighbor->ConversationTopic = Topics[I];
            Neighbor->RapportGain = Gains[I];
            Neighbor->LifestyleIndex = I;
            Neighbor->WorkAnchor = WorkAnchors[I];
            Neighbor->LeisureAnchor = LeisureAnchors[I];
            Neighbor->DisplayName = Names[I];
            Neighbor->Occupation = Jobs[I];
        }
    }

    struct FSpotPlacement
    {
        FVector Location;
        EAnimeLifeSpotType Type;
    };
    const FSpotPlacement Spots[] = {
        { FVector(1200, 730, 0), EAnimeLifeSpotType::Work },
        { FVector(-1200, 730, 0), EAnimeLifeSpotType::Home },
        { FVector(1200, -830, 0), EAnimeLifeSpotType::Cafe },
        { FVector(-350, 200, 0), EAnimeLifeSpotType::Rest }
    };
    for (const FSpotPlacement& Spot : Spots)
    {
        AAnimeLifeInteractionSpot* Marker = GetWorld()->SpawnActor<AAnimeLifeInteractionSpot>(Spot.Location, FRotator::ZeroRotator);
        if (Marker) Marker->SpotType = Spot.Type;
    }

    GetWorld()->SpawnActor<AAnimeLifeDayNightLight>(FVector::ZeroVector, FRotator::ZeroRotator);
}

FString AAnimeLifeGameMode::GetProfileSlot(AController* Controller) const
{
    if (!Controller) return FString();
    if (GetNetMode() == NM_Standalone) return TEXT("AnimeLife_LocalPlayer");
    const APlayerState* PlayerState = Controller->GetPlayerState<APlayerState>();
    if (!PlayerState) return FString();
    const FUniqueNetIdRepl& NetId = PlayerState->GetUniqueId();
    if (NetId.IsValid())
    {
        const FString Id = NetId->ToString();
        return TEXT("AnimeLife_Player_") + FMD5::HashAnsiString(*Id);
    }
    // Never merge anonymous network players into one shared save file.
    return FString();
}

void AAnimeLifeGameMode::SavePlayer(AController* Controller)
{
    if (!HasAuthority() || !Controller) return;
    AAnimeLifeCharacter* Character = Cast<AAnimeLifeCharacter>(Controller->GetPawn());
    const FString Slot = GetProfileSlot(Controller);
    if (!Character || Slot.IsEmpty() || ReadOnlySlots.Contains(Slot)) return;
    UAnimeLifeSaveGame* Save = Cast<UAnimeLifeSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UAnimeLifeSaveGame::StaticClass()));
    if (!Save) return;
    Save->Coins = Character->Coins;
    Save->Energy = Character->Energy;
    Save->bOwnsHome = Character->bOwnsHome;
    Save->bOwnsCafe = Character->bOwnsCafe;
    Save->Relationships = Character->Relationships;
    if (!UGameplayStatics::SaveGameToSlot(Save, Slot, 0))
        UE_LOG(LogTemp, Warning, TEXT("AnimeLife: failed to save profile %s"), *Slot);
}

void AAnimeLifeGameMode::LoadPlayer(APlayerController* Controller)
{
    if (!HasAuthority() || !Controller) return;
    AAnimeLifeCharacter* Character = Cast<AAnimeLifeCharacter>(Controller->GetPawn());
    const FString Slot = GetProfileSlot(Controller);
    if (!Character || Slot.IsEmpty()) return;
    if (!UGameplayStatics::DoesSaveGameExist(Slot, 0)) return;
    const UAnimeLifeSaveGame* Save = Cast<UAnimeLifeSaveGame>(
        UGameplayStatics::LoadGameFromSlot(Slot, 0));
    if (!Save || Save->SchemaVersion < 1 || Save->SchemaVersion > 3)
    {
        // Never replace an unreadable/future-version profile with defaults.
        ReadOnlySlots.Add(Slot);
        UE_LOG(LogTemp, Warning, TEXT("AnimeLife: profile %s could not be loaded; writes are disabled for this session."), *Slot);
        return;
    }
    Character->Coins = AnimeLifeRules::Clamp(Save->Coins, 0, AnimeLifeRules::MaxCoins);
    Character->Energy = Save->SchemaVersion >= 2 ? AnimeLifeRules::Clamp(Save->Energy, 0, AnimeLifeRules::MaxEnergy) : AnimeLifeRules::MaxEnergy;
    Character->bOwnsHome = Save->bOwnsHome;
    Character->bOwnsCafe = Save->bOwnsCafe;
    Character->Relationships.Reset();
    if (Save->SchemaVersion >= 3)
    {
        TSet<FName> SeenResidentIds;
        for (const FAnimeLifeRelationship& SavedEntry : Save->Relationships)
        {
            if (Character->Relationships.Num() >= AnimeLifeRules::MaxRelationships) break;
            if (SavedEntry.ResidentId.IsNone() || SeenResidentIds.Contains(SavedEntry.ResidentId)) continue;
            SeenResidentIds.Add(SavedEntry.ResidentId);
            FAnimeLifeRelationship& Entry = Character->Relationships.AddDefaulted_GetRef();
            Entry = SavedEntry;
            Entry.Affinity = AnimeLifeRules::Clamp(Entry.Affinity, 0, AnimeLifeRules::MaxAffinity);
        }
    }
}

void AAnimeLifeGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
    Super::HandleStartingNewPlayer_Implementation(NewPlayer);
    LoadPlayer(NewPlayer);
}

void AAnimeLifeGameMode::Logout(AController* Exiting)
{
    SavePlayer(Exiting);
    Super::Logout(Exiting);
}

void AAnimeLifeGameMode::SaveOnlinePlayers()
{
    if (!HasAuthority()) return;
    SaveWorld();
    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
        if (APlayerController* Controller = It->Get())
            SavePlayer(Controller);
}
