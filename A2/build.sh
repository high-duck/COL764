#!/bin/bash

# Exit if any command fails
set -e

# Compiler and flags
CXX=g++
CXXFLAGS="-std=c++17 -O2 -Werror"

# Source files
SRCS=("retrieval.cpp" "tokenize_corpus.cpp" "build_index.cpp")

# Compile each source into its own binary
for src in "${SRCS[@]}"; do
    bin="${src%.cpp}"   # remove .cpp -> binary name
    echo "Compiling $src -> $bin"
    $CXX $CXXFLAGS -o "$bin" "$src"
done

echo "Build complete"
