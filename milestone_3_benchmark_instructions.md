# Milestone 3 - Benchmark for Application

Write a multithreaded benchmarking program that measures the performance of an application component called **Cache Manager**. The Cache Manager is supplied as a library (`cache-manager-lib.o`) to be linked into an executable that will run in a Docker container. You will modify only `src/milestone3.cpp`, which contains `main()` and helpers to process JSON input.

This benchmark is a **timed benchmark** — it runs for a configured number of seconds.

---
## Configuration Parameters (from `milestone3_config.json`)

- **testDuration** — how long to run the benchmark (in seconds)
- **testType** — `static` or `dynamic` method ratios
- **ratioOfMethods** — dynamic ratios for the 5 Cache Manager methods (optional but high‑value)
- **degreeOfParallelism** — number of parent/controller threads for the benchmark
- **sleepInterval** — optional sleep between iterations to throttle calls

---
## Provided Files (from `milestone3.tar.gz`)

- `build.sh` — builds container + executable
- `Dockerfile` — Ubuntu x86 container
- `generatedOutputFile.txt` — output from previous run
- `Makefile` — build rules
- `milestone3_config.json` — benchmark config
- `include/benchmark.hpp` — helpers
- `include/cache-manager.hpp` — Cache Manager API
- `lib/*` — includes `cache-manager-lib.o`
- `src/milestone3.cpp` — your main implementation

Build with:
```
./build.sh
```
If modifying only the JSON config, run the last line inside `build.sh`.

---
## Benchmark Phases (35 Points Total)

### **Phase 1 — Load Cache Manager with Data (10 points)**
Preload the cache with **1000 items** (keys `1–1000`). Time this load and output the duration.

### **Phase 2 — Benchmarked Method Calls (25 points)**
Call the 5 Cache Manager methods **interspersed** (not sequential blocks). Static or dynamic ratios determine how often each is called.

#### **Static Method Ratios (5 points per method)**
- `getItem` — **80%**
- `add` — **9%**
- `contains` — **2%**
- `remove` — **9%**
- `clear` — **once at end**

Correct usage:
- `getItem`: use existing keys (`1–1000` or added ones)
- `add`: add new items (`>1000`)
- `contains`: check keys that exist or don’t exist
- `remove`: remove keys that exist or were newly added
- `clear`: call once at test end

---
## Static Ratio Implementation (25 points)
Example pattern:
```cpp
for (i = 1; i <= 9; i++) {
    for (j = 1; j <= 3; j++) getItem();
    add();
    for (j = 1; j <= 3; j++) getItem();
    if (i == 2 || i == 8) contains();
    for (j = 1; j <= 3; j++) getItem();
    remove();
}
```
This results in approx.:
- 81 getItem
- 9 add
- 2 contains
- 9 remove

Threads run this method concurrently.

---
## Dynamic Ratio Implementation (25 points)
Choose **one** of these 3 approaches:

### **Approach 1 — Compute loop iteration counts at runtime**
Modify inner loop counts (e.g., `for j < dynamicValue`) using values from JSON.

### **Approach 2 — Thread-per-method approach with sleep‑controlled frequency**
Parent thread → spawns method‑specific wrappers → each wrapper sleeps a different interval to control call volume.

### **Approach 3 — Round‑robin selection inside a loop**
At each iteration, choose which method to call based on cumulative ratio windows.

---
## Required Output (35 points)
You must output:
1. Total calls per component method (aggregated across all threads)
2. Average time per method
3. Max time per method
4. Min time per method
5. Initial load time for 1000 entries
6. Total number of component calls
7. Total test time

---
## Questions to Answer (15 points)
Provide these separately in Canvas:

1. What degree of parallelism yields optimal throughput? Why?
2. What sleep interval yields optimal throughput?
3. What happens if you preload only 500 items? Why?

---
## Rubric Summary
| Requirement | Points |
|------------|--------|
| Load 1000 items | 10 |
| Component method calls (5×5) | 25 |
| Static ratio implementation | 25 |
| Dynamic ratio implementation | 25 |
| Required output | 35 |
| Questions | 15 |
| **Total** | **135** |

