#pragma once

enum class UpgradeType
{
    FireRate,
    Damage,
    Multishot,
    MoveSpeed,
    MaxHealth,
    Count
};

inline const char* GetUpgradeName(UpgradeType type)
{
    switch (type)
    {
    case UpgradeType::FireRate: return "Fire Rate";
    case UpgradeType::Damage: return "Damage";
    case UpgradeType::Multishot: return "Multishot";
    case UpgradeType::MoveSpeed: return "Move Speed";
    case UpgradeType::MaxHealth: return "Max Health";
    default: return "";
    }
}

inline const char* GetUpgradeDescription(UpgradeType type)
{
    switch (type)
    {
    case UpgradeType::FireRate: return "Shoot 15% faster";
    case UpgradeType::Damage: return "Bullets deal 25% more damage";
    case UpgradeType::Multishot: return "One more bullet per shot";
    case UpgradeType::MoveSpeed: return "Move 10% faster";
    case UpgradeType::MaxHealth: return "+20 max health and full heal";
    default: return "";
    }
}
