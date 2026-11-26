#ifndef WROLDWAR_CONTROLLER_H
#define WROLDWAR_CONTROLLER_H

#include "Action.h"
#include "Console.h"
#include "GameState.h"
#include "Rps.h"

#include <optional>
#include <random>
#include <vector>

namespace wroldwar {

class PlayerController {
 public:
  PlayerController() = default;
  PlayerController(const PlayerController&) = delete;
  PlayerController& operator=(const PlayerController&) = delete;
  PlayerController(PlayerController&&) = delete;
  PlayerController& operator=(PlayerController&&) = delete;
  virtual ~PlayerController() = default;

  [[nodiscard]] virtual bool isHuman() const = 0;
  [[nodiscard]] virtual RpsChoice chooseRps(const GameState& state, PlayerId player) = 0;
  [[nodiscard]] virtual std::optional<Action> chooseAction(
      const GameState& state, PlayerId player, const std::vector<Action>& actions) = 0;
};

class HumanController final : public PlayerController {
 public:
  explicit HumanController(Console& console);

  [[nodiscard]] bool isHuman() const override;
  [[nodiscard]] RpsChoice chooseRps(const GameState& state, PlayerId player) override;
  [[nodiscard]] std::optional<Action> chooseAction(const GameState& state, PlayerId player,
                                                   const std::vector<Action>& actions) override;

 private:
  Console* console_;
};

class AiController final : public PlayerController {
 public:
  explicit AiController(std::mt19937& rng);

  [[nodiscard]] bool isHuman() const override;
  [[nodiscard]] RpsChoice chooseRps(const GameState& state, PlayerId player) override;
  [[nodiscard]] std::optional<Action> chooseAction(const GameState& state, PlayerId player,
                                                   const std::vector<Action>& actions) override;

 private:
  std::mt19937* rng_;
};

} // namespace wroldwar

#endif // WROLDWAR_CONTROLLER_H
