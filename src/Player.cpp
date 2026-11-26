#include "Player.h"

#include "Types.h"

#include <cassert>

namespace wroldwar {

Player::Player(PlayerId id) : id_(id) { assert(isPlayer(id)); }

PlayerId Player::getId() const { return id_; }

bool Player::isFounded() const { return founded_; }

void Player::setFounded(bool founded) { founded_ = founded; }

int Player::getIndustryLevel() const { return industryLevel_; }

int Player::getArmyLimit() const { return BaseArmyLimit + industryLevel_; }

bool Player::canIndustrialize() const { return industryLevel_ < MaxIndustryLevel; }

bool Player::increaseIndustryLevel() {
  if (!canIndustrialize()) {
    return false;
  }
  ++industryLevel_;
  return true;
}

} // namespace wroldwar
