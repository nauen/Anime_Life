#include "AnimeLifeInteractionSpot.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AAnimeLifeInteractionSpot::AAnimeLifeInteractionSpot()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
    Marker->SetupAttachment(RootComponent);
    Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Marker->SetRelativeLocation(FVector(0, 0, 65));
    Marker->SetRelativeScale3D(FVector(0.35f, 0.35f, 1.3f));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (Cylinder.Succeeded()) Marker->SetStaticMesh(Cylinder.Object);
}

void AAnimeLifeInteractionSpot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AAnimeLifeInteractionSpot, SpotType);
}
