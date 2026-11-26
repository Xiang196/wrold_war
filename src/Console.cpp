#include "Console.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iomanip>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace wroldwar {

namespace {

constexpr int IdWidth = 4;
constexpr int CodeWidth = 7;
constexpr int NameWidth = 13;
constexpr int TypeWidth = 11;
constexpr int OwnerWidth = 7;
constexpr int ArmyWidth = 4;

std::string_view territoryTypeName(TerritoryType type) {
  switch (type) {
    case TerritoryType::Mainland:
      return "Mainland";
    case TerritoryType::Island:
      return "Island";
    case TerritoryType::Ocean:
      return "Ocean";
  }
  return "Unknown";
}

std::string_view playerLabel(PlayerId player) {
  switch (player) {
    case PlayerId::One:
      return "P1";
    case PlayerId::Two:
      return "P2";
    case PlayerId::Nobody:
      return "None";
  }
  return "None";
}

int playerNumber(PlayerId player) {
  if (player == PlayerId::One) {
    return 1;
  }
  if (player == PlayerId::Two) {
    return 2;
  }
  return 0;
}

bool isQuitCommand(std::string_view line) { return line == "q" || line == "Q"; }

// Keep this list in sync with ActionType; every action must be selectable here.
constexpr std::array<ActionType, 7> ActionMenuOrder = {
    ActionType::Found,   ActionType::HelpFound, ActionType::Move,
    ActionType::Attack,  ActionType::Occupy,    ActionType::Recruit,
    ActionType::Industrialize,
};

struct ActionOption {
  ActionType type = ActionType::Found;
  int territoryId = -1;
  int targetId = -1;
  std::vector<int> counts;
};

// Only move and attack take an explicit army count.
bool hasCount(ActionType type) {
  return type == ActionType::Move || type == ActionType::Attack;
}

std::string_view actionMenuName(ActionType type) {
  switch (type) {
  case ActionType::Found:
    return "Found";
  case ActionType::HelpFound:
    return "Help found";
  case ActionType::Move:
    return "Move";
  case ActionType::Attack:
    return "Attack";
  case ActionType::Occupy:
    return "Occupy";
  case ActionType::Recruit:
    return "Recruit";
  case ActionType::Industrialize:
    return "Industrialize";
  }
  return "Unknown";
}

std::string_view actionMenuCountNoun(ActionType type) {
  return type == ActionType::Move ? "source" : "target";
}

std::string_view actionTargetTitle(ActionType type) {
  switch (type) {
  case ActionType::Found:
    return "Choose country to found";
  case ActionType::HelpFound:
    return "Choose country to help found";
  case ActionType::Attack:
    return "Choose territory to attack";
  case ActionType::Occupy:
    return "Choose country to occupy";
  case ActionType::Recruit:
    return "Choose country to recruit in";
  case ActionType::Industrialize:
    return "Choose country to industrialize";
  case ActionType::Move:
    break;
  }
  return "Choose territory";
}

std::string territoryLabel(const GameMap& map, int territoryId) {
  const Territory& territory = map.getTerritory(territoryId);
  std::ostringstream output;
  output << territory.getCode() << " " << territory.getName() << " ["
         << playerLabel(territory.getOwner()) << "] "
         << "P1=" << territory.getArmyCount(PlayerId::One)
         << " P2=" << territory.getArmyCount(PlayerId::Two);
  return output.str();
}

bool parseIndex(std::string_view text, int& value) {
  std::istringstream stream{std::string(text)};
  int parsed = 0;
  if (!(stream >> parsed)) {
    return false;
  }
  std::string extra;
  if (stream >> extra) {
    return false;
  }
  value = parsed;
  return true;
}

std::vector<ActionOption> groupActions(const std::vector<Action>& actions) {
  std::vector<ActionOption> groups;
  for (const Action& action : actions) {
    const ActionType type = action.getType();
    const int territoryId = action.getTerritoryId();
    const int targetId = type == ActionType::Move ? action.getTargetId() : -1;
    std::size_t groupIndex = 0;
    while (groupIndex < groups.size()) {
      const ActionOption& group = groups.at(groupIndex);
      if (group.type == type && group.territoryId == territoryId &&
          group.targetId == targetId) {
        break;
      }
      ++groupIndex;
    }
    if (groupIndex == groups.size()) {
      groups.push_back(ActionOption{type, territoryId, targetId, {}});
    }
    if (hasCount(type)) {
      groups.at(groupIndex).counts.push_back(action.getCount());
    }
  }

  for (ActionOption& group : groups) {
    std::sort(group.counts.begin(), group.counts.end());
  }
  return groups;
}

int countOptions(const std::vector<ActionOption>& groups, ActionType type) {
  std::vector<int> territories;
  for (const ActionOption& group : groups) {
    if (group.type != type) {
      continue;
    }
    if (std::find(territories.begin(), territories.end(), group.territoryId) ==
        territories.end()) {
      territories.push_back(group.territoryId);
    }
  }
  return static_cast<int>(territories.size());
}

std::vector<int> uniqueTerritories(const std::vector<ActionOption>& groups, ActionType type) {
  std::vector<int> ids;
  for (const ActionOption& group : groups) {
    if (group.type != type) {
      continue;
    }
    if (std::find(ids.begin(), ids.end(), group.territoryId) == ids.end()) {
      ids.push_back(group.territoryId);
    }
  }
  return ids;
}

std::vector<int> uniqueTargets(const std::vector<ActionOption>& groups, int sourceId) {
  std::vector<int> ids;
  for (const ActionOption& group : groups) {
    if (group.type != ActionType::Move || group.territoryId != sourceId) {
      continue;
    }
    if (std::find(ids.begin(), ids.end(), group.targetId) == ids.end()) {
      ids.push_back(group.targetId);
    }
  }
  return ids;
}

std::vector<int> countsFor(const std::vector<ActionOption>& groups, ActionType type,
                           int territoryId, int targetId) {
  for (const ActionOption& group : groups) {
    if (group.type == type && group.territoryId == territoryId &&
        group.targetId == targetId) {
      return group.counts;
    }
  }
  return {};
}

std::optional<Action> makeSingleAction(ActionType type, int territoryId) {
  switch (type) {
  case ActionType::Found:
    return Action::found(territoryId);
  case ActionType::HelpFound:
    return Action::helpFound(territoryId);
  case ActionType::Occupy:
    return Action::occupy(territoryId);
  case ActionType::Recruit:
    return Action::recruit(territoryId);
  case ActionType::Industrialize:
    return Action::industrialize(territoryId);
  case ActionType::Move:
  case ActionType::Attack:
    break;
  }
  return std::nullopt;
}

} // namespace

