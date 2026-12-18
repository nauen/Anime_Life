#include "AnimeLifeCharacter.h"
#include "AnimeLifeHUD.h"
#include "AnimeLifeRules.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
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
#include "UObject/ConstructorHelpers.h"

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

namespace
{
    const TCHAR* SeasonLabel(int32 Day)
    {
        switch (AnimeLifeRules::SeasonForDay(Day))
        {
        case AnimeLifeRules::Season::Summer: return TEXT("Summer");
        case AnimeLifeRules::Season::Autumn: return TEXT("Autumn");
        case AnimeLifeRules::Season::Winter: return TEXT("Winter");
        default: return TEXT("Spring");
        }
    }

    const TCHAR* RelationshipLabel(int32 Affinity)
    {
        switch (AnimeLifeRules::Level(Affinity))
        {
        case AnimeLifeRules::RelationshipLevel::CloseFriend: return TEXT("Close friend");
        case AnimeLifeRules::RelationshipLevel::Friend: return TEXT("Friend");
        case AnimeLifeRules::RelationshipLevel::Acquaintance: return TEXT("Acquaintance");
        default: return TEXT("Stranger");
        }
    }
}

int32 AAnimeLifeCharacter::GetAffinity(FName ResidentId) const
{
    for (const FAnimeLifeRelationship& Entry : Relationships)
        if (Entry.ResidentId == ResidentId) return Entry.Affinity;
    return 0;
}

const AActor* AAnimeLifeCharacter::FindNearbyInteraction() const
{
    const AActor* Nearest = nullptr;
    float BestDistanceSquared = FMath::Square(260.f);
    auto Consider = [&](const AActor* Candidate)
    {
        if (!IsValid(Candidate)) return;
        const float DistanceSquared = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
        if (DistanceSquared < BestDistanceSquared)
        {
            Nearest = Candidate;
            BestDistanceSquared = DistanceSquared;
        }
    };
    for (TActorIterator<AAnimeLifeNPC> It(GetWorld()); It; ++It) Consider(*It);
    for (TActorIterator<AAnimeLifeInteractionSpot> It(GetWorld()); It; ++It) Consider(*It);
    return Nearest;
}

void AAnimeLifeCharacter::ChatWith(const AAnimeLifeNPC& Neighbor, double Now)
{
    using namespace AnimeLifeRules;
    if (Neighbor.ResidentId.IsNone())
    {
        ClientInteractionFeedback(TEXT("This resident has not been assigned a profile."));
        return;
    }
    FAnimeLifeRelationship* Entry = Relationships.FindByPredicate(
        [&](const FAnimeLifeRelationship& Value) { return Value.ResidentId == Neighbor.ResidentId; });
    if (!Entry && Relationships.Num() >= MaxRelationships)
    {
        ClientInteractionFeedback(TEXT("Your resident contact list is full."));
        return;
    }

    int32 Affinity = Entry ? Entry->Affinity : 0;
    const double* PreviousChat = LastChatTimes.Find(Neighbor.ResidentId);
    double LastChat = PreviousChat ? *PreviousChat : -1000.0;
    const int32 Before = Affinity;
    const Result Outcome = Chat(Affinity, Neighbor.bSleeping, Neighbor.RapportGain, Now, LastChat);
    switch (Outcome)
    {
    case Result::Sleeping:
        ClientInteractionFeedback(FString::Printf(TEXT("%s is sleeping. Come back after 07:00."), *Neighbor.DisplayName));
        return;
    case Result::Cooldown:
        ClientInteractionFeedback(FString::Printf(TEXT("Give %s a moment before chatting again."), *Neighbor.DisplayName));
        return;
    case Result::AtMaximum:
        LastChatTimes.Add(Neighbor.ResidentId, LastChat);
        ClientInteractionFeedback(FString::Printf(TEXT("%s: It's lovely to see you again!"), *Neighbor.DisplayName));
        return;
    case Result::Success:
        if (!Entry)
        {
            Entry = &Relationships.AddDefaulted_GetRef();
            Entry->ResidentId = Neighbor.ResidentId;
        }
        Entry->Affinity = Affinity;
        LastChatTimes.Add(Neighbor.ResidentId, LastChat);
        if (Level(Before) != Level(Affinity))
            ClientInteractionFeedback(FString::Printf(TEXT("%s is now your %s! (%d/100)"),
                *Neighbor.DisplayName, RelationshipLabel(Affinity), Affinity));
        else
            ClientInteractionFeedback(FString::Printf(TEXT("%s: %s  (+%d rapport)"),
                *Neighbor.DisplayName, *Neighbor.ConversationTopic, Affinity - Before));
        return;
    default:
        return;
    }
}

