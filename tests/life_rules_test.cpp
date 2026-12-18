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

int main()
{
    TestWork();
    TestPurchases();
    TestRelationships();
    TestLongSimulation();
    std::cout << "PASS: " << Checks << " gameplay assertions (including 10,000 simulation steps)\n";
}