Console::Console(std::istream& input, std::ostream& output, bool debug)
    : input_(&input), output_(&output), debug_(debug) {
}

void Console::renderState(const GameState& state) const {
  (*output_) << "\nBoard:\n";
  (*output_) << std::left << std::setw(IdWidth) << "ID" << std::setw(CodeWidth) << "CODE"
          << std::setw(NameWidth) << "NAME" << std::setw(TypeWidth) << "TYPE"
          << std::setw(OwnerWidth) << "OWNER" << std::setw(ArmyWidth) << "P1"
          << std::setw(ArmyWidth) << "P2" << '\n';

  for (int id = 0; id < state.getMap().getTerritoryCount(); ++id) {
    const Territory& territory = state.getMap().getTerritory(id);
    (*output_) << std::left << std::setw(IdWidth) << territory.getId() << std::setw(CodeWidth)
            << territory.getCode() << std::setw(NameWidth) << territory.getName()
            << std::setw(TypeWidth) << territoryTypeName(territory.getType())
            << std::setw(OwnerWidth) << playerLabel(territory.getOwner())
            << std::setw(ArmyWidth) << territory.getArmyCount(PlayerId::One)
            << std::setw(ArmyWidth) << territory.getArmyCount(PlayerId::Two) << '\n';
  }

  for (int index = 0; index < PlayerCount; ++index) {
    const auto playerId = static_cast<PlayerId>(index);
    const Player& player = state.getPlayer(playerId);
    (*output_) << playerLabel(playerId) << " founded=" << (player.isFounded() ? "yes" : "no")
            << " ir=" << player.getIndustryLevel() << " cap=" << player.getArmyLimit()
            << " armies=" << state.getTotalArmies(playerId)
            << " territories=" << state.getTerritoryCount(playerId) << '\n';
  }
  (*output_) << "Winner: " << playerLabel(state.getWinner()) << '\n';
}

