#include "Console.h"
#include "Controller.h"
#include "GameEngine.h"
#include "Types.h"

#include <charconv>
#include <cstdint>
#include <iostream>
#include <memory>
#include <random>
#include <string_view>
#include <system_error>
#include <utility>

namespace {

using wroldwar::AiController;
using wroldwar::Console;
using wroldwar::GameEngine;
using wroldwar::HumanController;
using wroldwar::PlayerController;
using wroldwar::PlayerId;

enum class Mode : std::uint8_t {
  Pvp,
  PvAi,
  AiVsAi,
};

constexpr int DefaultMaxActions = 300;

std::string_view modeName(Mode mode) {
  switch (mode) {
  case Mode::Pvp:
    return "pvp";
  case Mode::PvAi:
    return "pvai";
  case Mode::AiVsAi:
    return "aivai";
  }
  return "unknown";
}

bool parseMode(std::string_view text, Mode &mode) {
  if (text == "pvp") {
    mode = Mode::Pvp;
    return true;
  }
  if (text == "pvai") {
    mode = Mode::PvAi;
    return true;
  }
  if (text == "aivai") {
    mode = Mode::AiVsAi;
    return true;
  }
  return false;
}

template <typename T> bool parseNumber(std::string_view text, T &value) {
  if (text.empty()) {
    return false;
  }
  const char *begin = text.data();
  const char *end = begin + text.size();
  const auto result = std::from_chars(begin, end, value);
  return result.ec == std::errc() && result.ptr == end;
}

void printUsage(std::ostream &output) {
  output << "Usage: wroldwar [options]\n"
         << "  --mode pvp|pvai|aivai  Game mode (default: pvp)\n"
         << "  --human 1|2            Human side in pvai mode (default: 1)\n"
         << "  --debug                Verbose state, validation, and RPS output\n"
         << "  --seed N               Random seed (default: random)\n"
         << "  --max-actions N        Draw after N actions (default: 300)\n"
         << "  --help                 Show this help\n";
}

std::uint32_t makeRandomSeed() {
  std::random_device device;
  return device();
}

bool hasHelpOption(int argc, char **argv) {
  for (int index = 1; index < argc; ++index) {
    const std::string_view argument = argv[index];
    if (argument == "--help" || argument == "-h") {
      return true;
    }
  }
  return false;
}

class CliOptions {
 public:
  CliOptions() = default;

  [[nodiscard]] bool parse(int argc, char **argv);
  [[nodiscard]] Mode getMode() const;
  [[nodiscard]] bool isDebug() const;
  [[nodiscard]] int getHumanSide() const;
  [[nodiscard]] int getMaxActions() const;
  [[nodiscard]] std::uint32_t getSeed() const;
  [[nodiscard]] bool isSeedProvided() const;

 private:
  [[nodiscard]] bool parseModeOption(int argc, char **argv, int &index);
  [[nodiscard]] bool parseHumanOption(int argc, char **argv, int &index);
  [[nodiscard]] bool parseSeedOption(int argc, char **argv, int &index);
  [[nodiscard]] bool parseMaxActionsOption(int argc, char **argv, int &index);

