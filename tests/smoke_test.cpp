#include "fleet.hpp"

#include <cassert>
#include <iostream>

int main() {
  fleet::Fleet fleet;
  fleet.loadShipsFromFile("data/ships_demo.txt");
  auto cargo_list = fleet.loadCargoFromFile("data/cargo_demo.txt");
  auto results = fleet.allocate(std::move(cargo_list));

  assert(!results.empty());
  bool found_assignment = false;
  for (const auto& result : results) {
    if (result.assigned) {
      found_assignment = true;
      break;
    }
  }
  assert(found_assignment);
  std::cout << "Smoke test passed.\n";
  return 0;
}
