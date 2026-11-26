#ifndef WROLDWAR_TERRITORY_H
#define WROLDWAR_TERRITORY_H

#include "Types.h"

#include <array>
#include <string>

namespace wroldwar {

class Territory {
 public:
  Territory(int id, std::string code, std::string name, TerritoryType type);

  [[nodiscard]] int getId() const;
  [[nodiscard]] const std::string& getCode() const;
  [[nodiscard]] const std::string& getName() const;
  [[nodiscard]] TerritoryType getType() const;

  [[nodiscard]] bool isCountry() const;
  [[nodiscard]] bool isOcean() const;

  [[nodiscard]] PlayerId getOwner() const;
  void setOwner(PlayerId owner);

  [[nodiscard]] int getArmyCount(PlayerId player) const;
  [[nodiscard]] int getTotalArmyCount() const;
  [[nodiscard]] bool hasArmy(PlayerId player) const;
  [[nodiscard]] bool hasEnemyArmy(PlayerId player) const;

  void addArmy(PlayerId player, int count);
  [[nodiscard]] bool removeArmy(PlayerId player, int count);

  [[nodiscard]] bool canBeOccupiedBy(PlayerId player) const;

 private:
  int id_;
  std::string code_;
  std::string name_;
  TerritoryType type_;
  PlayerId owner_ = PlayerId::Nobody;
  std::array<int, PlayerCount> armies_{};
};

} // namespace wroldwar

#endif // WROLDWAR_TERRITORY_H
