#pragma once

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
}
