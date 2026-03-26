#include "fleet.hpp"

#include <iostream>

int main(int argc, char* argv[]) {
  if (argc != 3) {
    std::cerr << "Usage: fleet_allocator <ships_file> <cargo_file>\n";
    return 1;
  }

  try {
    fleet::Fleet fleet;
    fleet.loadShipsFromFile(argv[1]);
    auto cargo_list = fleet.loadCargoFromFile(argv[2]);

    std::cout << "=== Route Capacity Summary ===\n";
    std::cout << fleet.routeCapacityReport() << "\n";

    std::cout << "=== Allocation Decisions ===\n";
    for (const auto& result : fleet.allocate(std::move(cargo_list))) {
      if (result.assigned) {
        std::cout << "[ASSIGNED] " << result.cargo_id << " -> " << result.assigned_ship_id
                  << " | " << result.reason << "\n";
      } else {
        std::cout << "[REJECTED] " << result.cargo_id << " | " << result.reason << "\n";
      }
    }

    std::cout << "\n=== Final Ship Manifests ===\n";
    std::cout << fleet.shipManifestReport();
  } catch (const std::exception& ex) {
    std::cerr << "Error: " << ex.what() << "\n";
    return 1;
  }

  return 0;
}
