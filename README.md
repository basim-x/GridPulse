# GridPulse

**A resilient urban power-grid simulator built with C++17 and Qt.**

GridPulse models a small city power grid as a graph of generators, substations, a battery and prioritised consumers (a hospital, a water plant, a university, industry and homes). It replays failures and repairs, decides who stays powered when supply is short, and explains every decision in a timestamped event log.

The project is a practical application of classic data structures and algorithms. BFS, DFS, Dijkstra, Kruskal, a min-heap and Union-Find all do real work in the simulation, and every one of them is written from scratch.

![GridPulse dashboard](docs/screenshots/dashboard_normal.png)

---

## Features

- **Live network view.** Nodes and lines are coloured by their state: green means healthy, orange means more than 80% loaded or partly served, red means down or disconnected. Each line shows its current flow and rating.
- **Click to fail or repair.** Click a line to fail or repair it; click a generator, battery or substation to trip or restore it.
- **Priority-based load shedding.** Consumers are served in tier order, from Tier 1 (life safety) to Tier 4 (residential). Essential demand is always served before deferrable demand.
- **Fair sharing.** Consumers in the same tier take turns receiving power, so equal-priority loads share a shortage evenly.
- **Backup sources.** Diesel generators have limited fuel. The battery has a power limit, an energy capacity and 80% efficiency, and can be *rationed* so it lasts through a long outage.
- **Fault explanation.** After a failure, DFS reports which consumers lost supply or confirms that an alternative route exists, and Kruskal suggests a repair order.
- **Two-stage restoration.** Repaired areas come back at 50% first and at 100% on the next step. Tier 1 loads always return in full immediately.
- **N-1 reliability check.** Every element is removed in turn to find the weak points of the network.
- **KPIs.** The dashboard shows availability, unserved energy (MWh), reserve, battery charge and hours left, critical-load coverage, active faults and overload warnings, together with a live power chart and an alert panel.
- **Deterministic.** The same scenario always produces the same result.

---

## Data structures and algorithms

| Problem | Technique | Where |
|---|---|---|
| Store the network | Adjacency list | `src/core/Grid.cpp` |
| Process events in time order | Binary **min-heap** ordered by (time, sequence number) | `include/gridpulse/ds/MinHeap.h`, `src/sim/Simulator.cpp` |
| Which nodes still have a power source? | **BFS** with a hand-written queue | `src/algo/Connectivity.cpp` |
| What does a fault cut off? | Iterative **DFS** with a hand-written stack | `src/algo/FaultImpact.cpp` |
| Best path from a source to a consumer | **Dijkstra** over lines with spare capacity | `src/algo/Routing.cpp` |
| Who gets power when supply is short? | Tiered greedy allocation with round-robin sharing | `src/algo/Allocator.cpp` |
| Which lines to repair first? | **Kruskal** with **Union-Find** (path compression, union by size) | `src/algo/ReconnectPlan.cpp` |
| Fault history | Singly **linked list** | `include/gridpulse/sim/EventHistory.h` |

---

## Scenarios

Four scenarios are included in the [`data/`](data) folder.

| Scenario | What happens | Result |
|---|---|---|
| **Case 1: Normal operation** | 24 hours, no failures | All 50 MW of demand is served; 100% availability |
| **Case 2: Feeder outage** | Transformer HV1–LV1 fails, then is repaired | Power is re-routed through HV2–LV1; nobody loses supply |
| **Case 3: 48-hour major outage** | Both main generators and the HV1–HV2 tie line fail | About 21% availability, but the hospital keeps its full 8 MW essential load; staged recovery at hour 45 |
| **Case 4: Fairness** | 20 MW of supply for 28 MW of demand | Hospitals get 6/6 MW each; the two universities get 4/8 MW each, an even split |

### Fault handling: a line failure, explained and repaired

<p align="center">
  <img src="docs/screenshots/fault_topology.png" width="58%" alt="Industry feeder failed">
  <img src="docs/screenshots/fault_event_log.png" width="38%" alt="Event log for the fault">
</p>

### Case 2: re-routing around a failed transformer

![Case 2](docs/screenshots/case2_rerouting.png)

### Case 3: 48-hour major outage

At 18:00 availability is 21%. The battery is at 63% with about 30 hours left, and the hospital is still served 8 of its 10 MW.

![Case 3](docs/screenshots/case3_outage.png)

Over the full 48 hours, the rationed battery discharges steadily. Power then returns in two clear steps after the repair.

