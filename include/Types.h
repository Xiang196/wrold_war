#ifndef WROLDWAR_TYPES_H
#define WROLDWAR_TYPES_H

#include <cstdint>

namespace wroldwar {

enum class TerritoryType : std::uint8_t {
  Mainland,
  Island,
  Ocean,
};

enum class TerritoryId : std::uint8_t {
  France = 0,
  Germany = 1,
  India = 2,
  Japan = 3,
  Australia = 4,
  Ocean = 5,
};

enum class PlayerId : std::int8_t {
  Nobody = -1,
  One = 0,
  Two = 1,
};

inline constexpr int PlayerCount = 2;
inline constexpr int CountryCount = 5;
inline constexpr int TerritoryCount = 6;
inline constexpr int MainlandCount = 3;
inline constexpr int IslandCount = 2;
inline constexpr int OceanCount = 1;
inline constexpr int MaxIndustryLevel = 3;
inline constexpr int BaseArmyLimit = 1;
inline constexpr int StartingArmyCount = 1;

constexpr int toTerritoryIndex(TerritoryId id) { return static_cast<int>(id); }

constexpr int toPlayerIndex(PlayerId id) { return static_cast<int>(id); }

constexpr bool isPlayer(PlayerId id) { return id == PlayerId::One || id == PlayerId::Two; }

constexpr PlayerId opponentOf(PlayerId id) {
  if (id == PlayerId::One) {
    return PlayerId::Two;
  }
  if (id == PlayerId::Two) {
    return PlayerId::One;
  }
  return PlayerId::Nobody;
}

}  // namespace wroldwar

#endif  // WROLDWAR_TYPES_H
