#include "AnimeLifeGameMode.h"
#include "AnimeLifeCharacter.h"
#include "AnimeLifeNPC.h"
#include "AnimeLifeWorldState.h"
#include "AnimeLifeInteractionSpot.h"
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
    Block->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
    if (!Tag.IsNone()) Block->Tags.Add(Tag);
    Block->SetReplicates(true);
}

void AAnimeLifeGameMode::BeginPlay()
{
    Super::BeginPlay();
    if (!HasAuthority()) return;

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
        { FVector(1200, -830, 0), EAnimeLifeSpotType::Cafe }
    };
    for (const FSpotPlacement& Spot : Spots)
    {
        AAnimeLifeInteractionSpot* Marker = GetWorld()->SpawnActor<AAnimeLifeInteractionSpot>(Spot.Location, FRotator::ZeroRotator);
        if (Marker) Marker->SpotType = Spot.Type;
    }

    FActorSpawnParameters LightParams;
    ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(FVector(0, 0, 1800), FRotator(-45, -35, 0), LightParams);
    if (Sun) Sun->SetActorRotation(FRotator(-45, -35, 0));
}
