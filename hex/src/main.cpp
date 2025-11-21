#include "HexMeshingApp.h"
#include "BatchProcessor.h"
#include "controllers/GlobalController.h"

#include <iostream>
#include <string>
#include <cstring>

using namespace hex;

void PrintUsage(const char* program_name) {
  std::cout << "Usage:\n";
  std::cout << "  Interactive mode:\n";
  std::cout << "    " << program_name << "\n\n";
  std::cout << "  Batch mode:\n";
  std::cout << "    " << program_name << " --batch <input.mesh> <output.mesh> [options]\n\n";
  std::cout << "Options:\n";
  std::cout << "  --deformation-steps <N>        Number of deformation optimization steps (default: 100)\n";
  std::cout << "  --decomposition-steps <N>      Number of decomposition optimization steps (default: 1000)\n";
  std::cout << "  --hexahedralization-steps <N>  Number of hex optimization steps (default: 500)\n";
  std::cout << "  --hex-size <F>                 Hexahedron size for discretization (default: 0.05)\n";
  std::cout << "  --quiet                        Suppress verbose output\n";
  std::cout << "  --help                         Show this help message\n\n";
  std::cout << "Example:\n";
  std::cout << "  " << program_name << " --batch bunny.mesh bunny_hex.mesh\n";
  std::cout << "  " << program_name << " --batch input.mesh output.mesh --decomposition-steps 2000\n";
}

int main(int argc, char** argv) {
  // Check for batch mode
  bool batch_mode = false;
  std::string input_file;
  std::string output_file;
  BatchProcessor::Options batch_options;

  // Parse command line arguments
  for (int i = 1; i < argc; i++) {
    std::string arg = argv[i];

    if (arg == "--help" || arg == "-h") {
      PrintUsage(argv[0]);
      return 0;
    } else if (arg == "--batch") {
      batch_mode = true;
      if (i + 2 < argc) {
        input_file = argv[i + 1];
        output_file = argv[i + 2];
        i += 2;
      } else {
        std::cerr << "Error: --batch requires input and output file arguments\n";
        PrintUsage(argv[0]);
        return 1;
      }
    } else if (arg == "--deformation-steps") {
      if (i + 1 < argc) {
        batch_options.deformation_steps = std::stoi(argv[++i]);
      }
    } else if (arg == "--decomposition-steps") {
      if (i + 1 < argc) {
        batch_options.decomposition_steps = std::stoi(argv[++i]);
      }
    } else if (arg == "--hexahedralization-steps") {
      if (i + 1 < argc) {
        batch_options.hexahedralization_steps = std::stoi(argv[++i]);
      }
    } else if (arg == "--hex-size") {
      if (i + 1 < argc) {
        batch_options.hex_size = std::stof(argv[++i]);
      }
    } else if (arg == "--quiet") {
      batch_options.verbose = false;
    } else {
      std::cerr << "Unknown argument: " << arg << "\n";
      PrintUsage(argv[0]);
      return 1;
    }
  }

  if (batch_mode) {
    // Batch processing mode
    // Note: Batch mode still requires initializing the graphics context
    // because the optimization code uses GPU operations (CUDA/Vulkan)
    std::cout << "Running in batch mode...\n";

    HexMeshingApp app{false};  // validation layer off for batch
    app.Prepare();

    GlobalController* gc = app.GetGlobalController();
    if (!gc) {
      std::cerr << "Error: Failed to get GlobalController\n";
      return 1;
    }

    bool success = BatchProcessor::ProcessMesh(*gc, input_file, output_file, batch_options);
    return success ? 0 : 1;
  } else {
    // Interactive mode (original behavior)
    HexMeshingApp app{true};
    app.Prepare();
    app.MainLoop();
  }

  return 0;
}
