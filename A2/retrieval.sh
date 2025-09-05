set -e

if [ "$#" -ne 3 ]; then
    echo "Usage: $0 <COMPRESSED_DIR> <QUERY_FILE_PATH> <OUTPUT_DIR>"
    exit 1
fi

COMPRESSED_DIR=$1
QUERY_FILE_PATH=$2
OUTPUT_DIR=$3   

if [ ! -f retrieval ]; then
    echo "Compiling retrieval.cpp..."
    g++ -std=c++17 -O2 -o retrieval retrieval.cpp
fi  

./retrieval "$COMPRESSED_DIR" "$QUERY_FILE_PATH" "$OUTPUT_DIR"