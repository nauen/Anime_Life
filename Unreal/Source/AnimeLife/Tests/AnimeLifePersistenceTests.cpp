#if WITH_DEV_AUTOMATION_TESTS

#include "AnimeLifeSaveGame.h"
#include "AnimeLifeWorldSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

// Use Unreal's actual SaveGame serializer, but operate only on memory so
// developer and player profiles are not created, replaced or deleted.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAnimeLifeProfileRoundTrip,
    "AnimeLife.Persistence.PlayerProfileRoundTrip",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FAnimeLifeProfileRoundTrip::RunTest(const FString& Parameters)
{
    UAnimeLifeSaveGame* Profile = NewObject<UAnimeLifeSaveGame>();
    Profile->Coins = 245;
    Profile->Energy = 60;
    Profile->bOwnsHome = true;
    Profile->bOwnsCafe = false;
    FAnimeLifeRelationship& Mika = Profile->Relationships.AddDefaulted_GetRef();
    Mika.ResidentId = FName(TEXT("island.mika"));
    Mika.Affinity = 56;
    FAnimeLifeRelationship& Ren = Profile->Relationships.AddDefaulted_GetRef();
    Ren.ResidentId = FName(TEXT("island.ren"));
    Ren.Affinity = 18;

    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Profile serializes"), UGameplayStatics::SaveGameToMemory(Profile, Bytes))) return false;
    const UAnimeLifeSaveGame* Loaded = Cast<UAnimeLifeSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestNotNull(TEXT("Profile deserializes as its original class"), Loaded)) return false;

    TestEqual(TEXT("Schema"), Loaded->SchemaVersion, 3);
    TestEqual(TEXT("Coins"), Loaded->Coins, 245);
    TestEqual(TEXT("Energy"), Loaded->Energy, 60);
    TestTrue(TEXT("Home ownership"), Loaded->bOwnsHome);
    TestFalse(TEXT("Cafe ownership"), Loaded->bOwnsCafe);
    if (!TestEqual(TEXT("Two contacts restored"), Loaded->Relationships.Num(), 2)) return false;
    TestEqual(TEXT("Mika ID"), Loaded->Relationships[0].ResidentId, FName(TEXT("island.mika")));
    TestEqual(TEXT("Mika rapport"), Loaded->Relationships[0].Affinity, 56);
    TestEqual(TEXT("Ren ID"), Loaded->Relationships[1].ResidentId, FName(TEXT("island.ren")));
    TestEqual(TEXT("Ren rapport"), Loaded->Relationships[1].Affinity, 18);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAnimeLifeCalendarRoundTrip,
    "AnimeLife.Persistence.WorldCalendarRoundTrip",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FAnimeLifeCalendarRoundTrip::RunTest(const FString& Parameters)
{
    UAnimeLifeWorldSaveGame* World = NewObject<UAnimeLifeWorldSaveGame>();
    World->DayNumber = 57;
    World->TimeOfDay = 18.5f;

    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("World serializes"), UGameplayStatics::SaveGameToMemory(World, Bytes))) return false;
    const UAnimeLifeWorldSaveGame* Loaded = Cast<UAnimeLifeWorldSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestNotNull(TEXT("World deserializes as its original class"), Loaded)) return false;
    TestEqual(TEXT("World schema"), Loaded->SchemaVersion, 1);
    TestEqual(TEXT("World day"), Loaded->DayNumber, 57);
    TestEqual(TEXT("World hour"), Loaded->TimeOfDay, 18.5f);
    return true;
}

#endif
