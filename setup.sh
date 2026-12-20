#!/usr/bin/env bash
set -e

echo "=== Setting up externals ==="

root_dir=$(cd "$(dirname "$0")" && pwd)
cd "$root_dir"

# These dependencies are pinned as Git submodules. Directory existence alone
# does not mean a checkout succeeded (interrupted clones leave empty folders).
git submodule update --init --recursive

required_files=(
    externals/bullet3/CMakeLists.txt
    externals/imgui/imgui.cpp
    externals/lua-5.1.5/CMakeLists.txt
    externals/raylib/CMakeLists.txt
    externals/raylib-cpp/include/raylib-cpp.hpp
    externals/rlImGui/rlImGui.cpp
    externals/ozz-animation/CMakeLists.txt
)

for file in "${required_files[@]}"; do
    if [ ! -f "$file" ]; then
        echo "[ERROR] Dependency checkout is incomplete: $file is missing" >&2
        exit 1
    fi
done

echo "=== All externals are ready ==="

