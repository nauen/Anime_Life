#include "AnimeLifeRules.h"
#include <iostream>
#include <limits>
#include <cstdlib>

using namespace AnimeLifeRules;

static int Checks = 0;
#define CHECK(Condition) do { \
    ++Checks; \
    if (!(Condition)) { \
        std::cerr << "FAIL line " << __LINE__ << ": " #Condition << '\n'; \
        std::exit(EXIT_FAILURE); \
    } \
} while (false)

void TestWork()
{
    int Coins = 120, Energy = 100;
    double Last = -1000;
    CHECK(Work(Coins, Energy, false, 0, Last) == Result::Success);
    CHECK(Coins == 155 && Energy == 80 && Last == 0);
    CHECK(Work(Coins, Energy, false, 14.999, Last) == Result::Cooldown);
    CHECK(Coins == 155 && Energy == 80 && Last == 0);
    CHECK(Work(Coins, Energy, true, 15, Last) == Result::Success);
    CHECK(Coins == 220 && Energy == 60 && Last == 15);
    Energy = 19;
    CHECK(Work(Coins, Energy, false, 30, Last) == Result::InsufficientEnergy);
    CHECK(Coins == 220 && Energy == 19 && Last == 15);
    Energy = 20;
    Coins = MaxCoins - 2;
    CHECK(Work(Coins, Energy, false, 30, Last) == Result::Success);
    CHECK(Coins == MaxCoins && Energy == 0 && Last == 30);
    Energy = 100;
    CHECK(Work(Coins, Energy, false, 45, Last) == Result::AtMaximum);
    CHECK(Energy == 100 && Last == 30);
    Coins = std::numeric_limits<int>::max();
    CHECK(Work(Coins, Energy, true, 45, Last) == Result::AtMaximum);
    Coins = -100;
    CHECK(Work(Coins, Energy, false, 45, Last) == Result::Success);
    CHECK(Coins == 35 && Energy == 80);
}

void TestPurchases()
{
    int Coins = 120;
    bool Home = false, Cafe = false;
    CHECK(Purchase(Coins, Home, HomeCost) == Result::Success);
    CHECK(Home && Coins == 20);
    CHECK(Purchase(Coins, Home, HomeCost) == Result::AlreadyOwned);
    CHECK(Home && Coins == 20);
    CHECK(Purchase(Coins, Cafe, CafeCost) == Result::InsufficientCoins);
    CHECK(!Cafe && Coins == 20);
    CHECK(Purchase(Coins, Cafe, -200) == Result::InsufficientCoins);
    CHECK(!Cafe && Coins == 20);
    Coins = CafeCost;
    CHECK(Purchase(Coins, Cafe, CafeCost) == Result::Success);
    CHECK(Cafe && Coins == 0);
    CHECK(ShiftPay(Cafe) == 65 && ShiftPay(false) == 35);
}

void TestRelationships()
{
    int Mika = 0, Ren = 0;
    double LastMika = -1000, LastRen = -1000;
    CHECK(Chat(Mika, true, 8, 0, LastMika) == Result::Sleeping);
    CHECK(Mika == 0 && LastMika == -1000);
    CHECK(Chat(Mika, false, 8, 0, LastMika) == Result::Success);
    CHECK(Mika == 8 && LastMika == 0);
    CHECK(Chat(Mika, false, 8, 19.99, LastMika) == Result::Cooldown);
    CHECK(Mika == 8 && LastMika == 0);
    CHECK(Chat(Ren, false, 6, 1, LastRen) == Result::Success);
    CHECK(Ren == 6 && LastRen == 1 && Mika == 8);
    CHECK(Chat(Mika, false, 8, 20, LastMika) == Result::Success);
    CHECK(Chat(Mika, false, 8, 40, LastMika) == Result::Success);
    CHECK(Mika == 24 && Level(Mika) == RelationshipLevel::Acquaintance);
    CHECK(Level(0) == RelationshipLevel::Stranger);
    CHECK(Level(19) == RelationshipLevel::Stranger);
    CHECK(Level(20) == RelationshipLevel::Acquaintance);
    CHECK(Level(49) == RelationshipLevel::Acquaintance);
    CHECK(Level(50) == RelationshipLevel::Friend);
    CHECK(Level(79) == RelationshipLevel::Friend);
    CHECK(Level(80) == RelationshipLevel::CloseFriend);
    CHECK(Level(100) == RelationshipLevel::CloseFriend);
    Mika = 96;
    CHECK(Chat(Mika, false, 1000, 60, LastMika) == Result::Success);
    CHECK(Mika == MaxAffinity);
    CHECK(Chat(Mika, false, 8, 80, LastMika) == Result::AtMaximum);
    CHECK(Mika == MaxAffinity && LastMika == 80);
    CHECK(Chat(Mika, false, 8, 81, LastMika) == Result::Cooldown);
    CHECK(Chat(Ren, false, -1000, 21, LastRen) == Result::Success);
    CHECK(Ren == 7);
}

