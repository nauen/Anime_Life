#include "AnimeLifeGameMode.h"
#include "AnimeLifeCharacter.h"
#include "AnimeLifeNPC.h"
#include "AnimeLifeWorldState.h"
#include "AnimeLifeDayNightLight.h"
#include "AnimeLifeInteractionSpot.h"
#include "AnimeLifeSaveGame.h"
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
    GameStateClass = AAnimeLifeWorldState::StaticClass();
}

void AAnimeLifeGameMode::SpawnBlock(const FVector& Position, const FVector& Scale, FName Tag)
{
    AStaticMeshActor* Block = GetWorld()->SpawnActor<AStaticMeshActor>(Position, FRotator::ZeroRotator);
    if (!Block) return;
    static UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    Block->GetStaticMeshComponent()->SetStaticMesh(Cube);
    Block->SetActorScale3D(Scale);
    Block->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
    if (!Tag.IsNone()) Block->Tags.Add(Tag);
    Block->SetReplicates(true);
    Block->SetReplicateMovement(false);
}

void AAnimeLifeGameMode::StartPlay()
{
    if (HasAuthority())
    {
        // Create the spawn point before StartPlay begins actors' BeginPlay.
        GetWorld()->SpawnActor<APlayerStart>(FVector(0, 0, 120), FRotator::ZeroRotator);
    }
    Super::StartPlay();
}

void AAnimeLifeGameMode::BeginPlay()
{
    Super::BeginPlay();
    if (!HasAuthority()) return;
    GetWorldTimerManager().SetTimer(AutosaveTimer, this, &AAnimeLifeGameMode::SaveOnlinePlayers, 60.f, true);

    // Cube dimensions are 100 Unreal units. Island surface is Z=0.
    SpawnBlock(FVector(0, 0, -55), FVector(70, 70, 1));
    SpawnBlock(FVector(0, 0, -4), FVector(5, 65, 0.08f));
    SpawnBlock(FVector(0, 0, -3), FVector(65, 5, 0.08f));

    // Buildings, houses, workplace and purchasable lots.
    SpawnBlock(FVector(1200, 1100, 220), FVector(6, 5, 4.4f));
    SpawnBlock(FVector(-1200, 1100, 170), FVector(5, 5, 3.4f));
    SpawnBlock(FVector(1200, -1200, 170), FVector(5, 5, 3.4f));
    SpawnBlock(FVector(-1200, -1100, 250), FVector(7, 5, 5));
    SpawnBlock(FVector(1200, 1100, 470), FVector(7, 6, 0.5f));
    SpawnBlock(FVector(-1200, 1100, 360), FVector(6, 6, 0.5f));
    SpawnBlock(FVector(1200, -1200, 360), FVector(6, 6, 0.5f));

    for (int32 I = 0; I < 26; ++I)
    {
        const float Angle = I * 2.39996323f;
        const float Radius = 1800.f + (I % 4) * 360.f;
        const FVector P(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0);
        SpawnBlock(P + FVector(0, 0, 150), FVector(0.6f, 0.6f, 3));
        SpawnBlock(P + FVector(0, 0, 360), FVector(2.4f, 2.4f, 1.5f));
    }

    const FVector Neighbors[] = {
        FVector(350, 600, 0), FVector(-400, 650, 0),
        FVector(550, -550, 0), FVector(-650, -450, 0)
    };
    const TCHAR* Names[] = { TEXT("Mika"), TEXT("Ren"), TEXT("Aoi"), TEXT("Hana") };
    const TCHAR* Jobs[] = { TEXT("Artist"), TEXT("Student"), TEXT("Surfer"), TEXT("Gardener") };
    for (int32 I = 0; I < 4; ++I)
    {
        AAnimeLifeNPC* Neighbor = GetWorld()->SpawnActor<AAnimeLifeNPC>(Neighbors[I], FRotator::ZeroRotator);
        if (Neighbor)
        {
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

    GetWorld()->SpawnActor<AAnimeLifeDayNightLight>(FVector(0, 0, 1800), FRotator::ZeroRotator);
}

FString AAnimeLifeGameMode::GetProfileSlot(AController* Controller) const
{
    if (!Controller) return FString();
    if (GetNetMode() == NM_Standalone) return TEXT("AnimeLife_LocalPlayer");
    if (!Controller->PlayerState) return FString();
    const FUniqueNetIdRepl& NetId = Controller->PlayerState->GetUniqueId();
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
    if (!Character || Slot.IsEmpty()) return;
    UAnimeLifeSaveGame* Save = Cast<UAnimeLifeSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UAnimeLifeSaveGame::StaticClass()));
    if (!Save) return;
    Save->Coins = Character->Coins;
    Save->Energy = Character->Energy;
    Save->bOwnsHome = Character->bOwnsHome;
    Save->bOwnsCafe = Character->bOwnsCafe;
    if (!UGameplayStatics::SaveGameToSlot(Save, Slot, 0))
        UE_LOG(LogTemp, Warning, TEXT("AnimeLife: failed to save profile %s"), *Slot);
}

void AAnimeLifeGameMode::LoadPlayer(APlayerController* Controller)
{
    if (!HasAuthority() || !Controller) return;
    AAnimeLifeCharacter* Character = Cast<AAnimeLifeCharacter>(Controller->GetPawn());
    const FString Slot = GetProfileSlot(Controller);
    if (!Character || Slot.IsEmpty()) return;
    const UAnimeLifeSaveGame* Save = Cast<UAnimeLifeSaveGame>(
        UGameplayStatics::LoadGameFromSlot(Slot, 0));
    if (!Save || (Save->SchemaVersion != 1 && Save->SchemaVersion != 2)) return;
    Character->Coins = FMath::Clamp(Save->Coins, 0, 100000000);
    Character->Energy = Save->SchemaVersion >= 2 ? FMath::Clamp(Save->Energy, 0, 100) : 100;
    Character->bOwnsHome = Save->bOwnsHome;
    Character->bOwnsCafe = Save->bOwnsCafe;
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
    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
        if (APlayerController* Controller = It->Get())
            SavePlayer(Controller);
}
