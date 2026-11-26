#ifndef WROLDWAR_GAMEENGINE_H
#define WROLDWAR_GAMEENGINE_H

#include "Console.h"
#include "Controller.h"
#include "GameState.h"

#include <array>
#include <memory>

namespace wroldwar {

class GameEngine {
 public:
  GameEngine(std::unique_ptr<PlayerController> first,
             std::unique_ptr<PlayerController> second, Console& console, int maxActions);

  [[nodiscard]] PlayerId run();

 private:
  [[nodiscard]] bool anyHuman() const;
  [[nodiscard]] bool playTurn();
  [[nodiscard]] PlayerController& controllerFor(PlayerId player);
  [[nodiscard]] PlayerId resolveRps();

  GameState state_;
  std::array<std::unique_ptr<PlayerController>, PlayerCount> controllers_;
  Console* console_;
  int maxActions_;
  int actionCount_ = 0;
};

} // namespace wroldwar

#endif // WROLDWAR_GAMEENGINE_H
