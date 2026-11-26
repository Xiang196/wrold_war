#include "Console.h"

#include <cstddef>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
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

Action Console::promptAction(PlayerId player, const std::vector<Action>& actions,
                             const GameMap& map) {
  if (actions.empty()) {
    (*output_) << "No legal actions.\n";
    quit_ = true;
    return Action::found(0);
  }

  (*output_) << "Choose action:\n";
  for (std::size_t index = 0; index < actions.size(); ++index) {
    (*output_) << (index + 1) << ") " << describeAction(actions.at(index), map) << '\n';
  }
  (*output_) << "q) quit\n";

  const int number = playerNumber(player);
  while (true) {
    (*output_) << "P" << number << "> ";
    std::string line;
    if (!readLine(line)) {
      return actions.at(0);
    }
    if (isQuitCommand(line)) {
      quit_ = true;
      return actions.at(0);
    }

    std::istringstream stream(line);
    int choice = 0;
    if (stream >> choice) {
      std::string extra;
      if (!(stream >> extra) && choice >= 1 &&
          choice <= static_cast<int>(actions.size())) {
        return actions.at(static_cast<std::size_t>(choice - 1));
      }
    }
    (*output_) << "Invalid action; try again.\n";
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
