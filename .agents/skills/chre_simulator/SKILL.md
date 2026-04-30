---
name: chre_simulator
description: Instructions for compiling and running the CHRE simulator.
---
# CHRE Simulator and Build

This skill provides instructions for compiling and running the CHRE simulator.

## Compilation

To compile the CHRE simulator, use the `run_sim.sh` script with the `-b` flag.

```bash
ANDROID_BUILD_TOP=`realpath ../..` ./run_sim.sh -b
```

Note: `ANDROID_BUILD_TOP` must be set correctly pointing to the root of the Android tree. If you are in `system/chre`, `../../` is usually correct.

## Running the Simulator

To compile and run the simulator, execute `run_sim.sh` without the `-b` flag.

```bash
ANDROID_BUILD_TOP=`realpath ../..` ./run_sim.sh
```

This will build the simulator and then run the `libchre` executable.

## Output

The build artifacts are placed in the `out/` directory. Specifically, the simulator executable is located at `out/google_x86_linux_debug/libchre`.
