#include "GameEngine.h"

#include "Action.h"
#include "Rps.h"
#include "Types.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace wroldwar {

namespace {

constexpr int MaxRpsThrows = 1000;

std::string_view playerLabel(PlayerId player) {
  if (player == PlayerId::One) {
    return "P1";
  }
  if (player == PlayerId::Two) {
    return "P2";
  }
  return "None";
}

} // namespace

GameEngine::GameEngine(std::unique_ptr<PlayerController> first,
                       std::unique_ptr<PlayerController> second, Console& console,
                       int maxActions)
    : controllers_{std::move(first), std::move(second)},
      console_(&console),
      maxActions_(maxActions) {
}

PlayerId GameEngine::run() {
  while (!state_.isGameOver() && actionCount_ < maxActions_) {
    if (!playTurn()) {
      break;
    }
  }

  if (console_->shouldQuit()) {
    console_->printMessage("Quit.");
    return PlayerId::Nobody;
  }
  if (state_.isGameOver()) {
    if (anyHuman() && !console_->isDebug()) {
      console_->renderState(state_);
    }
    console_->printResult(state_.getWinner());
    return state_.getWinner();
  }
  console_->printResult(PlayerId::Nobody);
  return PlayerId::Nobody;
}

bool GameEngine::playTurn() {
  if (anyHuman() || console_->isDebug()) {
    console_->printMessage("");
    console_->renderState(state_);
  }

  const PlayerId actor = resolveRps();
  if (console_->shouldQuit() || actor == PlayerId::Nobody) {
    return false;
  }

  const std::vector<Action> actions = collectActions(state_, actor);
  if (actions.empty()) {
    console_->printMessage("No legal actions; draw.");
    return false;
  }
  if (console_->isDebug()) {
    console_->printDebug("Legal actions: " + std::to_string(actions.size()));
  }

  const std::optional<Action> action =
      controllerFor(actor).chooseAction(state_, actor, actions);
  if (console_->shouldQuit() || !action) {
    return false;
  }
  if (!applyAction(state_, actor, *action)) {
    console_->printMessage("Action failed; draw.");
    return false;
  }
  console_->printAction(actor, *action, state_.getMap());
  ++actionCount_;

  if (console_->isDebug()) {
    std::string reason;
    if (!state_.validate(reason)) {
      console_->printMessage("Invalid state: " + reason);
      return false;
    }
    console_->renderState(state_);
  }
  return true;
}

bool GameEngine::anyHuman() const {
  for (const auto& controller : controllers_) {
    if (controller->isHuman()) {
      return true;
    }
  }
  return false;
}

PlayerController& GameEngine::controllerFor(PlayerId player) {
  return *controllers_.at(static_cast<std::size_t>(toPlayerIndex(player)));
}

PlayerId GameEngine::resolveRps() {
  const bool verbose = anyHuman() || console_->isDebug();
  int throws = 0;

  while (throws < MaxRpsThrows) {
    const RpsChoice first = controllers_.at(0)->chooseRps(state_, PlayerId::One);
    if (console_->shouldQuit()) {
      return PlayerId::Nobody;
    }
    const RpsChoice second = controllers_.at(1)->chooseRps(state_, PlayerId::Two);
    if (console_->shouldQuit()) {
      return PlayerId::Nobody;
    }

    const PlayerId winner = rpsWinner(first, second);
    if (verbose) {
      console_->printRpsRound(PlayerId::One, first, PlayerId::Two, second, winner);
    } else if (winner != PlayerId::Nobody) {
      console_->printMessage(std::string("RPS winner: ") + std::string(playerLabel(winner)));
    }

    if (winner != PlayerId::Nobody) {
      return winner;
    }
    ++throws;
    if (verbose) {
      console_->printMessage("Tie; throw again.");
    }
  }

  console_->printMessage("RPS tie limit reached; draw.");
  return PlayerId::Nobody;
}

} // namespace wroldwar
