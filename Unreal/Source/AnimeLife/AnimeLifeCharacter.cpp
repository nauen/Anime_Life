#include "AnimeLifeCharacter.h"
#include "AnimeLifeHUD.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "AnimeLifeNPC.h"
#include "AnimeLifeWorldState.h"
#include "AnimeLifeInteractionSpot.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Net/UnrealNetwork.h"

AAnimeLifeCharacter::AAnimeLifeCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    SetReplicateMovement(true);
    GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
    GetCharacterMovement()->MaxWalkSpeed = 450.f;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    bUseControllerRotationYaw = false;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 420.f;
    CameraBoom->SetRelativeLocation(FVector(0, 0, 90));
    CameraBoom->bUsePawnControlRotation = true;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
    BodyMesh->SetupAttachment(RootComponent);
    BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BodyMesh->SetRelativeLocation(FVector(0, 0, -22));
    BodyMesh->SetRelativeScale3D(FVector(0.38f, 0.27f, 0.65f));

    HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(RootComponent);
    HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HeadMesh->SetRelativeLocation(FVector(0, 0, 49));
    HeadMesh->SetRelativeScale3D(FVector(0.36f));

    if (Sphere.Succeeded())
    {
        BodyMesh->SetStaticMesh(Sphere.Object);
        HeadMesh->SetStaticMesh(Sphere.Object);
    }
}

void AAnimeLifeCharacter::MoveForward(float Value)
{
    if (Controller && !FMath::IsNearlyZero(Value))
        AddMovementInput(FRotationMatrix(FRotator(0, Controller->GetControlRotation().Yaw, 0)).GetUnitAxis(EAxis::X), Value);
}

void AAnimeLifeCharacter::MoveRight(float Value)
{
    if (Controller && !FMath::IsNearlyZero(Value))
        AddMovementInput(FRotationMatrix(FRotator(0, Controller->GetControlRotation().Yaw, 0)).GetUnitAxis(EAxis::Y), Value);
}

void AAnimeLifeCharacter::Turn(float Value) { AddControllerYawInput(Value); }
void AAnimeLifeCharacter::LookUp(float Value) { AddControllerPitchInput(Value); }
void AAnimeLifeCharacter::StartSprint()
{
    GetCharacterMovement()->MaxWalkSpeed = 720.f;
    if (!HasAuthority()) ServerSetSprinting(true);
}
void AAnimeLifeCharacter::StopSprint()
{
    GetCharacterMovement()->MaxWalkSpeed = 450.f;
    if (!HasAuthority()) ServerSetSprinting(false);
}
void AAnimeLifeCharacter::ServerSetSprinting_Implementation(bool bSprint)
{
    GetCharacterMovement()->MaxWalkSpeed = bSprint ? 720.f : 450.f;
}

void AAnimeLifeCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("MoveForward", this, &AAnimeLifeCharacter::MoveForward);
    Input->BindAxis("MoveRight", this, &AAnimeLifeCharacter::MoveRight);
    Input->BindAxis("Turn", this, &AAnimeLifeCharacter::Turn);
    Input->BindAxis("LookUp", this, &AAnimeLifeCharacter::LookUp);
    Input->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
    Input->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);
    Input->BindAction("Interact", IE_Pressed, this, &AAnimeLifeCharacter::Interact);
    Input->BindAction("Sprint", IE_Pressed, this, &AAnimeLifeCharacter::StartSprint);
    Input->BindAction("Sprint", IE_Released, this, &AAnimeLifeCharacter::StopSprint);
}

void AAnimeLifeCharacter::Interact()
{
    if (HasAuthority()) PerformInteraction();
    else ServerInteract();
}

void AAnimeLifeCharacter::ServerInteract_Implementation() { PerformInteraction(); }

void AAnimeLifeCharacter::PerformInteraction()
{
    if (!HasAuthority()) return;
    const float Now = GetWorld()->GetTimeSeconds();
    // Bound reliable RPC processing for repeated key presses / malicious clients.
    if (Now - LastInteractionRequestTime < 0.2f) return;
    LastInteractionRequestTime = Now;
    AActor* Nearest = nullptr;
    float BestDistanceSquared = FMath::Square(260.f);
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        AActor* Candidate = *It;
        if (Candidate == this ||
            (!Candidate->IsA<AAnimeLifeNPC>() && !Candidate->IsA<AAnimeLifeInteractionSpot>())) continue;
        const float DistanceSquared = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
        if (DistanceSquared < BestDistanceSquared)
        {
            Nearest = Candidate;
            BestDistanceSquared = DistanceSquared;
        }
    }
    if (!Nearest)
    {
        ClientInteractionFeedback(TEXT("Move closer to a person or activity."));
        return;
    }

    if (const AAnimeLifeInteractionSpot* Spot = Cast<AAnimeLifeInteractionSpot>(Nearest))
    {
        switch (Spot->SpotType)
        {
        case EAnimeLifeSpotType::Work:
            if (Energy < 20) ClientInteractionFeedback(TEXT("Too tired to work. Find the rest spot."));
            else if (Now - LastWorkTime >= 15.f)
            {
                Coins = FMath::Min(100000000, Coins + (bOwnsCafe ? 65 : 35));
                Energy = FMath::Max(0, Energy - 20);
                LastWorkTime = Now;
                ClientInteractionFeedback(FString::Printf(TEXT("Work completed: +%d coins"), bOwnsCafe ? 65 : 35));
            }
            else ClientInteractionFeedback(TEXT("Work break: wait 15 seconds between shifts."));
            break;
        case EAnimeLifeSpotType::Home:
            if (bOwnsHome) ClientInteractionFeedback(TEXT("You already own a home."));
            else if (Coins < 100) ClientInteractionFeedback(TEXT("A home costs 100 coins."));
            else { Coins -= 100; bOwnsHome = true; ClientInteractionFeedback(TEXT("Congratulations! Home purchased.")); }
            break;
        case EAnimeLifeSpotType::Rest:
            if (Energy >= 100) ClientInteractionFeedback(TEXT("You are already fully rested."));
            else { Energy = 100; ClientInteractionFeedback(TEXT("Rested! Energy restored to 100.")); }
            break;
        case EAnimeLifeSpotType::Cafe:
            if (bOwnsCafe) ClientInteractionFeedback(TEXT("You already own a cafe."));
            else if (Coins < 160) ClientInteractionFeedback(TEXT("A cafe costs 160 coins."));
            else { Coins -= 160; bOwnsCafe = true; ClientInteractionFeedback(TEXT("Cafe purchased! Work now pays 65 coins.")); }
            break;
        }
    }
    else if (const AAnimeLifeNPC* Neighbor = Cast<AAnimeLifeNPC>(Nearest); Neighbor && Neighbor->bSleeping)
        ClientInteractionFeedback(TEXT("Your neighbor is sleeping. Come back after 07:00."));
    else if (Cast<AAnimeLifeNPC>(Nearest) && Now - LastChatTime >= 20.f)
    {
        Coins = FMath::Min(100000000, Coins + 5);
        LastChatTime = Now;
        ClientInteractionFeedback(TEXT("Nice conversation! +5 coins."));
    }
    else if (Cast<AAnimeLifeNPC>(Nearest))
        ClientInteractionFeedback(TEXT("Give your neighbor a moment before chatting again."));
}

