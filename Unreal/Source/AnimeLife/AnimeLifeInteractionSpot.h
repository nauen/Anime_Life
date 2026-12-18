#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AnimeLifeInteractionSpot.generated.h"

class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EAnimeLifeSpotType : uint8
{
    Work,
    Home,
    Cafe,
    Rest
};

UCLASS()
class ANIMELIFE_API AAnimeLifeInteractionSpot : public AActor
{
    GENERATED_BODY()
public:
    AAnimeLifeInteractionSpot();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category="Life")
    EAnimeLifeSpotType SpotType = EAnimeLifeSpotType::Work;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Marker;
};
