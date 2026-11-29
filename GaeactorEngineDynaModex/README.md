# DynaModex

# Getting Started
## Build `SimpleDynamics` Example
- set e.g.
```bash
export DYNAMODEX_ROOT=/home/gaea/cpp_workplace/DynaModex
```

- open `Resources/SimpleDynamics` by MATLAB
- running AddToPath to facilitate the TOOL settings
- Open `SimpleDynamics.slx` file by MATLAB/Simulink
- right click blank space and open model configurations dialog, select `Code Generation` option, on the first page, change code generation tlc file to `rass.tlc`, change the tmf file to `rass_gcc.tmf`
- in `Code Generation`, select `interface`, check `root I/O ports` for code generation
- Start the code generation procedure, trigger build and it should generate a `SimpleDynamics.so` file in `Resources/SimpleDynamics` folder

## Copy SimpleDynamics dynamic lib to working directory
Copy `SimpleDynamics.so` file to `$DYNAMODEX_ROOT/bin/lnx/debug` or `$DYNAMODEX_ROOT/bin/lnx/release` for your conveneince

## Build Project

### Dependencies
- FastRTPS: directly download the source code and rebuild
- Iceoryx: should use CMake-GUI to build shared library version and make install to /usr/local/lib

### Build DynaModex
- Open Project by Qt Creator
- running the sdk building script at the `$DYNAMODEX_ROOT/`
- rebuild all projects

## Prepare Running Environment
- update and exports the `LD_LIBRARY_PATH` by shell:
```bash
export LD_LIBRARY_PATH=$DYNAMODEX_ROOT/bin/lnx/debug:$LD_LIBRARY_PATH
export LD_LIBRARY_PATH=$DYNAMODEX_ROOT/bin/lnx/release:$LD_LIBRARY_PATH

# e.g.

export LD_LIBRARY_PATH=/home/gaea/cpp_workplace/DynaModex/bin/lnx/debug:$LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/home/gaea/cpp_workplace/DynaModex/bin/lnx/release:$LD_LIBRARY_PATH
```

## Launch `dyniel`
launch the `dyniel` in `$DYNAMODEX_ROOT/bin/lnx/debug` or `$DYNAMODEX_ROOT/bin/lnx/release`

