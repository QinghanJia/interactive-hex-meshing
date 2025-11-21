#pragma once

#include <string>
#include <memory>

namespace hex {

class GlobalController;

/**
 * @brief Automated batch processor for converting tetrahedral meshes to hexahedral meshes
 *
 * This class provides a non-interactive pipeline that automatically executes
 * all 4 stages of the hex meshing process with default parameters.
 */
class BatchProcessor {
 public:
  struct Options {
    // Deformation stage
    int deformation_steps = 100;

    // Decomposition stage
    int decomposition_steps = 1000;
    float estimated_scale = 0.2f;  // Will be auto-estimated if <= 0
    bool create_sdf_anchors = true;

    // Discretization stage
    float hex_size = 0.05f;
    bool round_to_nearest = false;
    bool padding = true;

    // Hexahedralization stage
    int hexahedralization_steps = 500;
    bool use_pullback = true;
    bool indirect = true;
    bool transport = true;

    // General
    bool verbose = true;
  };

  /**
   * @brief Process a tetrahedral mesh file and output hexahedral mesh
   *
   * @param global_controller Reference to the global controller
   * @param input_file Path to input .mesh or .vtk file
   * @param output_file Path to output .mesh file
   * @param options Processing options
   * @return true if successful, false otherwise
   */
  static bool ProcessMesh(GlobalController& global_controller,
                         const std::string& input_file,
                         const std::string& output_file,
                         const Options& options = Options());

 private:
  static bool RunDeformationStage(GlobalController& gc, const Options& opts);
  static bool RunDecompositionStage(GlobalController& gc, const Options& opts);
  static bool RunDiscretizationStage(GlobalController& gc, const Options& opts);
  static bool RunHexahedralizationStage(GlobalController& gc, const Options& opts);

  static void WaitForOptimization(int max_seconds = 300);
};

}  // namespace hex
