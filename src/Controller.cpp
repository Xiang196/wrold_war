#include "Controller.h"

#include "Action.h"
#include "GameMap.h"
#include "GameState.h"
#include "Types.h"

#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

namespace wroldwar {

namespace {

constexpr int FoundScore = 5000;
constexpr int HelpFoundScore = -1000;
constexpr int OccupyScore = 10000;
constexpr int OccupyWinBonus = 10000;
constexpr int AttackBaseScore = 2000;
constexpr int AttackWipeBonus = 1000;
constexpr int AttackEnemyOwnerBonus = 500;
constexpr int AttackOwnOwnerBonus = 300;
constexpr int ArmyCountBonus = 10;
constexpr int MoveOceanEnemyScore = 900;
constexpr int MoveOceanScore = 300;
constexpr int MoveOwnEnemyScore = 600;
constexpr int MoveOwnScore = 200;
constexpr int MoveEnemyEnemyScore = 1800;
constexpr int MoveEnemyScore = 1500;
constexpr int MoveNeutralEnemyScore = 900;
constexpr int MoveNeutralScore = 800;
constexpr int RecruitScore = 500;
constexpr int IndustrializeScore = 700;

int scoreOccupy(const GameState& state, PlayerId opponent) {
  int score = OccupyScore;
  if (state.getTerritoryCount(opponent) == 1) {
    score += OccupyWinBonus;
  }
  return score;
}

int scoreAttack(const GameState& state, PlayerId player, const Action& action) {
  const PlayerId opponent = opponentOf(player);
  const Territory& territory = state.getMap().getTerritory(action.getTerritoryId());
  int score = AttackBaseScore;
  if (action.getCount() >= territory.getArmyCount(opponent)) {
    score += AttackWipeBonus;
  }
  if (territory.getOwner() == opponent) {
    score += AttackEnemyOwnerBonus;
  }
  if (territory.getOwner() == player) {
    score += AttackOwnOwnerBonus;
  }
  score += action.getCount() * ArmyCountBonus;
  return score;
}

int scoreMove(const GameState& state, PlayerId player, const Action& action) {
  const PlayerId opponent = opponentOf(player);
  const Territory& target = state.getMap().getTerritory(action.getTargetId());
  const int enemyArmies = target.getArmyCount(opponent);
  int score = 0;

  if (target.isOcean()) {
    score = enemyArmies > 0 ? MoveOceanEnemyScore : MoveOceanScore;
  } else if (target.getOwner() == player) {
    score = enemyArmies > 0 ? MoveOwnEnemyScore : MoveOwnScore;
  } else if (target.getOwner() == opponent) {
    score = enemyArmies > 0 ? MoveEnemyEnemyScore : MoveEnemyScore;
  } else {
    score = enemyArmies > 0 ? MoveNeutralEnemyScore : MoveNeutralScore;
  }

  score += action.getCount() * ArmyCountBonus;
  return score;
}

int scoreAction(const GameState& state, PlayerId player, const Action& action) {
  const PlayerId opponent = opponentOf(player);
  switch (action.getType()) {
    case ActionType::Found:
      return FoundScore;
    case ActionType::HelpFound:
      return HelpFoundScore;
    case ActionType::Occupy:
      return scoreOccupy(state, opponent);
    case ActionType::Attack:
      return scoreAttack(state, player, action);
    case ActionType::Move:
      return scoreMove(state, player, action);
    case ActionType::Recruit:
      return RecruitScore;
    case ActionType::Industrialize:
      return IndustrializeScore;
  }
  return 0;
}

} // namespace

HumanController::HumanController(Console& console) : console_(&console) {
}

bool HumanController::isHuman() const { return true; }

RpsChoice HumanController::chooseRps(const GameState& state, PlayerId player) {
  static_cast<void>(state);
  return console_->promptRps(player);
}

std::optional<Action> HumanController::chooseAction(const GameState& state, PlayerId player,
                                                    const std::vector<Action>& actions) {
  return console_->promptAction(player, actions, state.getMap());
}

AiController::AiController(std::mt19937& rng) : rng_(&rng) {
}

bool AiController::isHuman() const { return false; }

RpsChoice AiController::chooseRps(const GameState& state, PlayerId player) {
  static_cast<void>(state);
  static_cast<void>(player);
  std::uniform_int_distribution<int> distribution(0, 2);
  return static_cast<RpsChoice>(distribution(*rng_));
}

std::optional<Action> AiController::chooseAction(const GameState& state, PlayerId player,
                                                 const std::vector<Action>& actions) {
  if (actions.empty()) {
    throw std::logic_error("No legal actions for AI");
  }

  int bestScore = std::numeric_limits<int>::min();
  std::vector<std::size_t> best;
  for (std::size_t index = 0; index < actions.size(); ++index) {
    const int score = scoreAction(state, player, actions.at(index));
    if (score > bestScore) {
      bestScore = score;
      best.clear();
      best.push_back(index);
    } else if (score == bestScore) {
      best.push_back(index);
    }
  }

  std::uniform_int_distribution<std::size_t> distribution(0, best.size() - 1);
  return actions.at(best.at(distribution(*rng_)));
}

} // namespace wroldwar
