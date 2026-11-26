#ifndef WROLDWAR_CONSOLE_H
#define WROLDWAR_CONSOLE_H

#include "Action.h"
#include "GameState.h"
#include "Rps.h"

#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace wroldwar {

class Console {
 public:
  Console(std::istream& input, std::ostream& output, bool debug);

  void renderState(const GameState& state) const;

  [[nodiscard]] RpsChoice promptRps(PlayerId player);
  [[nodiscard]] Action promptAction(PlayerId player, const std::vector<Action>& actions,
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
  bool readLine(std::string& line);

  std::istream* input_;
  std::ostream* output_;
  bool debug_;
  bool quit_ = false;
};

} // namespace wroldwar

#endif // WROLDWAR_CONSOLE_H
