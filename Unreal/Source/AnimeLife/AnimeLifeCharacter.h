#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AnimeLifeRelationship.h"
#include "AnimeLifeCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UAnimeLifeHUD;

UCLASS()
class ANIMELIFE_API AAnimeLifeCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AAnimeLifeCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Life")
    int32 Coins = 120;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Life")
    int32 Energy = 100;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Life")
    bool bOwnsHome = false;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Life")
    bool bOwnsCafe = false;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Life")
    TArray<FAnimeLifeRelationship> Relationships;

    int32 GetAffinity(FName ResidentId) const;

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USpringArmComponent> CameraBoom;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCameraComponent> FollowCamera;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> BodyMesh;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> HeadMesh;

    UPROPERTY(Transient)
    TObjectPtr<UAnimeLifeHUD> LifeHUD;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void LookUp(float Value);
    void Interact();
    void StartSprint();
    void StopSprint();

    UFUNCTION(Server, Reliable)
    void ServerSetSprinting(bool bSprint);

    double LastWorkTime = -1000.0;
    TMap<FName, double> LastChatTimes;
    double LastInteractionRequestTime = -1000.0;
    double NextHUDUpdate = 0.0;

    const AActor* FindNearbyInteraction() const;
    void ChatWith(const class AAnimeLifeNPC& Neighbor, double Now);

    UFUNCTION(Server, Reliable)
    void ServerInteract();

    void PerformInteraction();

    UFUNCTION(Client, Reliable)
    void ClientInteractionFeedback(const FString& Message);

    FString InteractionFeedback;
    double InteractionFeedbackUntil = 0.0;
};
