#ifndef WROLDWAR_ACTION_H
#define WROLDWAR_ACTION_H

#include "Types.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace wroldwar {

class GameMap;
class GameState;

enum class ActionType : std::uint8_t {
  Found,
  HelpFound,
  Move,
  Attack,
  Occupy,
  Recruit,
  Industrialize
};

class Action {
 public:
  static Action found(int territoryId);
  static Action helpFound(int territoryId);
  static Action move(int fromId, int toId, int count);
  static Action attack(int territoryId, int count);
  static Action occupy(int territoryId);
  static Action recruit(int territoryId);
  static Action industrialize(int territoryId);

  [[nodiscard]] ActionType getType() const;
  [[nodiscard]] int getTerritoryId() const;
  [[nodiscard]] int getTargetId() const;
  [[nodiscard]] int getCount() const;
  [[nodiscard]] bool operator==(const Action& other) const;

 private:
  Action(ActionType type, int territoryId, int targetId, int count);

  ActionType type_;
  int territoryId_ = -1;
  int targetId_ = -1;
  int count_ = 0;
};

[[nodiscard]] std::string_view actionTypeName(ActionType type);
[[nodiscard]] std::vector<Action> collectActions(const GameState& state, PlayerId player);
[[nodiscard]] bool applyAction(GameState& state, PlayerId player, const Action& action);
[[nodiscard]] std::string describeAction(const Action& action, const GameMap& map);

} // namespace wroldwar

#endif // WROLDWAR_ACTION_H
