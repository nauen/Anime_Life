#include "AnimeLifeCharacter.h"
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
void AAnimeLifeCharacter::StartSprint() { GetCharacterMovement()->MaxWalkSpeed = 720.f; }
void AAnimeLifeCharacter::StopSprint() { GetCharacterMovement()->MaxWalkSpeed = 450.f; }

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
    AActor* Nearest = nullptr;
    float BestDistanceSquared = FMath::Square(260.f);
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        AActor* Candidate = *It;
        if (Candidate == this || Candidate->Tags.IsEmpty()) continue;
        const float DistanceSquared = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
        if (DistanceSquared < BestDistanceSquared)
        {
            Nearest = Candidate;
            BestDistanceSquared = DistanceSquared;
        }
    }
    if (!Nearest) return;

    if (Nearest->ActorHasTag(TEXT("Work"))) Coins += bOwnsCafe ? 65 : 35;
    else if (Nearest->ActorHasTag(TEXT("Home")) && !bOwnsHome && Coins >= 100)
    {
        Coins -= 100;
        bOwnsHome = true;
    }
    else if (Nearest->ActorHasTag(TEXT("Cafe")) && !bOwnsCafe && Coins >= 160)
    {
        Coins -= 160;
        bOwnsCafe = true;
    }
    else if (Nearest->ActorHasTag(TEXT("NPC"))) Coins += 5;
}

void AAnimeLifeCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!IsLocallyControlled() || !GEngine) return;
    FString Nearby = TEXT("Explore the island");
    float BestDistanceSquared = FMath::Square(260.f);
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        const AActor* Candidate = *It;
        if (Candidate == this || Candidate->Tags.IsEmpty()) continue;
        const float DistanceSquared = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
        if (DistanceSquared < BestDistanceSquared)
        {
            BestDistanceSquared = DistanceSquared;
            if (Candidate->ActorHasTag(TEXT("Work"))) Nearby = TEXT("E: Work (+35 coins, +65 with cafe)");
            else if (Candidate->ActorHasTag(TEXT("Home"))) Nearby = bOwnsHome ? TEXT("Your home") : TEXT("E: Buy home (100 coins)");
            else if (Candidate->ActorHasTag(TEXT("Cafe"))) Nearby = bOwnsCafe ? TEXT("Your cafe") : TEXT("E: Buy cafe (160 coins)");
            else if (Candidate->ActorHasTag(TEXT("NPC"))) Nearby = TEXT("E: Chat with neighbor (+5 coins)");
        }
    }
    const FString Status = FString::Printf(TEXT("ANIME LIFE | Coins: %d | Home: %s | Cafe: %s\nWASD move | Mouse look | Space jump | Shift sprint\n%s"),
        Coins, bOwnsHome ? TEXT("Yes") : TEXT("No"), bOwnsCafe ? TEXT("Yes") : TEXT("No"), *Nearby);
    GEngine->AddOnScreenDebugMessage(1001, 0.05f, FColor::Cyan, Status);
}

void AAnimeLifeCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AAnimeLifeCharacter, Coins);
    DOREPLIFETIME(AAnimeLifeCharacter, bOwnsHome);
    DOREPLIFETIME(AAnimeLifeCharacter, bOwnsCafe);
}
