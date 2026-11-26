#ifndef WROLDWAR_GAMEMAP_H
#define WROLDWAR_GAMEMAP_H

#include "Territory.h"

#include <string>
#include <vector>

namespace wroldwar {

class GameMap {
 public:
  GameMap();

  [[nodiscard]] int getTerritoryCount() const;
  [[nodiscard]] int getCountryCount() const;
  [[nodiscard]] int getOceanId() const;

  [[nodiscard]] Territory& getTerritory(int id);
  [[nodiscard]] const Territory& getTerritory(int id) const;

  [[nodiscard]] const std::vector<int>& getNeighborIds(int id) const;
  [[nodiscard]] bool areAdjacent(int firstId, int secondId) const;

  [[nodiscard]] const std::vector<int>& getCountryIds() const;

  [[nodiscard]] bool validate(std::string& reason) const;

 private:
  void addEdge(int firstId, int secondId);

  [[nodiscard]] bool validateStructure(std::string& reason) const;
  [[nodiscard]] bool validateShape(std::string& reason) const;
  [[nodiscard]] bool validateTerritories(std::string& reason) const;
  [[nodiscard]] bool validateAdjacency(std::string& reason) const;
  [[nodiscard]] bool validateTopology(std::string& reason) const;

  std::vector<Territory> territories_;
  std::vector<std::vector<int>> adjacency_;
  std::vector<int> countryIds_;
  int oceanId_ = -1;
};

} // namespace wroldwar

#endif // WROLDWAR_GAMEMAP_H
