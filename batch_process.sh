#!/bin/bash
# Batch processing script for hex meshing
# Usage: ./batch_process.sh [options]

set -e

# Configuration
HEX_EXECUTABLE="./bin/Release/hex"
INPUT_DIR="assets/tutorial"
OUTPUT_DIR="output_hex"
DECOMPOSITION_STEPS=1000
HEXAHEDRALIZATION_STEPS=500

# Create output directory
mkdir -p "$OUTPUT_DIR"

echo "=== Batch Hex Meshing Script ==="
echo "Input directory: $INPUT_DIR"
echo "Output directory: $OUTPUT_DIR"
echo ""

# Check if executable exists
if [ ! -f "$HEX_EXECUTABLE" ]; then
    echo "Error: $HEX_EXECUTABLE not found!"
    echo "Please build the project first using:"
    echo "  mkdir -p build/Release && cd build/Release"
    echo "  cmake ../.. -DCMAKE_BUILD_TYPE=Release"
    echo "  make hex -j"
    exit 1
fi

# Process all .mesh files
count=0
success=0
failed=0

for mesh in "$INPUT_DIR"/*.mesh; do
    if [ ! -f "$mesh" ]; then
        echo "No .mesh files found in $INPUT_DIR"
        exit 1
    fi

    basename=$(basename "$mesh" .mesh)
    output="$OUTPUT_DIR/${basename}_hex.mesh"

    echo "[$((count+1))] Processing: $basename"
    echo "  Input:  $mesh"
    echo "  Output: $output"

    if $HEX_EXECUTABLE --batch "$mesh" "$output" \
        --decomposition-steps $DECOMPOSITION_STEPS \
        --hexahedralization-steps $HEXAHEDRALIZATION_STEPS; then
        echo "  ✓ Success!"
        ((success++))
    else
        echo "  ✗ Failed!"
        ((failed++))
    fi

    ((count++))
    echo ""
done

echo "=== Summary ==="
echo "Total processed: $count"
echo "Successful: $success"
echo "Failed: $failed"
echo ""
echo "Output files saved to: $OUTPUT_DIR"
