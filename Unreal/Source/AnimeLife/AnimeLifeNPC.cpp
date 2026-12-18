#include "AnimeLifeNPC.h"
#include "AnimeLifeWorldState.h"
#include "AnimeLifeRules.h"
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
    using AnimeLifeRules::ResidentActivity;
    FVector Center = HomePosition;
    float Radius = 120.f;
    switch (static_cast<ResidentActivity>(ActiveSchedule))
    {
    case ResidentActivity::Sleeping:
        Destination = HomePosition;
        return;
    case ResidentActivity::Work:
        Center = WorkAnchor;
        break;
    case ResidentActivity::Leisure:
        Center = LeisureAnchor;
        Radius = WanderRadius;
        break;
    case ResidentActivity::Social:
        Center = SocialAnchor;
        Radius = 180.f;
        break;
    default:
        break;
    }
    const float Angle = FMath::FRandRange(0.f, 2.f * PI);
    const float Distance = FMath::Sqrt(FMath::FRand()) * Radius;
    Destination = Center + FVector(FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance, 0);
    Destination.Z = HomePosition.Z;
}

void AAnimeLifeNPC::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority()) return;
    using AnimeLifeRules::ResidentActivity;
    const AAnimeLifeWorldState* State = GetWorld()->GetGameState<AAnimeLifeWorldState>();
    const float Hour = State ? State->TimeOfDay : 12.f;
    const ResidentActivity Activity = AnimeLifeRules::ActivityForHour(LifestyleIndex, Hour);

    if (ActiveSchedule != static_cast<int32>(Activity))
    {
        ActiveSchedule = static_cast<int32>(Activity);
        bSleeping = false;
        switch (Activity)
        {
        case ResidentActivity::Sleeping: CurrentActivity = TEXT("Heading home"); break;
        case ResidentActivity::Morning: CurrentActivity = TEXT("Morning routine"); break;
        case ResidentActivity::Work: CurrentActivity = TEXT("Working"); break;
        case ResidentActivity::Leisure: CurrentActivity = TEXT("Free time"); break;
        case ResidentActivity::Social: CurrentActivity = TEXT("Socializing"); break;
        }
        WaitRemaining = 0.f;
        ChooseDestination();
    }
    if (bSleeping) return;
    if (WaitRemaining > 0.f)
    {
        WaitRemaining -= DeltaSeconds;
        return;
    }
    const FVector Offset = Destination - GetActorLocation();
    if (Offset.SizeSquared2D() < FMath::Square(15.f))
    {
        if (Activity == ResidentActivity::Sleeping)
        {
            bSleeping = true;
            CurrentActivity = TEXT("Sleeping");
        }
        else
        {
            WaitRemaining = FMath::FRandRange(2.f, 7.f);
            ChooseDestination();
        }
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
    DOREPLIFETIME(AAnimeLifeNPC, CurrentActivity);
}
