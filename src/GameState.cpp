#include "GameState.h"

#include "GameMap.h"
#include "Player.h"
#include "Types.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>

namespace wroldwar {

GameState::GameState()
    : players_{Player(PlayerId::One), Player(PlayerId::Two)} {
}

GameMap& GameState::getMap() { return map_; }

const GameMap& GameState::getMap() const { return map_; }

Player& GameState::getPlayer(PlayerId id) {
  if (!isPlayer(id)) {
    throw std::out_of_range("Player id is invalid");
  }
  return players_.at(static_cast<std::size_t>(toPlayerIndex(id)));
}

const Player& GameState::getPlayer(PlayerId id) const {
  if (!isPlayer(id)) {
    throw std::out_of_range("Player id is invalid");
  }
  return players_.at(static_cast<std::size_t>(toPlayerIndex(id)));
}

PlayerId GameState::getWinner() const { return winner_; }

bool GameState::isGameOver() const { return winner_ != PlayerId::Nobody; }

int GameState::getArmyLimit(PlayerId player) const {
  if (!isPlayer(player)) {
    return 0;
  }
  return getPlayer(player).getArmyLimit();
}

int GameState::getTotalArmies(PlayerId player) const {
  if (!isPlayer(player)) {
    return 0;
  }
  int total = 0;
  for (int id = 0; id < map_.getTerritoryCount(); ++id) {
    total += map_.getTerritory(id).getArmyCount(player);
  }
  return total;
}

int GameState::getTerritoryCount(PlayerId player) const {
  if (!isPlayer(player)) {
    return 0;
  }
  int total = 0;
  for (int id = 0; id < map_.getTerritoryCount(); ++id) {
    if (map_.getTerritory(id).getOwner() == player) {
      ++total;
    }
  }
  return total;
}

bool GameState::isValidTerritoryId(int id) const {
  return id >= 0 && id < map_.getTerritoryCount();
}

bool GameState::canFound(int territoryId, PlayerId player) const {
  if (isGameOver() || !isPlayer(player) || !isValidTerritoryId(territoryId)) {
    return false;
  }
  const Player& current = getPlayer(player);
  if (current.isFounded() || getTotalArmies(player) >= getArmyLimit(player)) {
    return false;
  }
  const Territory& territory = map_.getTerritory(territoryId);
  return territory.isCountry() && territory.getOwner() == PlayerId::Nobody;
}

bool GameState::found(int territoryId, PlayerId player) {
  if (!canFound(territoryId, player)) {
    return false;
  }
  Territory& territory = map_.getTerritory(territoryId);
  territory.setOwner(player);
  territory.addArmy(player, StartingArmyCount);
  getPlayer(player).setFounded(true);
  checkVictory();
  return true;
}

bool GameState::canHelpFound(int territoryId, PlayerId helper) const {
  if (isGameOver() || !isPlayer(helper) || !isValidTerritoryId(territoryId)) {
    return false;
  }
  const PlayerId targetId = opponentOf(helper);
  const Player& helperState = getPlayer(helper);
  const Player& targetState = getPlayer(targetId);
  if (!helperState.isFounded() || targetState.isFounded()) {
    return false;
  }
  if (getTotalArmies(targetId) >= getArmyLimit(targetId)) {
    return false;
  }
  const Territory& territory = map_.getTerritory(territoryId);
  return territory.isCountry() && territory.getOwner() == PlayerId::Nobody;
}

bool GameState::helpFound(int territoryId, PlayerId helper) {
  if (!canHelpFound(territoryId, helper)) {
    return false;
  }
  const PlayerId targetId = opponentOf(helper);
  Territory& territory = map_.getTerritory(territoryId);
  territory.setOwner(targetId);
  territory.addArmy(targetId, StartingArmyCount);
  getPlayer(targetId).setFounded(true);
  checkVictory();
  return true;
}

bool GameState::canMove(int fromId, int toId, PlayerId player, int count) const {
  if (isGameOver() || !isPlayer(player) || count <= 0) {
    return false;
  }
  if (!isValidTerritoryId(fromId) || !isValidTerritoryId(toId)) {
    return false;
  }
  if (fromId == toId || !map_.areAdjacent(fromId, toId)) {
    return false;
  }
  if (!getPlayer(player).isFounded()) {
    return false;
  }
  const Territory& from = map_.getTerritory(fromId);
  return from.getArmyCount(player) >= count;
}

bool GameState::moveArmies(int fromId, int toId, PlayerId player, int count) {
  if (!canMove(fromId, toId, player, count)) {
    return false;
  }
  Territory& from = map_.getTerritory(fromId);
  Territory& target = map_.getTerritory(toId);
  if (!from.removeArmy(player, count)) {
    return false;
  }
  target.addArmy(player, count);
  checkVictory();
  return true;
}

bool GameState::canAttack(int territoryId, PlayerId attacker, int count) const {
  if (isGameOver() || !isPlayer(attacker) || count <= 0 || !isValidTerritoryId(territoryId)) {
    return false;
  }
  if (!getPlayer(attacker).isFounded()) {
    return false;
  }
  const Territory& territory = map_.getTerritory(territoryId);
  return territory.getArmyCount(attacker) >= count &&
         territory.getArmyCount(opponentOf(attacker)) >= count;
}

bool GameState::attack(int territoryId, PlayerId attacker, int count) {
  if (!canAttack(territoryId, attacker, count)) {
    return false;
  }
  Territory& territory = map_.getTerritory(territoryId);
  if (!territory.removeArmy(opponentOf(attacker), count)) {
    return false;
  }
  checkVictory();
  return true;
}

bool GameState::canOccupy(int territoryId, PlayerId player) const {
  if (isGameOver() || !isPlayer(player) || !isValidTerritoryId(territoryId)) {
    return false;
  }
  if (!getPlayer(player).isFounded()) {
    return false;
  }
  return map_.getTerritory(territoryId).canBeOccupiedBy(player);
}

bool GameState::occupy(int territoryId, PlayerId player) {
  if (!canOccupy(territoryId, player)) {
    return false;
  }
  map_.getTerritory(territoryId).setOwner(player);
  checkVictory();
  return true;
}

bool GameState::canRecruit(int territoryId, PlayerId player) const {
  if (isGameOver() || !isPlayer(player) || !isValidTerritoryId(territoryId)) {
    return false;
  }
  const Player& current = getPlayer(player);
  if (!current.isFounded() || getTotalArmies(player) >= getArmyLimit(player)) {
    return false;
  }
  return map_.getTerritory(territoryId).getOwner() == player;
}

bool GameState::recruit(int territoryId, PlayerId player) {
  if (!canRecruit(territoryId, player)) {
    return false;
  }
  map_.getTerritory(territoryId).addArmy(player, StartingArmyCount);
  checkVictory();
  return true;
}

bool GameState::canIndustrialize(int territoryId, PlayerId player) const {
  if (isGameOver() || !isPlayer(player) || !isValidTerritoryId(territoryId)) {
    return false;
  }
  const Player& current = getPlayer(player);
  if (!current.isFounded() || !current.canIndustrialize()) {
    return false;
  }
  return map_.getTerritory(territoryId).getOwner() == player;
}

bool GameState::industrialize(int territoryId, PlayerId player) {
  if (!canIndustrialize(territoryId, player)) {
    return false;
  }
  if (!getPlayer(player).increaseIndustryLevel()) {
    return false;
  }
  map_.getTerritory(territoryId).addArmy(player, StartingArmyCount);
  checkVictory();
  return true;
}

bool GameState::checkVictory() {
  if (winner_ != PlayerId::Nobody) {
    return true;
  }
  const std::array<PlayerId, PlayerCount> players{PlayerId::One, PlayerId::Two};
  const auto *const loser = std::find_if(players.begin(), players.end(), [this](PlayerId player) {
    return getPlayer(player).isFounded() && getTerritoryCount(player) == 0;
  });
  if (loser != players.end()) {
    winner_ = opponentOf(*loser);
    return true;
  }
  return false;
}

bool GameState::validate(std::string& reason) const {
  if (!map_.validate(reason)) {
    return false;
  }
  if (winner_ != PlayerId::Nobody && !isPlayer(winner_)) {
    reason = "Winner id is invalid";
    return false;
  }

  const std::array<PlayerId, PlayerCount> players{PlayerId::One, PlayerId::Two};
  for (const PlayerId player : players) {
    const Player& current = getPlayer(player);
    const int totalArmies = getTotalArmies(player);
    const int armyLimit = getArmyLimit(player);
    const int territories = getTerritoryCount(player);
    if (totalArmies > armyLimit) {
      reason = "Player army total exceeds the army limit";
      return false;
    }
    if (!current.isFounded() && territories > 0) {
      reason = "Player owns territory before founding";
      return false;
    }
    if (current.isFounded() && territories == 0 && winner_ == PlayerId::Nobody) {
      reason = "Founded player has no territory but the game is not over";
      return false;
    }
    if (winner_ == player && territories == 0) {
      reason = "Winner must own at least one territory";
      return false;
    }
  }

  if (winner_ != PlayerId::Nobody) {
    const PlayerId loser = opponentOf(winner_);
    if (!getPlayer(winner_).isFounded() || !getPlayer(loser).isFounded() ||
        getTerritoryCount(loser) != 0) {
      reason = "Winner and loser state is inconsistent";
      return false;
    }
  }
  return true;
}

void GameState::reset() {
  map_ = GameMap();
  players_.at(0) = Player(PlayerId::One);
  players_.at(1) = Player(PlayerId::Two);
  winner_ = PlayerId::Nobody;
}

} // namespace wroldwar
