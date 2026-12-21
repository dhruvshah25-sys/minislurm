# minislurm

A workload manager for compute clusters, written from scratch in C++20.

minislurm takes jobs from users, decides when and where they run, and enforces
their limits: time, memory, and GPUs. It's modelled on Slurm, the scheduler
that runs many university and research clusters, and it's built one piece at
a time so that every part can be understood.

## What it does

- **Accepts jobs** from a command-line tool and queues them.
- **Decides who runs next** using fair-share priority: users who have used
  less of the cluster recently get served first, and usage decays over time.
- **Runs each job** in its own process group, with its output redirected to a
  file, a time limit, and a clean way to cancel it.
- **Isolates jobs** with Linux cgroups v2, so one job can't take over the
  machine's CPU or memory.
- **Tracks accounting**: who ran what, for how long, and how much of each
  resource they used.
- **Controls GPU access** so each job sees only the GPUs it was given.
- **Exports metrics** for Prometheus and can simulate scheduling decisions
  before they go live.

## Milestones

| | Milestone | What it adds |
|---|---|---|
| M0 | Reconnaissance | Read-only survey of a real cluster's scheduling setup |
| M1 | Priority engine | Fair-share math, usage decay, multifactor priority |
| M2 | Job runner | Runs one job: process groups, output, time limits, cancel, memory report |
| M3 | Controller and CLI | A long-running controller and a client that talk over sockets |
| M4 | Allocation and backfill | Places jobs on nodes and fills gaps in the schedule |
| M5 | Resource isolation | Enforces CPU and memory limits with cgroups v2 |
| M6 | Accounting and hooks | Records job history and runs prolog and epilog scripts |
| M7 | GPU isolation | Restricts device access per job with eBPF |
| M8 | GPU and NUMA | Runs CUDA jobs and places them with NUMA awareness |
| M9 | Metrics and simulation | Prometheus exporter and a shadow-mode scheduler simulator |
| M10 | Multi-node | Runs the controller and node daemons across several machines |

## Build

```bash
cmake -S . -B build && cmake --build build -j
./build/msl_tests      # unit tests for the priority engine
```

Needs g++ 11+ or clang 14+, CMake 3.20+, and Linux. Debug builds use
AddressSanitizer and UBSan.

## Design choices

- **C++20 on top of plain Linux interfaces.** Syscalls take `int` and `char*`,
  so the code calls them directly. C++ is used for RAII (no leaked file
  descriptors), standard containers, and strong types.
- **Every component has a small, testable core.** The scheduler math is pure
  functions with no I/O, so it can be tested in isolation.
- **Signal handlers stay minimal.** They only set flags, following
  `signal-safety(7)`.
