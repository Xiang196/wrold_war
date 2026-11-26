#ifndef WROLDWAR_RPS_H
#define WROLDWAR_RPS_H

#include "Types.h"

#include <cstdint>
#include <string_view>

namespace wroldwar {

enum class RpsChoice : std::uint8_t {
  Rock,
  Scissors,
  Paper
};

[[nodiscard]] std::string_view rpsName(RpsChoice choice);
[[nodiscard]] PlayerId rpsWinner(RpsChoice first, RpsChoice second);

} // namespace wroldwar

#endif // WROLDWAR_RPS_H
