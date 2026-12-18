#include "AnimeLifeNPC.h"
#include "AnimeLifeWorldState.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AAnimeLifeNPC::AAnimeLifeNPC()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    SetReplicateMovement(true);
    Tags.Add(TEXT("NPC"));

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(RootComponent);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetRelativeLocation(FVector(0, 0, 80));
    Body->SetRelativeScale3D(FVector(0.45f, 0.3f, 0.85f));

    Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
    Head->SetupAttachment(RootComponent);
    Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Head->SetRelativeLocation(FVector(0, 0, 190));
    Head->SetRelativeScale3D(FVector(0.38f));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (Sphere.Succeeded())
    {
        Body->SetStaticMesh(Sphere.Object);
        Head->SetStaticMesh(Sphere.Object);
    }
}

void AAnimeLifeNPC::BeginPlay()
{
    Super::BeginPlay();
    HomePosition = GetActorLocation();
    Destination = HomePosition;
    WaitRemaining = FMath::FRandRange(1.f, 4.f);
}

void AAnimeLifeNPC::ChooseDestination()
{
    const float Angle = FMath::FRandRange(0.f, 2.f * PI);
    const float Radius = FMath::Sqrt(FMath::FRand()) * WanderRadius;
    Destination = HomePosition + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0);
}

void AAnimeLifeNPC::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority()) return;
    const AAnimeLifeWorldState* State = GetWorld()->GetGameState<AAnimeLifeWorldState>();
    const float Hour = State ? State->TimeOfDay : 12.f;
    bSleeping = Hour >= 22.f || Hour < 7.f;
    if (bSleeping) return;
    if (WaitRemaining > 0.f)
    {
        WaitRemaining -= DeltaSeconds;
        return;
    }
    const FVector Offset = Destination - GetActorLocation();
    if (Offset.SizeSquared2D() < FMath::Square(15.f))
    {
        WaitRemaining = FMath::FRandRange(2.f, 7.f);
        ChooseDestination();
        return;
    }
    const FVector Direction = Offset.GetSafeNormal2D();
    const float Step = FMath::Min(WalkingSpeed * DeltaSeconds, Offset.Size2D());
    SetActorLocation(GetActorLocation() + Direction * Step);
    SetActorRotation(Direction.Rotation());
}

void AAnimeLifeNPC::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AAnimeLifeNPC, ResidentId);
    DOREPLIFETIME(AAnimeLifeNPC, ConversationTopic);
    DOREPLIFETIME(AAnimeLifeNPC, DisplayName);
    DOREPLIFETIME(AAnimeLifeNPC, Occupation);
    DOREPLIFETIME(AAnimeLifeNPC, bSleeping);
}
