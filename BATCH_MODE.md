# Batch Mode for Hex Meshing

This document describes the automatic batch processing mode for converting tetrahedral meshes to hexahedral meshes without manual interaction.

## Overview

The batch mode allows you to automatically execute all 4 stages of the hex meshing pipeline:
1. **Deformation**: Prepares the tetrahedral mesh
2. **Decomposition**: Decomposes into cuboid PolyCube
3. **Discretization**: Voxelizes the PolyCube
4. **Hexahedralization**: Generates the final hex mesh

## Prerequisites

- Compiled `hex` executable (see main README.md for build instructions)
- Input file in `.mesh` (MEDIT format) or `.vtk` format
- If you have `.msh` (Gmsh format), convert it first using `meshio`:
  ```bash
  python -c "import meshio; meshio.write('output.mesh', meshio.read('input.msh'))"
  ```

## Basic Usage

```bash
./bin/Release/hex --batch <input.mesh> <output.mesh>
```

### Example

```bash
# Convert bunny tetrahedral mesh to hexahedral mesh
./bin/Release/hex --batch assets/tutorial/bunny.mesh bunny_hex.mesh
```

## Advanced Options

You can customize the optimization parameters:

```bash
./bin/Release/hex --batch <input.mesh> <output.mesh> [options]
```

### Available Options

| Option | Description | Default |
|--------|-------------|---------|
| `--deformation-steps <N>` | Number of deformation optimization steps | 100 |
| `--decomposition-steps <N>` | Number of decomposition optimization steps | 1000 |
| `--hexahedralization-steps <N>` | Number of hex optimization steps | 500 |
| `--hex-size <F>` | Hexahedron size for discretization (float) | 0.05 |
| `--quiet` | Suppress verbose output | false |
| `--help` | Show help message | - |

### Examples

```bash
# More aggressive optimization for better quality
./bin/Release/hex --batch input.mesh output.mesh \
  --decomposition-steps 2000 \
  --hexahedralization-steps 1000

# Finer hex mesh
./bin/Release/hex --batch input.mesh output.mesh --hex-size 0.03

# Quick test run with less optimization
./bin/Release/hex --batch input.mesh output.mesh \
  --deformation-steps 50 \
  --decomposition-steps 500 \
  --hexahedralization-steps 200

# Quiet mode for scripting
./bin/Release/hex --batch input.mesh output.mesh --quiet
```

## Batch Processing Script

For processing multiple meshes:

```bash
#!/bin/bash
# batch_process.sh

for mesh in assets/tutorial/*.mesh; do
  basename=$(basename "$mesh" .mesh)
  echo "Processing $basename..."
  ./bin/Release/hex --batch "$mesh" "output/${basename}_hex.mesh"
done
```

## Output

The output file will be in `.mesh` (MEDIT format) containing hexahedral elements.

## Notes

- **GPU Required**: Batch mode still requires GPU (CUDA + Vulkan) as the optimization uses GPU-accelerated operations
- **Processing Time**: Depends on mesh complexity and optimization steps. Typical meshes take 1-5 minutes
- **Quality vs Speed**: Increase optimization steps for better quality, decrease for faster processing
- **Default Parameters**: The default parameters are balanced for decent quality on most meshes, but may need tuning for specific cases

## Limitations

- The automatic mode uses default strategies that may not be optimal for all meshes
- Complex meshes may benefit from manual intervention in the interactive mode
- Some meshes may require manual cuboid placement for best results

## Troubleshooting

### Batch mode fails

- Ensure input file is valid `.mesh` or `.vtk` format
- Check that CUDA and Vulkan drivers are properly installed
- Verify sufficient GPU memory for large meshes

### Quality issues

- Increase optimization steps (especially `--decomposition-steps`)
- Adjust `--hex-size` for finer or coarser meshes
- For critical applications, use interactive mode for manual refinement

## See Also

- Main README.md for building and interactive mode
- Original paper: "Interactive All-Hex Meshing via Cuboid Decomposition" (SIGGRAPH Asia 2021)
