#ifndef WROLDWAR_CONSOLE_H
#define WROLDWAR_CONSOLE_H

#include "Action.h"
#include "GameState.h"
#include "Rps.h"

#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace wroldwar {

class Console {
 public:
  Console(std::istream& input, std::ostream& output, bool debug);

  void renderState(const GameState& state) const;

  [[nodiscard]] RpsChoice promptRps(PlayerId player);
  [[nodiscard]] std::optional<Action> promptAction(PlayerId player,
                                                   const std::vector<Action>& actions,
                                                   const GameMap& map);

  void printRpsRound(PlayerId first, RpsChoice firstChoice, PlayerId second,
                     RpsChoice secondChoice, PlayerId winner) const;
  void printAction(PlayerId actor, const Action& action, const GameMap& map) const;
  void printMessage(std::string_view message) const;
  void printDebug(std::string_view message) const;
  void printResult(PlayerId winner) const;

  [[nodiscard]] bool shouldQuit() const;
  [[nodiscard]] bool isDebug() const;

 private:
  enum class PromptStatus : std::uint8_t {
    Selected,
    Back,
    Quit,
  };

  struct PromptResult {
    PromptStatus status = PromptStatus::Quit;
    int value = -1;
  };

  [[nodiscard]] PromptResult promptActionType(
      PlayerId player, const std::vector<std::pair<ActionType, int>>& options);
  [[nodiscard]] PromptResult promptTerritory(PlayerId player, std::string_view title,
                                             const std::vector<int>& territoryIds,
                                             const GameMap& map);
  [[nodiscard]] PromptResult promptCount(PlayerId player, const std::vector<int>& counts);

  bool readLine(std::string& line);

  std::istream* input_;
  std::ostream* output_;
  bool debug_;
  bool quit_ = false;
};

} // namespace wroldwar

#endif // WROLDWAR_CONSOLE_H
