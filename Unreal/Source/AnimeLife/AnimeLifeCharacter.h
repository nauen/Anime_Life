#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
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

    float LastWorkTime = -1000.f;
    float LastChatTime = -1000.f;
    float LastInteractionRequestTime = -1000.f;

    UFUNCTION(Server, Reliable)
    void ServerInteract();

    void PerformInteraction();

    UFUNCTION(Client, Reliable)
    void ClientInteractionFeedback(const FString& Message);

    FString InteractionFeedback;
    float InteractionFeedbackUntil = 0.f;
};