![Case 3 power chart](docs/screenshots/case3_power_chart.png)

### Case 4: fair sharing between equal-priority consumers

![Case 4](docs/screenshots/case4_fairness.png)

---

## Project structure

```
GridPulse/
├── include/gridpulse/      Public headers
│   ├── core/               Shared types, grid construction, policy
│   ├── ds/                 Hand-written data structures (heap, queue, stack, linked list, union-find)
│   ├── io/                 Scenario file loader
│   ├── algo/               Graph algorithms and the power allocator
│   └── sim/                Simulator, KPIs, storage, restoration, N-1 checker, logging
├── src/                    Engine implementation (same layout as include/)
├── gui/                    Qt Widgets dashboard
├── apps/cli/               Command-line program
├── tests/                  Automated tests (CTest)
├── data/                   Scenario files (.grid)
├── docs/screenshots/       Screenshots used in this README
└── CMakeLists.txt
```

The engine (`gridpulse_core`) contains **no Qt code**. The GUI, the command-line program and the tests all use the same engine, and the GUI talks to only one class, `Simulator`.

---

## Building

### Requirements

- A C++17 compiler (GCC, Clang or MSVC)
- CMake 3.16 or newer
- Qt 6 (or Qt 5) Widgets, needed **only** for the GUI. Without Qt, the engine, the command-line program and the tests still build.

### Qt Creator (easiest)

1. Open `CMakeLists.txt` in Qt Creator.
2. Select a kit, for example *Desktop Qt 6 MinGW 64-bit*.
3. Choose **gridpulse_gui** as the run target and press **Run**.

### Command line

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/<compiler>
cmake --build build
```

To build without the GUI:

```bash
cmake -S . -B build -DGP_BUILD_GUI=OFF
cmake --build build
```

---

## Usage

### GUI

Select a scenario from the drop-down list. Use **Step** to advance one event, **Run** to play continuously (the speed slider sets the pace) and **Reset** to start over. Click lines and nodes to inject your own failures and repairs.

### Command-line program

```
gridpulse_cli <file.grid> [--until MIN] [--n1] [--quiet]
```

| Option | Meaning |
|---|---|
| `--until MIN` | Stop the simulation at minute `MIN` |
| `--n1` | Print the N-1 reliability table at the end |
| `--quiet` | Hide the per-step KPI lines (the event log is still printed) |

Example:

```bash
./build/gridpulse_cli data/case1_normal.grid --n1 --quiet
```

```
Element removed                    Tier1%   Tier2%   Avail%   Result
Line HV1-LV1                       100      100      100      PASS
Line HV2-LV2                       100      22       54       FAIL
Line LV1-Hospital                  62       100      90       FAIL
Substation LV1                     62       100      60       FAIL
...
```

---

## Scenario file format

Scenarios are plain-text `.grid` files. Lines starting with `#` are comments.

```
NAME,Case 3 - 48 h major outage
SIM,stepMinutes,horizonMinutes[,rationBattery]
GEN,id,name,x,y,capacityMW,fuelMWh[,main|backup]        # fuel 0 = unlimited
SUB,id,name,x,y
LOAD,id,name,x,y,tier,category,essentialMW,deferrableMW
BAT,id,name,x,y,powerMW,energyMWh,initialSocMWh,efficiency
LINE,id,from,to,capacityMW,emergencyMW,kind[,cost]      # kind: Transmission | Feeder | Transformer | Tie
EVENT,timeMin,type,targetId[,value]                     # e.g. EVENT,0,GenFail,0,0
```

The loader validates each file and reports errors with the file name and line number.

---

## Testing

```bash
ctest --test-dir build --output-on-failure
```

| Test | Verifies |
|---|---|
| `test_ds` | Min-heap ordering and queue behaviour |
| `test_structures` | Stack, linked list (including deep copy) and Union-Find |
| `test_connectivity` | BFS islands before and after cutting lines |
| `test_allocator` | Cases 1, 2 and 4, including the fair 6/6/4/4 split |
| `test_fault_impact` | DFS cut-off sets and the Kruskal repair plan |
| `test_restoration` | Two-stage restoration and the Case 3 recovery curve |
| `test_scenarios` | Battery and fuel limits, determinism and the N-1 checker |

All 7 tests pass.

---

## Limitations

GridPulse is an operational model, not an electrical-engineering tool. Lines have only a power rating in MW; there is no AC load flow, voltage or frequency model, and demand is constant between events. The network is intentionally small so that every decision is easy to follow.
