#pragma once

#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace fleet {

class Cargo;

class Ship {
 public:
  Ship(std::string id,
       std::string type_name,
       std::string source,
       std::string destination,
       std::uint64_t total_capacity);
  virtual ~Ship() = default;

  const std::string& id() const noexcept { return id_; }
  const std::string& typeName() const noexcept { return type_name_; }
  const std::string& source() const noexcept { return source_; }
  const std::string& destination() const noexcept { return destination_; }
  std::uint64_t totalCapacity() const noexcept { return total_capacity_; }
  std::uint64_t usedCapacity() const noexcept { return used_capacity_; }
  std::uint64_t remainingCapacity() const noexcept { return total_capacity_ - used_capacity_; }

  virtual bool canLoad(const Cargo& cargo) const = 0;
  virtual bool load(const Cargo& cargo) = 0;
  virtual std::string summary() const = 0;

 protected:
  bool matchesRoute(const Cargo& cargo) const;
  bool hasCapacityFor(const Cargo& cargo) const;
  void consumeCapacity(std::uint64_t amount);

 private:
  std::string id_;
  std::string type_name_;
  std::string source_;
  std::string destination_;

 protected:
  std::uint64_t total_capacity_;
  std::uint64_t used_capacity_;
};

class ContainerShip final : public Ship {
 public:
  ContainerShip(std::string id,
                std::string source,
                std::string destination,
                std::uint64_t total_capacity,
                std::uint32_t slots,
                std::set<std::string> hazmat_capabilities);

  bool canLoad(const Cargo& cargo) const override;
  bool load(const Cargo& cargo) override;
  std::string summary() const override;

 private:
  std::uint32_t slots_;
  std::uint32_t used_slots_;
  std::set<std::string> hazmat_capabilities_;
  std::vector<std::string> loaded_cargo_ids_;
};

class TankerShip final : public Ship {
 public:
  TankerShip(std::string id,
             std::string source,
             std::string destination,
             std::uint64_t total_capacity,
             int min_temp,
             int max_temp,
             std::uint32_t tank_count,
             std::set<std::string> hazmat_capabilities);

  bool canLoad(const Cargo& cargo) const override;
  bool load(const Cargo& cargo) override;
  std::string summary() const override;

 private:
  bool temperatureCompatible(const Cargo& cargo) const;

  int min_temp_;
  int max_temp_;
  std::uint32_t tank_count_;
  std::uint32_t used_tanks_;
  std::set<std::string> hazmat_capabilities_;
  std::vector<std::pair<std::string, std::uint64_t>> tank_assignments_;
};

class AnimalShip final : public Ship {
 public:
  AnimalShip(std::string id,
             std::string source,
             std::string destination,
             std::uint64_t total_capacity,
             std::uint64_t non_animal_weight_limit);

  bool canLoad(const Cargo& cargo) const override;
  bool load(const Cargo& cargo) override;
  std::string summary() const override;

 private:
  std::uint64_t non_animal_weight_limit_;
  bool has_roamer_;
  std::vector<std::string> loaded_cargo_ids_;
};

}  // namespace fleet