RpsChoice Console::promptRps(PlayerId player) {
  const int number = playerNumber(player);
  while (true) {
    (*output_) << "P" << number << " RPS (1=Rock, 2=Scissors, 3=Paper, q=quit): ";
    std::string line;
    if (!readLine(line)) {
      return RpsChoice::Rock;
    }
    if (isQuitCommand(line)) {
      quit_ = true;
      return RpsChoice::Rock;
    }
    if (line == "1") {
      return RpsChoice::Rock;
    }
    if (line == "2") {
      return RpsChoice::Scissors;
    }
    if (line == "3") {
      return RpsChoice::Paper;
    }
    (*output_) << "Invalid RPS choice.\n";
  }
}

std::optional<Action> Console::promptAction(PlayerId player, const std::vector<Action>& actions,
                                            const GameMap& map) {
  if (actions.empty()) {
    (*output_) << "No legal actions.\n";
    return std::nullopt;
  }

  const std::vector<ActionOption> groups = groupActions(actions);
  std::vector<std::pair<ActionType, int>> typeOptions;
  for (const ActionType type : ActionMenuOrder) {
    const int optionCount = countOptions(groups, type);
    if (optionCount > 0) {
      typeOptions.emplace_back(type, optionCount);
    }
  }
  if (typeOptions.empty()) {
    (*output_) << "No selectable action types.\n";
    return std::nullopt;
  }

  while (true) {
    const PromptResult typeResult = promptActionType(player, typeOptions);
    if (typeResult.status == PromptStatus::Quit) {
      return std::nullopt;
    }
    if (typeResult.status == PromptStatus::Back) {
      continue;
    }
    const ActionType type = static_cast<ActionType>(typeResult.value);

    if (type == ActionType::Move) {
      const std::vector<int> sources = uniqueTerritories(groups, type);
      while (true) {
        const PromptResult source = promptTerritory(player, "Choose move source", sources, map);
        if (source.status == PromptStatus::Quit) {
          return std::nullopt;
        }
        if (source.status == PromptStatus::Back) {
          break;
        }
        const std::vector<int> targets = uniqueTargets(groups, source.value);
        while (true) {
          const PromptResult target =
              promptTerritory(player, "Choose move destination", targets, map);
          if (target.status == PromptStatus::Quit) {
            return std::nullopt;
          }
          if (target.status == PromptStatus::Back) {
            break;
          }
          const std::vector<int> counts =
              countsFor(groups, type, source.value, target.value);
          while (true) {
            const PromptResult count = promptCount(player, counts);
            if (count.status == PromptStatus::Quit) {
              return std::nullopt;
            }
            if (count.status == PromptStatus::Back) {
              break;
            }
            return Action::move(source.value, target.value, count.value);
          }
        }
      }
    } else {
      const std::vector<int> targets = uniqueTerritories(groups, type);
      while (true) {
        const PromptResult target =
            promptTerritory(player, actionTargetTitle(type), targets, map);
        if (target.status == PromptStatus::Quit) {
          return std::nullopt;
        }
        if (target.status == PromptStatus::Back) {
          break;
        }
        if (type == ActionType::Attack) {
          const std::vector<int> counts = countsFor(groups, type, target.value, -1);
          while (true) {
            const PromptResult count = promptCount(player, counts);
            if (count.status == PromptStatus::Quit) {
              return std::nullopt;
            }
            if (count.status == PromptStatus::Back) {
              break;
            }
            return Action::attack(target.value, count.value);
          }
        } else {
          const std::optional<Action> action = makeSingleAction(type, target.value);
          if (!action) {
            return std::nullopt;
          }
          return action;
        }
      }
    }
  }
}

Console::PromptResult Console::promptActionType(
    PlayerId player, const std::vector<std::pair<ActionType, int>>& options) {
  (*output_) << "Choose action type:\n";
  for (std::size_t index = 0; index < options.size(); ++index) {
    const auto& option = options.at(index);
    const int count = option.second;
    (*output_) << (index + 1) << ") " << actionMenuName(option.first) << " (" << count << ' '
               << actionMenuCountNoun(option.first) << (count == 1 ? "" : "s") << ")\n";
  }
  (*output_) << "q) quit\n";

  const int number = playerNumber(player);
  while (true) {
    (*output_) << "P" << number << "> ";
    std::string line;
    if (!readLine(line)) {
      return {PromptStatus::Quit, -1};
    }
    if (isQuitCommand(line)) {
      quit_ = true;
      return {PromptStatus::Quit, -1};
    }
    int choice = 0;
    if (parseIndex(line, choice) && choice >= 1 &&
        choice <= static_cast<int>(options.size())) {
      return {PromptStatus::Selected,
              static_cast<int>(options.at(static_cast<std::size_t>(choice - 1)).first)};
    }
    (*output_) << "Invalid choice; try again.\n";
  }
}