  Mode mode_ = Mode::Pvp;
  bool debug_ = false;
  int humanSide_ = 1;
  int maxActions_ = DefaultMaxActions;
  std::uint32_t seedValue_ = 0;
  bool seedProvided_ = false;
};

bool CliOptions::parse(int argc, char **argv) {
  for (int index = 1; index < argc; ++index) {
    const std::string_view argument = argv[index];
    if (argument == "--debug") {
      debug_ = true;
      continue;
    }
    if (argument == "--mode") {
      if (!parseModeOption(argc, argv, index)) {
        return false;
      }
      continue;
    }
    if (argument == "--human") {
      if (!parseHumanOption(argc, argv, index)) {
        return false;
      }
      continue;
    }
    if (argument == "--seed") {
      if (!parseSeedOption(argc, argv, index)) {
        return false;
      }
      continue;
    }
    if (argument == "--max-actions") {
      if (!parseMaxActionsOption(argc, argv, index)) {
        return false;
      }
      continue;
    }
    std::cerr << "Error: unknown option '" << argument << "'.\n";
    return false;
  }
  return true;
}

Mode CliOptions::getMode() const { return mode_; }

bool CliOptions::isDebug() const { return debug_; }

int CliOptions::getHumanSide() const { return humanSide_; }

int CliOptions::getMaxActions() const { return maxActions_; }

std::uint32_t CliOptions::getSeed() const { return seedValue_; }

bool CliOptions::isSeedProvided() const { return seedProvided_; }

bool CliOptions::parseModeOption(int argc, char **argv, int &index) {
  ++index;
  if (index >= argc) {
    std::cerr << "Error: --mode requires pvp, pvai, or aivai.\n";
    return false;
  }
  if (!parseMode(argv[index], mode_)) {
    std::cerr << "Error: --mode requires pvp, pvai, or aivai.\n";
    return false;
  }
  return true;
}

bool CliOptions::parseHumanOption(int argc, char **argv, int &index) {
  ++index;
  if (index >= argc) {
    std::cerr << "Error: --human requires 1 or 2.\n";
    return false;
  }
  if (!parseNumber(argv[index], humanSide_) || (humanSide_ != 1 && humanSide_ != 2)) {
    std::cerr << "Error: --human requires 1 or 2.\n";
    return false;
  }
  return true;
}

bool CliOptions::parseSeedOption(int argc, char **argv, int &index) {
  ++index;
  if (index >= argc) {
    std::cerr << "Error: --seed requires an unsigned integer.\n";
    return false;
  }
  if (!parseNumber(argv[index], seedValue_)) {
    std::cerr << "Error: --seed requires an unsigned integer.\n";
    return false;
  }
  seedProvided_ = true;
  return true;
}

bool CliOptions::parseMaxActionsOption(int argc, char **argv, int &index) {
  ++index;
  if (index >= argc) {
    std::cerr << "Error: --max-actions requires a positive integer.\n";
    return false;
  }
  if (!parseNumber(argv[index], maxActions_) || maxActions_ <= 0) {
    std::cerr << "Error: --max-actions requires a positive integer.\n";
    return false;
  }
  return true;
}

}  // namespace

int main(int argc, char **argv) {
  std::cout << "Wrold War V1.0.0\n";

  if (hasHelpOption(argc, argv)) {
    printUsage(std::cout);
    return 0;
  }

  CliOptions options;
  if (!options.parse(argc, argv)) {
    printUsage(std::cerr);
    return 1;
  }

  const std::uint32_t seed = options.isSeedProvided() ? options.getSeed() : makeRandomSeed();
  std::cout << "Mode: " << modeName(options.getMode()) << '\n';
  std::cout << "Seed: " << seed << '\n';
  if (options.isDebug()) {
    std::cout << "Debug: on\n";
  }

  Console console(std::cin, std::cout, options.isDebug());
  std::mt19937 rng(seed);
  std::unique_ptr<PlayerController> first;
  std::unique_ptr<PlayerController> second;

  if (options.getMode() == Mode::Pvp) {
    first = std::make_unique<HumanController>(console);
    second = std::make_unique<HumanController>(console);
  } else if (options.getMode() == Mode::PvAi) {
    if (options.getHumanSide() == 1) {
      first = std::make_unique<HumanController>(console);
      second = std::make_unique<AiController>(rng);
    } else {
      first = std::make_unique<AiController>(rng);
      second = std::make_unique<HumanController>(console);
    }
  } else {
    first = std::make_unique<AiController>(rng);
    second = std::make_unique<AiController>(rng);
  }

  GameEngine engine(std::move(first), std::move(second), console, options.getMaxActions());
  const PlayerId winner = engine.run();
  static_cast<void>(winner);
  return 0;
}
