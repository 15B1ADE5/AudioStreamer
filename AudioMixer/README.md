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

# During runtime:
```bash
tail -f volume_changes.log
```
