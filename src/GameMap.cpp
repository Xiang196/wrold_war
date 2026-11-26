#include "GameMap.h"

#include "Types.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace wroldwar {

GameMap::GameMap() : oceanId_(toTerritoryIndex(TerritoryId::Ocean)) {
  territories_.reserve(static_cast<std::size_t>(TerritoryCount));
  territories_.emplace_back(toTerritoryIndex(TerritoryId::France), "FRA", "France", TerritoryType::Mainland);
  territories_.emplace_back(toTerritoryIndex(TerritoryId::Germany), "GER", "Germany", TerritoryType::Mainland);
  territories_.emplace_back(toTerritoryIndex(TerritoryId::India), "IND", "India", TerritoryType::Mainland);
  territories_.emplace_back(toTerritoryIndex(TerritoryId::Japan), "JPN", "Japan", TerritoryType::Island);
  territories_.emplace_back(toTerritoryIndex(TerritoryId::Australia), "AUS", "Australia", TerritoryType::Island);
  territories_.emplace_back(toTerritoryIndex(TerritoryId::Ocean), "OCEAN", "Ocean", TerritoryType::Ocean);

  adjacency_.resize(territories_.size());

  countryIds_ = {
      toTerritoryIndex(TerritoryId::France),    toTerritoryIndex(TerritoryId::Germany),
      toTerritoryIndex(TerritoryId::India),     toTerritoryIndex(TerritoryId::Japan),
      toTerritoryIndex(TerritoryId::Australia),
  };

  addEdge(toTerritoryIndex(TerritoryId::France), toTerritoryIndex(TerritoryId::Germany));
  addEdge(toTerritoryIndex(TerritoryId::France), toTerritoryIndex(TerritoryId::India));
  addEdge(toTerritoryIndex(TerritoryId::Germany), toTerritoryIndex(TerritoryId::India));

  for (const int countryId : countryIds_) {
    addEdge(countryId, oceanId_);
  }
}

int GameMap::getTerritoryCount() const { return static_cast<int>(territories_.size()); }

int GameMap::getCountryCount() const { return static_cast<int>(countryIds_.size()); }

int GameMap::getOceanId() const { return oceanId_; }

Territory &GameMap::getTerritory(int id) {
  if (id < 0 || id >= getTerritoryCount()) {
    throw std::out_of_range("Territory id is out of range");
  }
  return territories_.at(static_cast<std::size_t>(id));
}

const Territory &GameMap::getTerritory(int id) const {
  if (id < 0 || id >= getTerritoryCount()) {
    throw std::out_of_range("Territory id is out of range");
  }
  return territories_.at(static_cast<std::size_t>(id));
}

const std::vector<int> &GameMap::getNeighborIds(int id) const {
  if (id < 0 || id >= getTerritoryCount()) {
    throw std::out_of_range("Territory id is out of range");
  }
  return adjacency_.at(static_cast<std::size_t>(id));
}

bool GameMap::areAdjacent(int firstId, int secondId) const {
  if (firstId < 0 || firstId >= getTerritoryCount() || secondId < 0 || secondId >= getTerritoryCount()) {
    return false;
  }
  const std::vector<int> &neighbors = adjacency_.at(static_cast<std::size_t>(firstId));
  return std::find(neighbors.begin(), neighbors.end(), secondId) != neighbors.end();
}

const std::vector<int> &GameMap::getCountryIds() const { return countryIds_; }

void GameMap::addEdge(int firstId, int secondId) {
  assert(firstId >= 0 && firstId < getTerritoryCount());
  assert(secondId >= 0 && secondId < getTerritoryCount());
  assert(firstId != secondId);
  adjacency_.at(static_cast<std::size_t>(firstId)).push_back(secondId);
  adjacency_.at(static_cast<std::size_t>(secondId)).push_back(firstId);
}

bool GameMap::validate(std::string &reason) const {
  return validateStructure(reason) && validateAdjacency(reason) && validateTopology(reason);
}

bool GameMap::validateStructure(std::string &reason) const {
  return validateShape(reason) && validateTerritories(reason);
}

