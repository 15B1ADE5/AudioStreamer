# Demo
```bash
# Configure build
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release

# If PulseAudio headers and lib (some -dev package) present in system, you may enable PA support
cmake -S . -B build/release -Dpulse_audio_support=ON

# Build
cmake --build build/release -j

# Execute
build/release/audio_mixer
```


# Feature list

- [x] Core
	- [x] Configuration flexibility
		- [x] Modular design - two basic types of objects units and pipes
		- [x] Sample rate
		- [x] Multi channel operation
		- [x] Various sample types, using uemplates - allows any well implemented sample types
		- [x] Number of frames in blocks
		- [x] Number of blocks in buffers
	- [x] Runtime flexibility
		- [x] Safe start/stop of the pipline machine
			  'stop' sygnal propagation mechanism
		- [x] Safe units creation/destroy or recreation
			  library allows to reload system during runtime
- [x] Mixer
	- [x] Multiple inputs
	- [x] Multiple outputs
	- [x] Volumes (gaines) for each input / output
- [x] TSCodec
	- [x] Reading file
		- [x] Basic
		- [x] Interfacing file with different configuration:
			- [x] simple undersampling /oversampling with interpolation
			- [x] different sample size conversion
			- [x] different channel number in input/output frame
		- [x] Time synchronization
	- [x] Writing file
		- [x] Basic
		- [x] Interfacing file with different configuration:
			- [x] simple undersampling /oversampling with interpolation
			- [x] different sample size conversion
			- [x] different channel number in input/output frame
		- [x] Time synchronization
- [x] Simple PulseAudio support
	- [x] PA Source
	- [x] PA Sink
- [x] UI
	- [x] Start / Stop
	- [x] Set / Get input / output volumes
	- [x] Inputs / Outputs info


# Known bugs
## Fixed:
- [X] Sample Size conversion (TSCodec)

# Build

## Basic
```bash
cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

cd build
make
```

## Release + Debug
```bash
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_CXX_COMPILER=g++
ln -sf build/debug/compile_commands.json compile_commands.json


cmake --build build/release -j
cmake --build build/debug -j

```


## Enable optional PulseAudio support
```bash
cmake -S . -B build/release -Dpulse_audio_support=ON
cmake -S . -B build/debug -Dpulse_audio_support=ON
```

# Execution
```bash
build/release/audio_mixer
```


Monitor volume volume:
```bash
tail -f volume_changes.log
```


## Inspect binary files

After operation finish:
```bash
od -Ax -w16 -tx4z -tu4 -v .tmp/out.bin | less
```

Tail during operation:
```
tail -c +1 -F .tmp/out.bin | od -Ax -w16 -tx4z -tu4 -v
```


# Documentation
```bash
cmake -S . -B build -DBUILD_DOCUMENTATION=ON
cmake --build build --target docs
```