void TestLongSimulation()
{
    int Coins = 0, Energy = MaxEnergy, Affinity = 0;
    double LastWork = -1000, LastChat = -1000;
    bool Cafe = false;
    for (int Second = 0; Second < 10000; ++Second)
    {
        if (Energy < ShiftEnergy) Energy = MaxEnergy;
        Work(Coins, Energy, Cafe, Second, LastWork);
        if (!Cafe && Coins >= CafeCost) Purchase(Coins, Cafe, CafeCost);
        Chat(Affinity, Second % 100 < 25, 8, Second, LastChat);
        CHECK(Coins >= 0 && Coins <= MaxCoins);
        CHECK(Energy >= 0 && Energy <= MaxEnergy);
        CHECK(Affinity >= 0 && Affinity <= MaxAffinity);
    }
    CHECK(Cafe && Affinity == MaxAffinity && Coins > 10000);
}

void TestCalendar()
{
    int Day = 1;
    float Hour = 8.f;
    AdvanceClock(Day, Hour, 1200, 1200);
    CHECK(Day == 2 && Hour == 8.f);
    AdvanceClock(Day, Hour, 2400, 1200);
    CHECK(Day == 4 && Hour == 8.f);
    Hour = 23.5f;
    AdvanceClock(Day, Hour, 25, 1200);
    CHECK(Day == 5 && Hour == 0.f);
    AdvanceClock(Day, Hour, -1, 1200);
    CHECK(Day == 5 && Hour == 0.f);
    AdvanceClock(Day, Hour, 100, 0);
    CHECK(Day == 5 && Hour == 0.f);
    AdvanceClock(Day, Hour, std::numeric_limits<double>::infinity(), 1200);
    CHECK(Day == 5 && Hour == 0.f);
    CHECK(SeasonForDay(1) == Season::Spring);
    CHECK(SeasonForDay(28) == Season::Spring);
    CHECK(SeasonForDay(29) == Season::Summer);
    CHECK(SeasonForDay(56) == Season::Summer);
    CHECK(SeasonForDay(57) == Season::Autumn);
    CHECK(SeasonForDay(84) == Season::Autumn);
    CHECK(SeasonForDay(85) == Season::Winter);
    CHECK(SeasonForDay(112) == Season::Winter);
    CHECK(SeasonForDay(113) == Season::Spring);
    CHECK(SeasonForDay(-4) == Season::Spring);
    Day = std::numeric_limits<int>::max() - 1;
    Hour = 0.f;
    AdvanceClock(Day, Hour, 2400, 1200);
    CHECK(Day == std::numeric_limits<int>::max() && Hour == 0.f);
    Day = 1;
    Hour = 0.f;
    for (int Step = 0; Step < 24000; ++Step)
    {
        AdvanceClock(Day, Hour, 1, 1200);
        CHECK(Hour >= 0.f && Hour < 24.f);
    }
    const double ElapsedHours = (Day - 1) * 24.0 + Hour;
    CHECK(std::abs(ElapsedHours - 480.0) < 0.1);
}

void TestSchedules()
{
    using A = ResidentActivity;
    for (int Lifestyle = 0; Lifestyle < 4; ++Lifestyle)
    {
        CHECK(ActivityForHour(Lifestyle, 0.f) == A::Sleeping);
        CHECK(ActivityForHour(Lifestyle, 6.99f) == A::Sleeping);
        CHECK(ActivityForHour(Lifestyle, 10.f) == A::Work);
        CHECK(ActivityForHour(Lifestyle, 17.f) == A::Leisure);
        CHECK(ActivityForHour(Lifestyle, 18.f) == A::Social);
        CHECK(ActivityForHour(Lifestyle, 21.99f) == A::Social);
        CHECK(ActivityForHour(Lifestyle, 22.f) == A::Sleeping);
    }
    CHECK(ActivityForHour(0, 7.f) == A::Morning);
    CHECK(ActivityForHour(0, 9.f) == A::Work);
    CHECK(ActivityForHour(0, 14.f) == A::Leisure);
    CHECK(ActivityForHour(1, 7.99f) == A::Morning);
    CHECK(ActivityForHour(1, 8.f) == A::Work);
    CHECK(ActivityForHour(1, 15.f) == A::Leisure);
    CHECK(ActivityForHour(2, 7.f) == A::Work);
    CHECK(ActivityForHour(2, 12.f) == A::Leisure);
    CHECK(ActivityForHour(3, 7.f) == A::Work);
    CHECK(ActivityForHour(3, 13.f) == A::Leisure);
    CHECK(ActivityForHour(-1, 7.f) == A::Morning);
    CHECK(ActivityForHour(99, 7.f) == A::Work);
}

int main()
{
    TestWork();
    TestPurchases();
    TestRelationships();
    TestLongSimulation();
    TestCalendar();
    TestSchedules();
    std::cout << "PASS: " << Checks << " gameplay assertions (including 34,000 simulation and calendar steps)\n";
}