void AAnimeLifeCharacter::PerformInteraction()
{
    if (!HasAuthority() || !GetController()) return;
    using namespace AnimeLifeRules;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now - LastInteractionRequestTime < 0.2) return;
    LastInteractionRequestTime = Now;

    const AActor* Nearest = FindNearbyInteraction();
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
        {
            const int32 Before = Coins;
            switch (Work(Coins, Energy, bOwnsCafe, Now, LastWorkTime))
            {
            case Result::Success:
                ClientInteractionFeedback(FString::Printf(TEXT("Work completed: +%d coins"), Coins - Before));
                break;
            case Result::InsufficientEnergy:
                ClientInteractionFeedback(TEXT("Too tired to work. Find the rest spot."));
                break;
            case Result::AtMaximum:
                ClientInteractionFeedback(TEXT("Your wallet is full."));
                break;
            default:
                ClientInteractionFeedback(TEXT("Work break: wait 15 seconds between shifts."));
                break;
            }
            break;
        }
        case EAnimeLifeSpotType::Home:
            switch (Purchase(Coins, bOwnsHome, HomeCost))
            {
            case Result::Success: ClientInteractionFeedback(TEXT("Congratulations! Home purchased.")); break;
            case Result::AlreadyOwned: ClientInteractionFeedback(TEXT("You already own a home.")); break;
            default: ClientInteractionFeedback(TEXT("A home costs 100 coins.")); break;
            }
            break;
        case EAnimeLifeSpotType::Rest:
            if (Energy >= MaxEnergy) ClientInteractionFeedback(TEXT("You are already fully rested."));
            else { Energy = MaxEnergy; ClientInteractionFeedback(TEXT("Rested! Energy restored to 100.")); }
            break;
        case EAnimeLifeSpotType::Cafe:
            switch (Purchase(Coins, bOwnsCafe, CafeCost))
            {
            case Result::Success: ClientInteractionFeedback(TEXT("Cafe purchased! Work now pays 65 coins.")); break;
            case Result::AlreadyOwned: ClientInteractionFeedback(TEXT("You already own a cafe.")); break;
            default: ClientInteractionFeedback(TEXT("A cafe costs 160 coins.")); break;
            }
            break;
        }
    }
    else if (const AAnimeLifeNPC* Neighbor = Cast<AAnimeLifeNPC>(Nearest))
        ChatWith(*Neighbor, Now);
}

void AAnimeLifeCharacter::ClientInteractionFeedback_Implementation(const FString& Message)
{
    InteractionFeedback = Message;
    InteractionFeedbackUntil = GetWorld() ? GetWorld()->GetTimeSeconds() + 4.f : 0.f;
}

void AAnimeLifeCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    // Falling off the prototype island should not destroy the player and
    // everything stored on their pawn. Recover at a free island spawn.
    if (HasAuthority() && GetController() && GetActorLocation().Z < -300.f)
    {
        for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
        {
            if (TeleportTo(It->GetActorLocation(), It->GetActorRotation(), false, false))
            {
                GetCharacterMovement()->StopMovementImmediately();
                ForceNetUpdate();
                ClientInteractionFeedback(TEXT("Back on the island. Your belongings are safe."));
                break;
            }
        }
    }
    if (!IsLocallyControlled())
    {
        if (LifeHUD)
        {
            LifeHUD->RemoveFromParent();
            LifeHUD = nullptr;
        }
        return;
    }
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now < NextHUDUpdate) return;
    NextHUDUpdate = Now + 0.2;
    if (!LifeHUD)
    {
        if (APlayerController* PC = Cast<APlayerController>(GetController()); PC && PC->IsLocalController())
        {
            LifeHUD = CreateWidget<UAnimeLifeHUD>(PC, UAnimeLifeHUD::StaticClass());
            if (LifeHUD) LifeHUD->AddToPlayerScreen();
        }
    }
    if (!LifeHUD) return;

    FString Nearby = TEXT("Explore the island");
    const AActor* Candidate = FindNearbyInteraction();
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
        const int32 Affinity = GetAffinity(Neighbor->ResidentId);
        Nearby = Neighbor->bSleeping
            ? FString::Printf(TEXT("%s is sleeping (07:00-22:00 awake)"), *Neighbor->DisplayName)
            : FString::Printf(TEXT("E: Chat with %s (%s) | %s\n%s | Rapport %d/100"),
                *Neighbor->DisplayName, *Neighbor->Occupation, *Neighbor->CurrentActivity, RelationshipLabel(Affinity), Affinity);
    }
    const AAnimeLifeWorldState* WorldState = GetWorld()->GetGameState<AAnimeLifeWorldState>();
    const int32 Day = WorldState ? WorldState->DayNumber : 1;
    const float Hour = WorldState ? WorldState->TimeOfDay : 8.f;
    const FString Status = FString::Printf(
        TEXT("ANIME LIFE | %s | Day %d | %02d:%02d | Coins: %d | Energy: %d | Home: %s | Cafe: %s\nWASD move | Mouse look | Space jump | Shift sprint"),
        SeasonLabel(Day), Day, FMath::FloorToInt(Hour), FMath::FloorToInt(FMath::Frac(Hour) * 60.f),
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
    DOREPLIFETIME_CONDITION(AAnimeLifeCharacter, Relationships, COND_OwnerOnly);
}
