#pragma once

#include <array>
#include <string_view>

namespace regtech {

// Company name prefixes (~100 entries) - replaces Faker's company() output
inline constexpr std::array<std::string_view, 100> COMPANY_PREFIXES = {{
    "Apex", "Atlas", "Avante", "Azure", "Beacon",
    "Blackstone", "BlueCrest", "Bridgewater", "Caledonia", "Cantillon",
    "Capital", "Cascade", "Centaurus", "Cipher", "Citadel",
    "Clearview", "Cobalt", "Continental", "Crestline", "Crimson",
    "Crown", "Cypress", "Delphi", "Diamond", "Drake",
    "Eagle", "Eclipse", "Emerald", "Endeavor", "Epoch",
    "Eureka", "Evergreen", "Falcon", "Fidelity", "Fortress",
    "Frontier", "Galaxy", "Gemini", "Genesis", "Global",
    "Golden", "Granite", "Guardian", "Harbor", "Hawk",
    "Heritage", "Horizon", "Imperial", "Infinity", "Insight",
    "Iron", "Jade", "Jupiter", "Keystone", "Kinetic",
    "Landmark", "Legacy", "Liberty", "Lighthouse", "Lion",
    "Lunar", "Magnus", "Maple", "Maritime", "Meridian",
    "Metro", "Monarch", "Neptune", "Nexus", "Noble",
    "Nova", "Oak", "Omega", "Onyx", "Oracle",
    "Pacific", "Paladin", "Pantheon", "Peak", "Phoenix",
    "Pine", "Pioneer", "Platinum", "Polaris", "Prism",
    "Quantum", "Raven", "Redwood", "Regent", "Sapphire",
    "Sentinel", "Sierra", "Silver", "Solaris", "Sovereign",
    "Spectrum", "Sterling", "Summit", "Titan", "Vanguard",
}};

inline constexpr std::array<std::string_view, 20> COMPANY_SUFFIXES = {{
    "Partners", "Capital", "Investments", "Securities", "Holdings",
    "Asset Management", "Financial", "Group", "Advisors", "Fund",
    "Ventures", "Trust", "Wealth", "Markets", "Trading",
    "Solutions", "Research", "Analytics", "Strategies", "Associates",
}};

inline constexpr std::array<std::string_view, 5> ENTITY_TYPES = {{
    "Corp", "Inc", "PLC", "AG", "SA",
}};

} // namespace regtech