Console::PromptResult Console::promptTerritory(PlayerId player, std::string_view title,
                                               const std::vector<int>& territoryIds,
                                               const GameMap& map) {
  (*output_) << title << ":\n";
  for (std::size_t index = 0; index < territoryIds.size(); ++index) {
    (*output_) << (index + 1) << ") " << territoryLabel(map, territoryIds.at(index)) << '\n';
  }
  (*output_) << "b) back\nq) quit\n";

  const int number = playerNumber(player);
  while (true) {
    (*output_) << "P" << number << "> ";
    std::string line;
    if (!readLine(line)) {
      return {PromptStatus::Quit, -1};
    }
    if (isQuitCommand(line)) {
      quit_ = true;
      return {PromptStatus::Quit, -1};
    }
    if (line == "b" || line == "B") {
      return {PromptStatus::Back, -1};
    }
    int choice = 0;
    if (parseIndex(line, choice) && choice >= 1 &&
        choice <= static_cast<int>(territoryIds.size())) {
      return {PromptStatus::Selected,
              territoryIds.at(static_cast<std::size_t>(choice - 1))};
    }
    (*output_) << "Invalid choice; try again.\n";
  }
}

Console::PromptResult Console::promptCount(PlayerId player, const std::vector<int>& counts) {
  if (counts.empty()) {
    return {PromptStatus::Back, -1};
  }

  const int minimum = *std::min_element(counts.begin(), counts.end());
  const int maximum = *std::max_element(counts.begin(), counts.end());
  (*output_) << "Count [" << minimum << ".." << maximum
             << "] (a=all, b=back, q=quit): ";

  const int number = playerNumber(player);
  while (true) {
    std::string line;
    if (!readLine(line)) {
      return {PromptStatus::Quit, -1};
    }
    if (isQuitCommand(line)) {
      quit_ = true;
      return {PromptStatus::Quit, -1};
    }
    if (line == "b" || line == "B") {
      return {PromptStatus::Back, -1};
    }
    if (line == "a" || line == "A" || line == "all") {
      return {PromptStatus::Selected, maximum};
    }
    int value = 0;
    if (parseIndex(line, value) &&
        std::find(counts.begin(), counts.end(), value) != counts.end()) {
      return {PromptStatus::Selected, value};
    }
    (*output_) << "P" << number << "> Invalid count; try again: ";
  }
}

void Console::printRpsRound(PlayerId first, RpsChoice firstChoice, PlayerId second,
                            RpsChoice secondChoice, PlayerId winner) const {
  (*output_) << playerLabel(first) << " " << rpsName(firstChoice) << " vs " << playerLabel(second)
          << " " << rpsName(secondChoice) << " -> ";
  if (winner == PlayerId::Nobody) {
    (*output_) << "tie\n";
  } else {
    (*output_) << playerLabel(winner) << " wins\n";
  }
}

void Console::printAction(PlayerId actor, const Action& action, const GameMap& map) const {
  (*output_) << playerLabel(actor) << " action: " << describeAction(action, map) << '\n';
}

void Console::printMessage(std::string_view message) const { (*output_) << message << '\n'; }

void Console::printDebug(std::string_view message) const {
  if (debug_) {
    (*output_) << "[debug] " << message << '\n';
  }
}

void Console::printResult(PlayerId winner) const {
  if (winner == PlayerId::Nobody) {
    (*output_) << "Draw.\n";
  } else {
    (*output_) << playerLabel(winner) << " wins!\n";
  }
}

bool Console::shouldQuit() const { return quit_; }

bool Console::isDebug() const { return debug_; }

bool Console::readLine(std::string& line) {
  if (!std::getline(*input_, line)) {
    quit_ = true;
    return false;
  }
  return true;
}

} // namespace wroldwar
