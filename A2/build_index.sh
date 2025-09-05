set -e

if [ "$#" -ne 4 ]; then
    echo "Usage: $0 <CORPUS_DIR> <VOCAB_PATH> <INDEX_DIR> <COMPRESSED_DIR>"
    exit 1
fi

CORPUS_DIR=$1
VOCAB_PATH=$2
INDEX_DIR=$3
COMPRESSED_DIR=$4

if [ ! -f build_index ]; then
    echo "Compiling build_index.cpp..."
    g++ -std=c++17 -O2 -o build_index build_index.cpp
fi

./build_index "$CORPUS_DIR" "$VOCAB_PATH" "$INDEX_DIR" "$COMPRESSED_DIR"