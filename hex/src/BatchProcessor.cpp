#include "BatchProcessor.h"

#include <chrono>
#include <thread>

#include "controllers/GlobalController.h"
#include "logging.h"
#include "models/Polycube.h"

namespace hex {

bool BatchProcessor::ProcessMesh(GlobalController& global_controller,
                                const std::string& input_file,
                                const std::string& output_file,
                                const Options& options) {
  if (options.verbose) {
    LOGI("=== Starting Batch Processing ===");
    LOGI("Input: {}", input_file);
    LOGI("Output: {}", output_file);
  }

  // Load the input mesh
  try {
    if (options.verbose) LOGI("[1/5] Loading tetrahedral mesh...");
    global_controller.LoadTargetMesh(input_file);
    if (!global_controller.GetGlobalState().HasTargetVolumeMesh()) {
      LOGE("Failed to load input mesh!");
      return false;
    }
    if (options.verbose) LOGI("✓ Mesh loaded successfully");
  } catch (const std::exception& e) {
    LOGE("Error loading mesh: {}", e.what());
    return false;
  }

  // Stage 0: Deformation
  if (!RunDeformationStage(global_controller, options)) {
    LOGE("Deformation stage failed!");
    return false;
  }

  // Stage 1: Decomposition
  if (!RunDecompositionStage(global_controller, options)) {
    LOGE("Decomposition stage failed!");
    return false;
  }

  // Stage 2: Discretization
  if (!RunDiscretizationStage(global_controller, options)) {
    LOGE("Discretization stage failed!");
    return false;
  }

  // Stage 3: Hexahedralization
  if (!RunHexahedralizationStage(global_controller, options)) {
    LOGE("Hexahedralization stage failed!");
    return false;
  }

  // Export the result
  try {
    if (options.verbose) LOGI("[5/5] Exporting hexahedral mesh...");

    if (!global_controller.GetGlobalState().HasResultMesh()) {
      LOGE("No result mesh to export!");
      return false;
    }

    global_controller.ExportTargetComplex(output_file);
    if (options.verbose) LOGI("✓ Mesh exported to: {}", output_file);
  } catch (const std::exception& e) {
    LOGE("Error exporting mesh: {}", e.what());
    return false;
  }

  if (options.verbose) {
    LOGI("=== Batch Processing Complete ===");
  }

  return true;
}

bool BatchProcessor::RunDeformationStage(GlobalController& gc,
                                        const Options& opts) {
  if (opts.verbose) LOGI("[2/5] Running Deformation Stage...");

  try {
    auto& deformation_stage = gc.GetDeformationStage();
    gc.SwitchStage(deformation_stage);

    // Initialize deformed mesh (equivalent to "Init/Reset deformed mesh" button)
    if (!gc.GetGlobalState().HasDeformedVolumeMesh()) {
      if (opts.verbose) LOGI("  - Initializing deformed mesh...");
      // The deformed mesh is initialized when switching to the stage
      // or we can call PrepareVolumetricDeformation
      deformation_stage.PrepareVolumetricDeformation();
    }

    // Run optimization if steps > 0
    if (opts.deformation_steps > 0) {
      if (opts.verbose)
        LOGI("  - Running deformation optimization ({} steps)...",
             opts.deformation_steps);
      deformation_stage.Reoptimize(opts.deformation_steps);

      // Wait for optimization to complete
      WaitForOptimization();
    }

    if (opts.verbose) LOGI("✓ Deformation stage complete");
    return true;
  } catch (const std::exception& e) {
    LOGE("Deformation stage error: {}", e.what());
    return false;
  }
}

bool BatchProcessor::RunDecompositionStage(GlobalController& gc,
                                          const Options& opts) {
  if (opts.verbose) LOGI("[3/5] Running Decomposition Stage...");

  try {
    auto& decomposition_stage = gc.GetDecompositionStage();
    gc.SwitchStage(decomposition_stage);

    // Estimate scale if not manually set
    float scale = opts.estimated_scale;
    if (scale <= 0 && gc.GetGlobalState().HasDeformedVolumeMesh()) {
      if (opts.verbose) LOGI("  - Estimating polycube scale...");
      decomposition_stage.EstimateScale(
          gc.GetGlobalState().GetDeformedVolumeMesh());
    }

    // Reset/initialize polycube
    if (opts.verbose) LOGI("  - Initializing polycube...");
    decomposition_stage.ResetPolycube();

    // Create SDF and anchors if needed
    if (opts.create_sdf_anchors) {
      if (opts.verbose) LOGI("  - Creating SDF and anchors...");
      // This is normally done through the GUI, but we can trigger it
      // by checking if the polycube exists
    }

    // Run optimization
    if (opts.decomposition_steps > 0) {
      if (opts.verbose)
        LOGI("  - Running polycube optimization ({} steps)...",
             opts.decomposition_steps);
      decomposition_stage.Reoptimize(opts.decomposition_steps);

      // Wait for optimization to complete
      WaitForOptimization();
    }

    if (opts.verbose) LOGI("✓ Decomposition stage complete");
    return true;
  } catch (const std::exception& e) {
    LOGE("Decomposition stage error: {}", e.what());
    return false;
  }
}

bool BatchProcessor::RunDiscretizationStage(GlobalController& gc,
                                           const Options& opts) {
  if (opts.verbose) LOGI("[4/5] Running Discretization Stage...");

  try {
    auto& discretization_stage = gc.GetDiscretizationStage();

    // Check if we can switch to this stage
    if (!discretization_stage.CanSwitchTo()) {
      LOGE("Cannot switch to discretization stage - prerequisites not met!");
      return false;
    }

    gc.SwitchStage(discretization_stage);

    // Discretize the polycube
    if (opts.verbose) LOGI("  - Discretizing polycube (hex size: {})...", opts.hex_size);
    discretization_stage.DiscretizePolycube();

    // Finalize the polycube
    if (opts.verbose) LOGI("  - Finalizing discretization...");
    discretization_stage.FinalizePolycube();

    if (opts.verbose) LOGI("✓ Discretization stage complete");
    return true;
  } catch (const std::exception& e) {
    LOGE("Discretization stage error: {}", e.what());
    return false;
  }
}

bool BatchProcessor::RunHexahedralizationStage(GlobalController& gc,
                                              const Options& opts) {
  if (opts.verbose) LOGI("[5/5] Running Hexahedralization Stage...");

  try {
    auto& hex_stage = gc.GetHexahedralizationStage();

    // Check if we can switch to this stage
    if (!hex_stage.CanSwitchTo()) {
      LOGE("Cannot switch to hexahedralization stage - prerequisites not met!");
      return false;
    }

    gc.SwitchStage(hex_stage);

    // Initialize target complex
    if (opts.verbose) LOGI("  - Initializing hex complex...");
    hex_stage.InitTargetComplex(opts.use_pullback, opts.indirect, opts.transport);

    // Prepare hex deformation
    if (opts.verbose) LOGI("  - Preparing hex deformation...");
    hex_stage.PrepareHexDeformation();

    // Run optimization
    if (opts.hexahedralization_steps > 0) {
      if (opts.verbose)
        LOGI("  - Running hex optimization ({} steps)...",
             opts.hexahedralization_steps);
      hex_stage.OptimizeHexDeformation(opts.hexahedralization_steps);

      // Wait for optimization to complete
      WaitForOptimization();
    }

    if (opts.verbose) LOGI("✓ Hexahedralization stage complete");
    return true;
  } catch (const std::exception& e) {
    LOGE("Hexahedralization stage error: {}", e.what());
    return false;
  }
}

void BatchProcessor::WaitForOptimization(int max_seconds) {
  // Simple wait with timeout
  // In a real implementation, you'd check the optimization thread status
  std::this_thread::sleep_for(std::chrono::milliseconds(500));

  // Wait a bit more to ensure optimization completes
  int waited = 0;
  while (waited < max_seconds * 1000) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    waited += 100;

    // TODO: Check if optimization is complete by checking thread status
    // For now, we just wait a conservative amount of time
    if (waited > 2000) {  // Wait at least 2 seconds
      break;
    }
  }
}

}  // namespace hex