void AAnimeLifeCharacter::ClientInteractionFeedback_Implementation(const FString& Message)
{
    InteractionFeedback = Message;
    InteractionFeedbackUntil = GetWorld() ? GetWorld()->GetTimeSeconds() + 4.f : 0.f;
}

void AAnimeLifeCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!IsLocallyControlled()) return;
    if (!LifeHUD)
    {
        if (APlayerController* PC = Cast<APlayerController>(GetController()))
        {
            LifeHUD = CreateWidget<UAnimeLifeHUD>(PC, UAnimeLifeHUD::StaticClass());
            if (LifeHUD) LifeHUD->AddToViewport();
        }
    }
    FString Nearby = TEXT("Explore the island");
    float BestDistanceSquared = FMath::Square(260.f);
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        const AActor* Candidate = *It;
        if (Candidate == this ||
            (!Candidate->IsA<AAnimeLifeNPC>() && !Candidate->IsA<AAnimeLifeInteractionSpot>())) continue;
        const float DistanceSquared = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
        if (DistanceSquared < BestDistanceSquared)
        {
            BestDistanceSquared = DistanceSquared;
            if (const AAnimeLifeInteractionSpot* Spot = Cast<AAnimeLifeInteractionSpot>(Candidate))
            {
                switch (Spot->SpotType)
                {
                case EAnimeLifeSpotType::Work: Nearby = TEXT("E: Work (+35 coins, +65 with cafe; 15s cooldown)"); break;
                case EAnimeLifeSpotType::Home: Nearby = bOwnsHome ? TEXT("Your home") : TEXT("E: Buy home (100 coins)"); break;
                case EAnimeLifeSpotType::Rest: Nearby = TEXT("E: Rest (restore energy)"); break;
                case EAnimeLifeSpotType::Cafe: Nearby = bOwnsCafe ? TEXT("Your cafe") : TEXT("E: Buy cafe (160 coins)"); break;
                }
            }
            else if (const AAnimeLifeNPC* Neighbor = Cast<AAnimeLifeNPC>(Candidate))
            {
                Nearby = Neighbor->bSleeping
                    ? FString::Printf(TEXT("%s is sleeping (07:00-22:00 awake)"), *Neighbor->DisplayName)
                    : FString::Printf(TEXT("E: Chat with %s (%s; 20s cooldown)"), *Neighbor->DisplayName, *Neighbor->Occupation);
            }
        }
    }
    const AAnimeLifeWorldState* WorldState = GetWorld()->GetGameState<AAnimeLifeWorldState>();
    const int32 Day = WorldState ? WorldState->DayNumber : 1;
    const float Hour = WorldState ? WorldState->TimeOfDay : 8.f;
    const FString Status = FString::Printf(
        TEXT("ANIME LIFE | Day %d | %02d:%02d | Coins: %d | Energy: %d | Home: %s | Cafe: %s\nWASD move | Mouse look | Space jump | Shift sprint"),
        Day, FMath::FloorToInt(Hour), FMath::FloorToInt(FMath::Frac(Hour) * 60.f),
        Coins, Energy, bOwnsHome ? TEXT("Yes") : TEXT("No"), bOwnsCafe ? TEXT("Yes") : TEXT("No"));
    if (LifeHUD)
    {
        const FString Feedback = GetWorld()->GetTimeSeconds() < InteractionFeedbackUntil
            ? InteractionFeedback : FString();
        LifeHUD->UpdateStatus(Status, Nearby, Feedback, Energy);
    }
}

void AAnimeLifeCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (LifeHUD)
    {
        LifeHUD->RemoveFromParent();
        LifeHUD = nullptr;
    }
    Super::EndPlay(EndPlayReason);
}

void AAnimeLifeCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AAnimeLifeCharacter, Coins);
    DOREPLIFETIME(AAnimeLifeCharacter, Energy);
    DOREPLIFETIME(AAnimeLifeCharacter, bOwnsHome);
    DOREPLIFETIME(AAnimeLifeCharacter, bOwnsCafe);
}
