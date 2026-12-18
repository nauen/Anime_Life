#include "AnimeLifeBlock.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AAnimeLifeBlock::AAnimeLifeBlock()
{
    bReplicates = true;
    SetReplicateMovement(true);
    UStaticMeshComponent* Mesh = GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Mesh->SetStaticMesh(Cube.Object);
}
