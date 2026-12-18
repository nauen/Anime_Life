#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AnimeLifeNPC.generated.h"

class UStaticMeshComponent;

UCLASS()
class ANIMELIFE_API AAnimeLifeNPC : public AActor
{
    GENERATED_BODY()
public:
    AAnimeLifeNPC();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category="Life")
    FName ResidentId = NAME_None;

    UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category="Life")
    FString ConversationTopic = TEXT("It's good to see you.");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Life", meta=(ClampMin="1", ClampMax="15"))
    int32 RapportGain = 8;

    UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category="Life")
    FString DisplayName = TEXT("Neighbor");

    UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category="Life")
    FString Occupation = TEXT("Resident");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Life")
    float WanderRadius = 450.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Life")
    float WalkingSpeed = 85.f;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Life")
    bool bSleeping = false;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Life")
    FString CurrentActivity = TEXT("Morning routine");

    UPROPERTY(EditAnywhere, Category="Schedule", meta=(ClampMin="0", ClampMax="3"))
    int32 LifestyleIndex = 0;

    UPROPERTY(EditAnywhere, Category="Schedule")
    FVector WorkAnchor = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, Category="Schedule")
    FVector LeisureAnchor = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, Category="Schedule")
    FVector SocialAnchor = FVector(100.f, -150.f, 0.f);

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Head;

    FVector HomePosition;
    FVector Destination;
    float WaitRemaining = 0.f;
    int32 ActiveSchedule = -1;
    void ChooseDestination();
};
