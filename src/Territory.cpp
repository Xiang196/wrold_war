#include "Territory.h"

#include "Types.h"

#include <cassert>
#include <cstddef>
#include <string>
#include <utility>

namespace wroldwar {

Territory::Territory(int id, std::string code, std::string name, TerritoryType type)
    : id_(id), code_(std::move(code)), name_(std::move(name)), type_(type) {
  assert(id >= 0);
}

int Territory::getId() const { return id_; }

const std::string& Territory::getCode() const { return code_; }

const std::string& Territory::getName() const { return name_; }

TerritoryType Territory::getType() const { return type_; }

bool Territory::isCountry() const { return type_ != TerritoryType::Ocean; }

bool Territory::isOcean() const { return type_ == TerritoryType::Ocean; }

PlayerId Territory::getOwner() const { return owner_; }

void Territory::setOwner(PlayerId owner) {
  if (owner != PlayerId::Nobody && !isPlayer(owner)) {
    return;
  }
  if (isOcean() && owner != PlayerId::Nobody) {
    return;
  }
  owner_ = owner;
}

int Territory::getArmyCount(PlayerId player) const {
  if (!isPlayer(player)) {
    return 0;
  }
  return armies_.at(static_cast<std::size_t>(toPlayerIndex(player)));
}

int Territory::getTotalArmyCount() const {
  int total = 0;
  for (const int count : armies_) {
    total += count;
  }
  return total;
}

bool Territory::hasArmy(PlayerId player) const { return getArmyCount(player) > 0; }

bool Territory::hasEnemyArmy(PlayerId player) const {
  if (!isPlayer(player)) {
    return false;
  }
  return getArmyCount(opponentOf(player)) > 0;
}

void Territory::addArmy(PlayerId player, int count) {
  if (!isPlayer(player) || count <= 0) {
    return;
  }
  armies_.at(static_cast<std::size_t>(toPlayerIndex(player))) += count;
}

bool Territory::removeArmy(PlayerId player, int count) {
  if (!isPlayer(player) || count <= 0) {
    return false;
  }
  const auto index = static_cast<std::size_t>(toPlayerIndex(player));
  if (armies_.at(index) < count) {
    return false;
  }
  armies_.at(index) -= count;
  return true;
}

bool Territory::canBeOccupiedBy(PlayerId player) const {
  if (!isPlayer(player) || !isCountry()) {
    return false;
  }
  return owner_ != player && getArmyCount(player) > 0 && getArmyCount(opponentOf(player)) == 0;
}

} // namespace wroldwar
