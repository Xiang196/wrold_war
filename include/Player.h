#ifndef WROLDWAR_PLAYER_H
#define WROLDWAR_PLAYER_H

#include "Types.h"

namespace wroldwar {

class Player {
 public:
  Player() = default;
  explicit Player(PlayerId id);

  [[nodiscard]] PlayerId getId() const;
  [[nodiscard]] bool isFounded() const;
  void setFounded(bool founded);

  [[nodiscard]] int getIndustryLevel() const;
  [[nodiscard]] int getArmyLimit() const;
  [[nodiscard]] bool canIndustrialize() const;
  [[nodiscard]] bool increaseIndustryLevel();

 private:
  PlayerId id_ = PlayerId::Nobody;
  bool founded_ = false;
  int industryLevel_ = 0;
};

} // namespace wroldwar

#endif // WROLDWAR_PLAYER_H
