#pragma once
#include <cmath>
#include <limits>

// Pure gameplay rules. Kept free of Unreal types so CI can execute the same
// calculations that the authoritative game server uses.
namespace AnimeLifeRules
{
    constexpr int MaxCoins = 100000000;
    constexpr int MaxEnergy = 100;
    constexpr int HomeCost = 100;
    constexpr int CafeCost = 160;
    constexpr int ShiftEnergy = 20;
    constexpr int MaxAffinity = 100;
    constexpr int MaxRelationships = 256;
    constexpr int AcquaintanceThreshold = 20;
    constexpr int FriendThreshold = 50;
    constexpr int CloseFriendThreshold = 80;
    constexpr double WorkCooldown = 15.0;
    constexpr double ChatCooldown = 20.0;

    constexpr int Clamp(int Value, int Low, int High)
    {
        return Value < Low ? Low : (Value > High ? High : Value);
    }

    enum class Result
    {
        Success, InsufficientEnergy, InsufficientCoins, AlreadyOwned,
        Cooldown, Sleeping, AtMaximum
    };

    enum class RelationshipLevel { Stranger, Acquaintance, Friend, CloseFriend };

    constexpr RelationshipLevel Level(int Affinity)
    {
        return Affinity >= CloseFriendThreshold ? RelationshipLevel::CloseFriend
             : Affinity >= FriendThreshold ? RelationshipLevel::Friend
             : Affinity >= AcquaintanceThreshold ? RelationshipLevel::Acquaintance
             : RelationshipLevel::Stranger;
    }

    constexpr int ShiftPay(bool OwnsCafe) { return OwnsCafe ? 65 : 35; }

    inline Result Work(int& Coins, int& Energy, bool OwnsCafe, double Now, double& LastWork)
    {
        if (Energy < ShiftEnergy) return Result::InsufficientEnergy;
        if (Now - LastWork < WorkCooldown) return Result::Cooldown;
        if (Coins >= MaxCoins) return Result::AtMaximum;
        // Clamp before adding to avoid overflow even if a legacy save is corrupt.
        Coins = Clamp(Clamp(Coins, 0, MaxCoins) + ShiftPay(OwnsCafe), 0, MaxCoins);
        Energy = Clamp(Energy, 0, MaxEnergy) - ShiftEnergy;
        LastWork = Now;
        return Result::Success;
    }

    inline Result Purchase(int& Coins, bool& Owned, int Cost)
    {
        if (Owned) return Result::AlreadyOwned;
        if (Cost <= 0 || Coins < Cost) return Result::InsufficientCoins;
        Coins -= Cost;
        Owned = true;
        return Result::Success;
    }

    inline Result Chat(int& Affinity, bool Sleeping, int RapportGain, double Now, double& LastChat)
    {
        if (Sleeping) return Result::Sleeping;
        if (Now - LastChat < ChatCooldown) return Result::Cooldown;
        if (Affinity >= MaxAffinity)
        {
            LastChat = Now;
            return Result::AtMaximum;
        }
        Affinity = Clamp(Clamp(Affinity, 0, MaxAffinity) + Clamp(RapportGain, 1, 15), 0, MaxAffinity);
        LastChat = Now;
        return Result::Success;
    }

    // Calendar arithmetic is independent of frame rate and handles large
    // time jumps without overflowing the persisted day counter.
    constexpr int DaysPerSeason = 28;
    enum class Season { Spring, Summer, Autumn, Winter };
    enum class ResidentActivity { Sleeping, Morning, Work, Leisure, Social };

    constexpr Season SeasonForDay(int Day)
    {
        return static_cast<Season>(((Day < 1 ? 1 : Day) - 1) / DaysPerSeason % 4);
    }

    inline void AdvanceClock(int& Day, float& Hour, double DeltaSeconds, double SecondsPerDay)
    {
        if (!std::isfinite(DeltaSeconds) || !std::isfinite(SecondsPerDay) ||
            DeltaSeconds <= 0.0 || SecondsPerDay <= 0.0) return;
        const double Advance = (DeltaSeconds / SecondsPerDay) * 24.0;
        if (!std::isfinite(Advance)) return;
        if (Day < 1) Day = 1;
        if (!std::isfinite(Hour) || Hour < 0.f || Hour >= 24.f) Hour = 0.f;
        const double Total = static_cast<double>(Hour) + Advance;
        if (!std::isfinite(Total)) return;
        const double Days = std::floor(Total / 24.0);
        const int Capacity = (std::numeric_limits<int>::max)() - Day;
        Day += Days >= Capacity ? Capacity : static_cast<int>(Days);
        Hour = static_cast<float>(std::fmod(Total, 24.0));
        // Rounding a value just below midnight to float must not leave Hour=24.
        if (Hour >= 24.f)
        {
            Hour = 0.f;
            if (Day < (std::numeric_limits<int>::max)()) ++Day;
        }
    }

    // Four schedules: artist, student, surfer, gardener. Hours are world time,
    // so every client sees the same activity even without a nearby player.
    constexpr ResidentActivity ActivityForHour(int Lifestyle, float Hour)
    {
        if (Hour >= 22.f || Hour < 7.f) return ResidentActivity::Sleeping;
        const float Starts[] = {9.f, 8.f, 7.f, 7.f};
        const float Ends[] = {14.f, 15.f, 12.f, 13.f};
        const int Index = Clamp(Lifestyle, 0, 3);
        if (Hour < Starts[Index]) return ResidentActivity::Morning;
        if (Hour < Ends[Index]) return ResidentActivity::Work;
        if (Hour < 18.f) return ResidentActivity::Leisure;
        return ResidentActivity::Social;
    }
}
