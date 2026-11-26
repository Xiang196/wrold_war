#ifndef WROLDWAR_GAMESTATE_H
#define WROLDWAR_GAMESTATE_H

#include "GameMap.h"
#include "Player.h"
#include "Types.h"

#include <array>
#include <string>

namespace wroldwar {

class GameState {
 public:
  GameState();

  [[nodiscard]] GameMap& getMap();
  [[nodiscard]] const GameMap& getMap() const;

  [[nodiscard]] Player& getPlayer(PlayerId id);
  [[nodiscard]] const Player& getPlayer(PlayerId id) const;

  [[nodiscard]] PlayerId getWinner() const;
  [[nodiscard]] bool isGameOver() const;

  [[nodiscard]] int getArmyLimit(PlayerId player) const;
  [[nodiscard]] int getTotalArmies(PlayerId player) const;
  [[nodiscard]] int getTerritoryCount(PlayerId player) const;

  [[nodiscard]] bool canFound(int territoryId, PlayerId player) const;
  [[nodiscard]] bool found(int territoryId, PlayerId player);

  [[nodiscard]] bool canHelpFound(int territoryId, PlayerId helper) const;
  [[nodiscard]] bool helpFound(int territoryId, PlayerId helper);

  [[nodiscard]] bool canMove(int fromId, int toId, PlayerId player, int count) const;
  [[nodiscard]] bool moveArmies(int fromId, int toId, PlayerId player, int count);

  [[nodiscard]] bool canAttack(int territoryId, PlayerId attacker, int count) const;
  [[nodiscard]] bool attack(int territoryId, PlayerId attacker, int count);

  [[nodiscard]] bool canOccupy(int territoryId, PlayerId player) const;
  [[nodiscard]] bool occupy(int territoryId, PlayerId player);

  [[nodiscard]] bool canRecruit(int territoryId, PlayerId player) const;
  [[nodiscard]] bool recruit(int territoryId, PlayerId player);

  [[nodiscard]] bool canIndustrialize(int territoryId, PlayerId player) const;
  [[nodiscard]] bool industrialize(int territoryId, PlayerId player);

  [[nodiscard]] bool validate(std::string& reason) const;
  void reset();

 private:
  [[nodiscard]] bool isValidTerritoryId(int id) const;
  bool checkVictory();

  GameMap map_;
  std::array<Player, PlayerCount> players_;
  PlayerId winner_ = PlayerId::Nobody;
};

} // namespace wroldwar

#endif // WROLDWAR_GAMESTATE_H
