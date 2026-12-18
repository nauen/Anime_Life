#include "AnimeLifeBlock.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

AAnimeLifeBlock::AAnimeLifeBlock()
{
    bReplicates = true;
    SetReplicateMovement(true);
    UStaticMeshComponent* Mesh = GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Mesh->SetStaticMesh(Cube.Object);
    // Engine shape material exposes a vector Color parameter; no external
    // asset downloads or redistributable proprietary game art are needed.
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (ShapeMaterial.Succeeded()) Mesh->SetMaterial(0, ShapeMaterial.Object);
}

void AAnimeLifeBlock::SetLayoutScale(const FVector& Scale)
{
    if (!HasAuthority()) return;
    LayoutScale = Scale;
    OnRep_LayoutScale();
}

void AAnimeLifeBlock::OnRep_LayoutScale()
{
    SetActorScale3D(LayoutScale);
}

void AAnimeLifeBlock::SetLayoutTint(const FLinearColor& Tint)
{
    if (!HasAuthority()) return;
    LayoutTint = Tint;
    OnRep_LayoutTint();
}

void AAnimeLifeBlock::OnRep_LayoutTint()
{
    if (GetNetMode() == NM_DedicatedServer) return;
    UStaticMeshComponent* Mesh = GetStaticMeshComponent();
    if (!Mesh || !Mesh->GetMaterial(0)) return;
    UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
    if (!Material) Material = Mesh->CreateDynamicMaterialInstance(0);
    if (Material) Material->SetVectorParameterValue(TEXT("Color"), LayoutTint);
}

void AAnimeLifeBlock::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(AAnimeLifeBlock, LayoutScale, COND_InitialOnly);
    DOREPLIFETIME_CONDITION(AAnimeLifeBlock, LayoutTint, COND_InitialOnly);
}
