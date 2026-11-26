#include "Action.h"

#include "GameMap.h"
#include "GameState.h"
#include "Types.h"

#include <algorithm>
#include <string>
#include <vector>

namespace wroldwar {

namespace {

constexpr int InitialActionCapacity = 64;

void appendFoundActions(const GameState& state, PlayerId player, int territoryCount,
                        std::vector<Action>& actions) {
  for (int id = 0; id < territoryCount; ++id) {
    if (state.canFound(id, player)) {
      actions.push_back(Action::found(id));
    }
  }
}

void appendHelpFoundActions(const GameState& state, PlayerId player, int territoryCount,
                            std::vector<Action>& actions) {
  for (int id = 0; id < territoryCount; ++id) {
    if (state.canHelpFound(id, player)) {
      actions.push_back(Action::helpFound(id));
    }
  }
}

void appendOccupyActions(const GameState& state, PlayerId player, int territoryCount,
                         std::vector<Action>& actions) {
  for (int id = 0; id < territoryCount; ++id) {
    if (state.canOccupy(id, player)) {
      actions.push_back(Action::occupy(id));
    }
  }
}

void appendAttackActions(const GameState& state, const GameMap& map, PlayerId player,
                         int territoryCount, std::vector<Action>& actions) {
  for (int id = 0; id < territoryCount; ++id) {
    const Territory& territory = map.getTerritory(id);
    const int ownArmies = territory.getArmyCount(player);
    const int enemyArmies = territory.getArmyCount(opponentOf(player));
    const int maxCount = std::min(ownArmies, enemyArmies);
    for (int count = 1; count <= maxCount; ++count) {
      if (state.canAttack(id, player, count)) {
        actions.push_back(Action::attack(id, count));
      }
    }
  }
}

void appendMoveActions(const GameState& state, const GameMap& map, PlayerId player,
                       int territoryCount, std::vector<Action>& actions) {
  for (int fromId = 0; fromId < territoryCount; ++fromId) {
    const int ownArmies = map.getTerritory(fromId).getArmyCount(player);
    if (ownArmies <= 0) {
      continue;
    }
    for (const int toId : map.getNeighborIds(fromId)) {
      for (int count = 1; count <= ownArmies; ++count) {
        if (state.canMove(fromId, toId, player, count)) {
          actions.push_back(Action::move(fromId, toId, count));
        }
      }
    }
  }
}

void appendRecruitActions(const GameState& state, PlayerId player, int territoryCount,
                          std::vector<Action>& actions) {
  for (int id = 0; id < territoryCount; ++id) {
    if (state.canRecruit(id, player)) {
      actions.push_back(Action::recruit(id));
    }
  }
}

void appendIndustrializeActions(const GameState& state, PlayerId player, int territoryCount,
                                std::vector<Action>& actions) {
  for (int id = 0; id < territoryCount; ++id) {
    if (state.canIndustrialize(id, player)) {
      actions.push_back(Action::industrialize(id));
    }
  }
}

} // namespace

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
Action::Action(ActionType type, int territoryId, int targetId, int count)
    : type_(type), territoryId_(territoryId), targetId_(targetId), count_(count) {
}

Action Action::found(int territoryId) {
  return {ActionType::Found, territoryId, -1, 0};
}

Action Action::helpFound(int territoryId) {
  return {ActionType::HelpFound, territoryId, -1, 0};
}

Action Action::move(int fromId, int toId, int count) {
  return {ActionType::Move, fromId, toId, count};
}

Action Action::attack(int territoryId, int count) {
  return {ActionType::Attack, territoryId, -1, count};
}

Action Action::occupy(int territoryId) {
  return {ActionType::Occupy, territoryId, -1, 0};
}

Action Action::recruit(int territoryId) {
  return {ActionType::Recruit, territoryId, -1, 0};
}

Action Action::industrialize(int territoryId) {
  return {ActionType::Industrialize, territoryId, -1, 0};
}

ActionType Action::getType() const { return type_; }

int Action::getTerritoryId() const { return territoryId_; }

int Action::getTargetId() const { return targetId_; }

int Action::getCount() const { return count_; }

bool Action::operator==(const Action& other) const {
  return type_ == other.type_ && territoryId_ == other.territoryId_ &&
         targetId_ == other.targetId_ && count_ == other.count_;
}

std::string_view actionTypeName(ActionType type) {
  switch (type) {
    case ActionType::Found:
      return "FOUND";
    case ActionType::HelpFound:
      return "HELPFOUND";
    case ActionType::Move:
      return "MOVE";
    case ActionType::Attack:
      return "ATTACK";
    case ActionType::Occupy:
      return "OCCUPY";
    case ActionType::Recruit:
      return "RECRUIT";
    case ActionType::Industrialize:
      return "IR";
  }
  return "UNKNOWN";
}

std::vector<Action> collectActions(const GameState& state, PlayerId player) {
  std::vector<Action> actions;
  actions.reserve(InitialActionCapacity);

  const GameMap& map = state.getMap();
  const int territoryCount = map.getTerritoryCount();

  appendFoundActions(state, player, territoryCount, actions);
  appendHelpFoundActions(state, player, territoryCount, actions);
  appendOccupyActions(state, player, territoryCount, actions);
  appendAttackActions(state, map, player, territoryCount, actions);
  appendMoveActions(state, map, player, territoryCount, actions);
  appendRecruitActions(state, player, territoryCount, actions);
  appendIndustrializeActions(state, player, territoryCount, actions);

  return actions;
}

bool applyAction(GameState& state, PlayerId player, const Action& action) {
  switch (action.getType()) {
    case ActionType::Found:
      return state.found(action.getTerritoryId(), player);
    case ActionType::HelpFound:
      return state.helpFound(action.getTerritoryId(), player);
    case ActionType::Move:
      return state.moveArmies(action.getTerritoryId(), action.getTargetId(), player,
                              action.getCount());
    case ActionType::Attack:
      return state.attack(action.getTerritoryId(), player, action.getCount());
    case ActionType::Occupy:
      return state.occupy(action.getTerritoryId(), player);
    case ActionType::Recruit:
      return state.recruit(action.getTerritoryId(), player);
    case ActionType::Industrialize:
      return state.industrialize(action.getTerritoryId(), player);
  }
  return false;
}

std::string describeAction(const Action& action, const GameMap& map) {
  const std::string code = map.getTerritory(action.getTerritoryId()).getCode();
  switch (action.getType()) {
    case ActionType::Found:
      return "FOUND " + code;
    case ActionType::HelpFound:
      return "HELPFOUND " + code;
    case ActionType::Move: {
      const std::string target = map.getTerritory(action.getTargetId()).getCode();
      return "MOVE " + code + " -> " + target + " " + std::to_string(action.getCount());
    }
    case ActionType::Attack:
      return "ATTACK " + code + " " + std::to_string(action.getCount());
    case ActionType::Occupy:
      return "OCCUPY " + code;
    case ActionType::Recruit:
      return "RECRUIT " + code;
    case ActionType::Industrialize:
      return "IR " + code;
  }
  return "UNKNOWN";
}

} // namespace wroldwar