bool GameMap::validateShape(std::string &reason) const {
  if (territories_.size() != static_cast<std::size_t>(TerritoryCount)) {
    reason = "Map must contain exactly six vertices";
    return false;
  }
  if (adjacency_.size() != territories_.size()) {
    reason = "Adjacency size does not match territory count";
    return false;
  }
  if (countryIds_.size() != static_cast<std::size_t>(CountryCount)) {
    reason = "Map must contain exactly five countries";
    return false;
  }
  if (oceanId_ < 0 || oceanId_ >= getTerritoryCount()) {
    reason = "Ocean id is out of range";
    return false;
  }
  if (getTerritory(oceanId_).getType() != TerritoryType::Ocean) {
    reason = "Ocean id does not refer to an ocean";
    return false;
  }
  return true;
}

bool GameMap::validateTerritories(std::string &reason) const {
  int mainlandCount = 0;
  int islandCount = 0;
  int oceanCount = 0;

  for (int id = 0; id < getTerritoryCount(); ++id) {
    const Territory &territory = getTerritory(id);
    if (territory.getId() != id) {
      reason = "Territory id does not match its index";
      return false;
    }
    switch (territory.getType()) {
    case TerritoryType::Mainland:
      ++mainlandCount;
      break;
    case TerritoryType::Island:
      ++islandCount;
      break;
    case TerritoryType::Ocean:
      ++oceanCount;
      if (territory.getOwner() != PlayerId::Nobody) {
        reason = "Ocean must not have an owner";
        return false;
      }
      break;
    default:
      reason = "Unknown territory type";
      return false;
    }
    if (!territory.isOcean() && std::find(countryIds_.begin(), countryIds_.end(), id) == countryIds_.end()) {
      reason = "Country id is missing from the country list";
      return false;
    }
  }

  if (mainlandCount != MainlandCount || islandCount != IslandCount || oceanCount != OceanCount) {
    reason = "Map must contain three mainland countries, two island countries and one ocean";
    return false;
  }
  return true;
}

bool GameMap::validateAdjacency(std::string &reason) const {
  for (int id = 0; id < getTerritoryCount(); ++id) {
    const std::vector<int> &neighbors = adjacency_.at(static_cast<std::size_t>(id));
    if (std::find(neighbors.begin(), neighbors.end(), id) != neighbors.end()) {
      reason = "Territory must not be adjacent to itself";
      return false;
    }
    for (const int neighborId : neighbors) {
      if (neighborId < 0 || neighborId >= getTerritoryCount()) {
        reason = "Neighbor id is out of range";
        return false;
      }
      if (!areAdjacent(neighborId, id)) {
        reason = "Adjacency must be symmetric";
        return false;
      }
    }
  }
  return true;
}

bool GameMap::validateTopology(std::string &reason) const {
  for (const int countryId : countryIds_) {
    if (countryId < 0 || countryId >= getTerritoryCount()) {
      reason = "Country id is out of range";
      return false;
    }
    const Territory &country = getTerritory(countryId);
    if (country.isOcean()) {
      reason = "Ocean must not appear in the country list";
      return false;
    }
    if (!areAdjacent(countryId, oceanId_)) {
      reason = "Every country must be adjacent to the ocean";
      return false;
    }
  }

  for (const int firstId : countryIds_) {
    for (const int secondId : countryIds_) {
      if (firstId == secondId) {
        continue;
      }
      const Territory &first = getTerritory(firstId);
      const Territory &second = getTerritory(secondId);
      if (first.getType() == TerritoryType::Mainland && second.getType() == TerritoryType::Mainland &&
          !areAdjacent(firstId, secondId)) {
        reason = "Mainland countries must be pairwise adjacent";
        return false;
      }
      if (first.getType() == TerritoryType::Island && !second.isOcean() && areAdjacent(firstId, secondId)) {
        reason = "Island countries must only be adjacent to the ocean";
        return false;
      }
    }
  }
  return true;
}

}  // namespace wroldwar
