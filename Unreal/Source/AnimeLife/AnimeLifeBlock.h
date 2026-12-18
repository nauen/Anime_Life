#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "AnimeLifeBlock.generated.h"

UCLASS()
class ANIMELIFE_API AAnimeLifeBlock : public AStaticMeshActor
{
    GENERATED_BODY()
public:
    AAnimeLifeBlock();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void SetLayoutScale(const FVector& Scale);
    void SetLayoutTint(const FLinearColor& Tint);

private:
    // FRepMovement does not carry scale. Replicate the initial layout explicitly.
    UPROPERTY(ReplicatedUsing=OnRep_LayoutScale)
    FVector LayoutScale = FVector::OneVector;

    UFUNCTION()
    void OnRep_LayoutScale();

    UPROPERTY(ReplicatedUsing=OnRep_LayoutTint)
    FLinearColor LayoutTint = FLinearColor::White;

    UFUNCTION()
    void OnRep_LayoutTint();
};
