#pragma once
#include <cstddef>
#include <vector>
#include <string>
#include <cstdint>
#include <glm/glm.hpp>
// used to define the type of modifier and its parameters
// this will let know which modifier is being used so we can display the correct UI and apply the correct logic to the mesh data

enum class ParticleScatterType
{
    Grass,
    Rocks,
    Trees,
    CustomMesh
};
// =====================================================
// INDIVIDUAL PARTICLE SCATTER ENTRY
// =====================================================

struct ScatterEntry
{
    // Name displayed in the Particle System panel
    std::string name = "New Particle";

    // Category
    ParticleScatterType type =
        ParticleScatterType::Grass;

    // Enable or disable this individual entry
    //bool enabled = true;
    bool enabled = false;

    // Number of clumps per square metre
    float density = 10.0f;

    // Variation
    float minScale = 0.8f;
    float maxScale = 1.2f;

    float minRotation = 0.0f;
    float maxRotation = 360.0f;

    // Independent random distribution
    std::uint32_t seedOffset = 0;

    // Which asset to scatter
    // 0 = Fine Grass
    // 1 = Meadow Grass
    // 2 = Wild Grass
    int assetID = 0;

    // =====================================================
    // GROWTH DIRECTION
    // =====================================================

    // 0.0 = Vertical growth
    // 0.5 = Partially follows the surface
    // 1.0 = Fully aligned with surface normal
    float surfaceAlignment = 0.0f;

    // =====================================================
    // GRASS CLUMP SETTINGS
    // =====================================================

    // Number of blades per clump
    int bladeCount = 7;

    // Maximum distance from clump centre (metres)
    float bladeSpread = 0.035f;

    // Percentage of broken blades in each clump.
    // 0 = none, 100 = all blades broken.
    float brokenBladePercentage = 15.0f;

    // =====================================================
    // GRASS BLADE SHAPE
    // =====================================================

    // How much the blade curves towards its tip.
    float bladeCurvature = 0.035f;

    // Depth of the central V-shaped groove.
    float bladeConcavity = 0.0015f;

    // Position where the blade bends over.
    // 0.0 = base, 1.0 = tip.
    float bladeBreakPosition = 0.80f;

    // Angle of the broken section in degrees.
    float bladeBreakAngle = 125.0f;

    // Individual blade height variation
    float minBladeHeight = 0.8f;
    float maxBladeHeight = 1.2f;

    // Individual blade width variation
    float minBladeWidth = 0.8f;
    float maxBladeWidth = 1.2f;

    // Outward tilt
    float minBladeTilt = 5.0f;
    float maxBladeTilt = 25.0f;

    // ========================================
    // ROCK SCATTER SETTINGS
    // ========================================

    // Number of rocks on each selected face.
    int rockCount = 4;


};

struct ParticleScatterData
{
    // =================================================
   // NEW MULTI-PARTICLE SYSTEM
   // =================================================

   // Every entry represents one grass, rock,
   // plant or other particle asset.
    std::vector<ScatterEntry> entries;

    // Overall seed for this modifier
    std::uint32_t seed = 12345;

    // Selected faces shared by all entries
    std::vector<std::size_t> faceIndices;

    // ============================================
    // TERRAIN SURFACE SCATTER
    // ============================================

    // Selected terrain cells belonging to this modifier.
    // Each glm::ivec2 stores a grid X and Z coordinate.
    std::vector<glm::ivec2> terrainCells;

    // Maximum permitted surface slope
    float maxSlope = 45.0f;

    // =================================================
    // LEGACY SETTINGS
    // Keep these until the new renderer is working.
    // =================================================

    ParticleScatterType type =
        ParticleScatterType::Grass;

    int count = 100;

    float minScale = 0.8f;
    float maxScale = 1.2f;

    float randomRotation = 360.0f;

    // Rock positioning relative to the surface.
    // Positive = above the surface.
    // Negative = below the surface.
    float rockSurfaceOffset = 0.0f;

    // Extra distance between rocks and grass.
    float grassClearance = 0.03f;

    
};





// =====================================================
// Modelling operation type
// =====================================================

enum class ModifierType
{
    None,

    // Destructive modelling operations
    Extrude,
    Inset,
	RoundInset,
    LoopCut,
    Bevel,
    Bridge,
    Merge,
    DeleteFace,

    // Non-destructive modifiers
    Mirror,
    Subdivision,
    Solidify,
    Array,
    Scatter
};
enum class LastOperationType
{
    None,
    Extrude,
    Inset,
	RoundInset,
	LoopCut,
    Bevel
};


// =====================================================
// Axis
// =====================================================

enum class ModifierAxis
{
    None,
    X,
    Y,
    Z
};


// ============================================
// MIRROR SELECTION SETTINGS
// ============================================

struct MirrorModifierData
{
    ModifierAxis axis = ModifierAxis::X;

    float tolerance = 0.001f;
};


// =====================================================
// Extrude
// =====================================================

struct ExtrudeModifierData
{
    std::size_t faceIndex = 0;

    ModifierAxis axis = ModifierAxis::None;

    float extrudeAmount = 0.0f;
};


// =====================================================
// Inset Data
// =====================================================

struct InsetModifierData
{
    std::size_t faceIndex = 0;

    float insetAmount = 0.0f;
};
// =====================================================
// Round Inset Data
// =====================================================

struct RoundInsetModifierData
{
	std::size_t faceIndex = 0;
	float insetAmount = 0.0f;
	int segments = 1;
	float roundness = 0.5f;
};

// ====================================================
// LoopCut
// ====================================================

struct LoopCutModifierData
{
    std::size_t edgeIndex = 0;

    float cutAmount = 0.5f;
};

// ====================================================
// Bevel
// ====================================================

struct BevelModifierData
{
    std::size_t edgeIndex = 0;
    float width = 0.1f;
    //std::size_t segments = 1;
    int segments = 1;
    float profile = 0.5f;
};

// =====================================================
// Generic modifier / operation data
// =====================================================

struct ModifierData
{
    ModifierType type = ModifierType::None;

	bool modEnabled = true; // whether the modifier is enabled or not

    ExtrudeModifierData extrude;

    InsetModifierData inset;

    // New Particle Scatter
    ParticleScatterData scatter;

	// New Mirror Modifier
    MirrorModifierData mirror;

    
};

// ----------------------------------------------------------------
// Particle system modifier data
// ----------------------------------------------------------------

