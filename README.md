# Fleet Cargo Allocation Engine

A C++ cargo allocation engine that assigns freight to heterogeneous ships across routes under **capacity, hazardous material, temperature, tank usage, and animal handling constraints**.

This project was refactored into a standalone GitHub-style repository from a course prototype and now presents the system as a compact logistics optimization engine with a cleaner structure, build setup, demo data, and documentation.

## Highlights

- **Constraint-aware allocation** across `ContainerShip`, `TankerShip`, and `AnimalShip`
- **Extensible OOD design** using inheritance, subtype polymorphism, and dynamic dispatch
- **Best-fit assignment strategy** that sorts cargo by descending weight and selects the feasible ship with the least leftover capacity
- **Route indexing** to avoid scanning the full fleet for every cargo item
- **Portable build setup** with both `Makefile` and `CMake`
- **Demo dataset + smoke test** for quick validation

## Repository Structure

```text
FleetCargoAllocationEngine/
├── include/
│   ├── cargo.hpp
│   ├── fleet.hpp
│   ├── ship.hpp
│   └── utils.hpp
├── src/
│   ├── cargo.cpp
│   ├── fleet.cpp
│   ├── main.cpp
│   ├── ship.cpp
│   └── utils.cpp
├── data/
│   ├── cargo_demo.txt
│   └── ships_demo.txt
├── tests/
│   └── smoke_test.cpp
├── CMakeLists.txt
├── Makefile
└── README.md
```

## System Design

### Core domain model

- `Cargo`
  - Stores route, weight, and parsed property metadata
  - Supports flags such as `container`, `liquid`, `gas`, `animal`, `roamer`, and key-value properties like `mintemp=5`

- `Ship`
  - Abstract base class defining the common loading interface
  - Encapsulates shared route and capacity logic

- `ContainerShip`
  - Enforces slot count and hazardous material capability checks

- `TankerShip`
  - Enforces liquid/gas eligibility, temperature overlap, hazardous handling, and tank usage limits

- `AnimalShip`
  - Supports animal cargo, a single roaming-animal restriction, and tightly constrained non-animal loads

- `Fleet`
  - Parses input files
  - Builds a route index for candidate filtering
  - Runs the allocation workflow and produces summary reports

## Allocation Strategy

The engine uses a three-stage allocation process:

1. **Sort cargo by descending weight** using stable ordering.
2. **Filter to eligible ships** by route and type-specific handling rules.
3. **Choose the best fit**: among feasible ships, pick the one with the smallest remaining capacity after satisfying the cargo.

This mirrors the project description you gave me and makes the repository easy to explain in interviews:

- heavier cargo is placed first to reduce fragmentation
- polymorphic `canLoad()` logic keeps ship rules modular
- best-fit selection improves capacity utilization over naive first-fit assignment

## Input Format

### Ships

```text
Name:TypeInfo:Source:Destination:TotalCapacity
```

Examples:

```text
Atlas Carrier:Container,4,radioactive,explosive:NYC:Rotterdam:1800
Northwind Tanker:Tanker,-10,35,3,flammable,corrosive:NYC:Rotterdam:2100
Prairie Livestock:Animals,300:Denver:Phoenix:1200
```

### Cargo

```text
Name,Source,Destination,Weight,Property1,Property2,...
```

Examples:

```text
FuelBatchA,NYC,Rotterdam,700,liquid,hazardous-flammable,mintemp=5,maxtemp=25
ZooTransfer,Denver,Phoenix,450,animal
BioWaste,NYC,Hamburg,200,container,hazardous-toxic
```

## Build and Run

### Option 1: Make

```bash
make
./fleet_allocator data/ships_demo.txt data/cargo_demo.txt
```

### Option 2: CMake

```bash
cmake -S . -B build
cmake --build build
./build/fleet_allocator data/ships_demo.txt data/cargo_demo.txt
```

## Example Output

```text
=== Route Capacity Summary ===
(Denver -> Phoenix) total capacity = 1200
(NYC -> Hamburg) total capacity = 900
(NYC -> Rotterdam) total capacity = 3900

=== Allocation Decisions ===
[ASSIGNED] FuelBatchA -> Northwind Tanker | Assigned using best-fit remaining capacity
[ASSIGNED] ZooTransfer -> Prairie Livestock | Assigned using best-fit remaining capacity
[ASSIGNED] MedKits -> Atlas Carrier | Assigned using best-fit remaining capacity
[ASSIGNED] BioWaste -> Mercury Boxline | Assigned using best-fit remaining capacity
[ASSIGNED] PetFood -> Prairie Livestock | Assigned using best-fit remaining capacity
```

## Testing

Run the smoke test with:

```bash
make test
```

or

```bash
cmake -S . -B build
cmake --build build
./build/smoke_test
```

## Resume-Friendly Project Summary

You can describe this project on your resume like this:

**Fleet Cargo Allocation Engine | C++ · Object-Oriented Design · Data Structures**  
Built a C++ cargo allocation engine that assigned freight to heterogeneous ships across routes under capacity, hazardous material, temperature, tank usage, and animal handling constraints. Designed an extensible object-oriented architecture with inheritance, subtype polymorphism, and dynamic dispatch to model container, tanker, and animal ships while keeping loading rules modular and reusable. Implemented a best-fit assignment strategy by stably sorting cargo by weight and selecting feasible ships based on remaining capacity to support efficient, constraint-aware allocation.

## Future Improvements

- Replace the current `std::multimap` capacity index with a custom AVL-backed allocator if you want the repo to exactly mirror the original class assignment requirement
- Add CSV or JSON export for allocation results
- Add unit tests for each ship subtype and invalid-input edge cases
- Add performance benchmarks for large synthetic fleets

