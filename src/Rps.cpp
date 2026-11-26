#include "Rps.h"

namespace wroldwar {

std::string_view rpsName(RpsChoice choice) {
  switch (choice) {
    case RpsChoice::Rock:
      return "Rock";
    case RpsChoice::Scissors:
      return "Scissors";
    case RpsChoice::Paper:
      return "Paper";
  }
  return "Unknown";
}

PlayerId rpsWinner(RpsChoice first, RpsChoice second) {
  if (first == second) {
    return PlayerId::Nobody;
  }
  const bool firstWins =
      (first == RpsChoice::Rock && second == RpsChoice::Scissors) ||
      (first == RpsChoice::Scissors && second == RpsChoice::Paper) ||
      (first == RpsChoice::Paper && second == RpsChoice::Rock);
  return firstWins ? PlayerId::One : PlayerId::Two;
}

} // namespace wroldwar
