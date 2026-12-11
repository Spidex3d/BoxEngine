#pragma once
#include <rendering/Framebuffer.h>
#include <entity\Entity.h>
#include <glm/glm.hpp>
#include <rendering/Textures.h>
#include "lighting/Lighting.h"
#include <memory>
#include <vector>
#include <filesystem>

#include <runtime\Game.h>
#include <runtime\CharacterController.h>

#include <mesh/ParticleSystem/PlantPreview.h>
#include <mesh/ParticleSystem/GrassClump.h>
#include <mesh/ParticleSystem/ParticleSystemRender.h>


class Shader;
class Grid;
class Entity;
class Camera;
class Texture;
class Sky;
class Terrain;
class TerrainBrush;
class Water;
class GrassBlade;
class Render;

enum class TransformTool
{
    Select,
    Move,
    Rotate,
    Scale
};

enum class EngineMode
{
    Editor,
    Playing,
    Paused
};
// Terrain brush type for raising or lowering terrain ect;
enum class TerrainBrushType
{
	None,
    Raise,
    Lower,
    Smooth,
    Flatten,
    Noise,
    TexturePaint,
    ScatterSelect
};

class BoxEngine
{
public:
    BoxEngine();
    ~BoxEngine();

    BoxEngine(const BoxEngine&) = delete;
    BoxEngine& operator=(const BoxEngine&) = delete;

    bool Initialize();
    void Shutdown();

    void ResizeSceneViewport(int width, int height);

    void RenderScene();

    Camera& GetCamera();
    const Camera& GetCamera() const;

    GLuint GetSceneTexture() const;

    bool AddGrid(const glm::vec3& position, int halfSize, float spacing); 

    void SetGridVisible(bool visible);
    bool IsGridVisible() const;

    bool AddEditableCube(const glm::vec3& position = glm::vec3(0.0f));

    bool AddEditablePlane(const glm::vec3& position = glm::vec3(0.0f));
	bool AddEditableIcoSphere(const glm::vec3& position = glm::vec3(0.0f), int recursionLevel = 2);

	bool AddEditableCapsule(const glm::vec3& position = glm::vec3(0.0f), int sectors = 32, int stacks = 8, float radius = 0.5f, float height = 2.0f);

    bool AddEditableSphere(const glm::vec3& position);

	bool AddEditableCylinder(const glm::vec3& position = glm::vec3(0.0f), int sectors = 32, int stacks = 1, float radius = 0.5f, float height = 1.0f);
    
    bool AddEditablePipe(const glm::vec3& position = glm::vec3(0.0f), int sectors = 32, float radius = 0.15f, float height = 2.0f,
        float wallThickness = 0.02f);
    bool AddEditablePipe(const glm::vec3& position, const PipeSettings& settings
    );


    // -----------------------------------------------------------------
	// ------------------------- JoinEntities -------------------------
	//  -----------------------------------------------------------------

    Entity* JoinEntities(Entity* first, Entity* second);
    void AddSelectedEntity(int entityID);
    void ClearSelectedEntities();
    const std::vector<int>& GetSelectedEntityIDs() const;
    Entity* GetEntityByID(int entityID);

	// ------------------------- Ecosystem Meshes -------------------------
	// my floor function with subdivisions
	bool AddEditableFloor(const glm::vec3& position = glm::vec3(0.0f), float width = 10.0f, float depth = 10.0f, int subdivisionsX = 10, int subdivisionsZ = 10);
	
    bool AddEditableRock(const glm::vec3& position = glm::vec3(0.0f), float radius = 1.0f, int subdivisions = 2,
        float roughness = 0.22f, std::uint32_t seed = 1234, float flattening = 0.5f, float elongation = 1.0f,
        float angularity = 0.0f, int flatFaceCount = 0, float cutDepth = 0.0f, bool randomFaceDirection = false);

	// Add an editable terrain mesh to the scene with specified parameters
	bool AddEditableTerrain(const glm::vec3& position = glm::vec3(0.0f), int width = 10, int depth = 10, int subdivisionsX = 10, int subdivisionsZ = 10,
		float heightScale = 1.0f, std::uint32_t seed = 1234);

    // =====================================================
    // PARTICLE SYSTEM RENDERER
    // =====================================================

    ParticleSystemRender m_particleSystemRender;

    // grass
    Entity* AddEditableGrassClump(const MeshEditing& grassMesh, const glm::vec3& position);
	// new plant function for testing
    void SetPlantPreviewMode(PlantPreviewMode mode);

    //bool CreateTestGrassBlade();
    bool TogglePlantPreview();

    bool ApplyPlantPreviewSettings();
    
    // plant preview
    PlantPreview m_plantPreview; 

    // rocks

    // Saved rock's albedo texture.
    // Owned by BoxEngine::m_textures.
    GLuint m_smallRockAlbedoTexture = 0;


    // =====================================================
    // END OF PARTICLE SYSTEM RENDERER
    // =====================================================

	// Load a skybox from a folder containing the six images for the skybox faces
    bool LoadSkyBox(const std::string& folderPath);
    Sky& GetSky();
    const Sky& GetSky() const;

	// Load Terrain from a heightmap image file
    bool CreateTerrain();
    // Create a Surface Scatter modifier from
    // the currently selected terrain cells.
    bool AddTerrainScatterModifier();

    void UpdateTerrainBrush(const glm::vec3& position, float radius);

    void RaiseTerrain(const glm::vec3& worldPosition, float radius, float strength);

	void LowerTerrain(const glm::vec3& worldPosition, float radius, float strength);

    void SmoothTerrain(const glm::vec3& worldPosition, float radius, float strength);

    void FlattenTerrain(const glm::vec3& worldPosition, float radius, float strength, float targetHeight);

	void NoiseTerrain(const glm::vec3& worldPosition, float radius, float strength);

    void HideTerrainBrush();

    void SetTerrainBrushType(
        TerrainBrushType type)
    {
        m_terrainBrushType = type;
    }

    TerrainBrushType GetTerrainBrushType() const
    {
        return m_terrainBrushType;
    }

    void SetTerrainBrushSize(float size)
    {
        m_terrainBrushSize = size;
    }

    float GetTerrainBrushSize() const
    {
        return m_terrainBrushSize;
    }

    void SetTerrainBrushStrength(float strength)
    {
        m_terrainBrushStrength = strength;
    }

    float GetTerrainBrushStrength() const
    {
        return m_terrainBrushStrength;
    }

    
    bool HasTerrain() const
    {
        return m_terrain != nullptr;
    }

    Terrain& GetTerrain();
    const Terrain& GetTerrain() const;


    // --------------------------------------------------------------------------------------------------------------------------
    // ---------------------------------------------- Water ---------------===---------------------------------------------------
    // --------------------------------------------------------------------------------------------------------------------------

    void SetWaterHeight(float height);
    void SetWaterEnabled(bool enabled);
    
    bool IsWaterEnabled() const
    {
        return m_waterEnabled;
    }

    float GetWaterHeight() const
    {
        return m_waterHeight;
    }

	float GetWaveSpeed() const
	{
		return m_waveSpeed;
	}
	float GetWaveStrength() const
	{
		return m_waveStrength;
	}

    void SetWaveSpeed(float speed);

    void SetWaveStrength(float strength);

    float GetWaterSpecularPower() const
    {
        return m_waterSpecularPower;
    }

    void SetWaterSpecularPower(float power);



    void UpdateWater(float deltaTime);


    // --------------------------------------------------------------------------------------------------------------------------
	// ---------------------------------------------- Ecosystem Meshes End ------------------------------------------------------
	// --------------------------------------------------------------------------------------------------------------------------

	bool AddEditablePyramid(const glm::vec3& position = glm::vec3(0.0f));

	bool AddEditableCone(const glm::vec3& position = glm::vec3(0.0f), int sectors = 32, float radius = 0.5f, float height = 1.0f, int stacks = 4);

	bool AddEditableTorus(const glm::vec3& position = glm::vec3(0.0f), int sides = 16, int rings = 32, float innerRadius = 0.2f, float outerRadius = 0.5f);


	const std::vector<std::unique_ptr<Entity>>& GetEntities() const; // used to access the entities in the scene from the editor panels
    
    void SetSelectedEntity(int entityID);

    Entity* GetSelectedEntity();

    const Entity* GetSelectedEntity() const;

    int GetSelectedEntityID() const;

    void ClearSelectedEntity();

    bool RemoveEntity(int entityID);
    
    void PickEntity(const glm::vec3& rayOrigin, const glm::vec3& rayDirection);

    bool RaycastTerrain(const glm::vec3& rayOrigin, const glm::vec3& rayDirection, glm::vec3& outHitPosition);

    TransformTool m_activeTool = TransformTool::Move;

    GLuint LoadTexture(const std::string& path);

	Entity* AddImportedMesh(const std::string& name, const MeshData& meshData); // Add an imported mesh to the scene as an entity

    // ----------------------------------------
    // Lighting
    // ----------------------------------------

    Lighting& GetLighting()
    {
        return m_lighting;
    }

    const Lighting& GetLighting() const
    {
        return m_lighting;
    }
	// ----------------------------------------
	// Serialization
	// ----------------------------------------
    
    bool SaveScene(const std::filesystem::path& filePath);
    bool LoadScene(const std::filesystem::path& filePath);
    void NewScene();

	// ---------------------- End Serialization ----------------------
    
    // =========================================================================================================
	// ========================================== BOX RENDERER =================================================
    // =========================================================================================================

    bool StartFinalRender();
    void CancelFinalRender();

    bool IsFinalRendering() const;
    float GetFinalRenderProgress() const;

    double GetFinalRenderTime() const;

    // ============================================
    // BOX RENDERER LIGHTING
    // ============================================

    void SetRenderLightDirection(const glm::vec3& direction);

    glm::vec3 GetRenderLightDirection() const;

    void SetRenderLightIntensity(float intensity);
    float GetRenderLightIntensity() const;

    // --------------------------------------------------------------------------------------------------------------

	// ----------------------------------------
	// Game Engine
	// ----------------------------------------
    void StartPlayMode();
    void PausePlayMode();
    void StopPlayMode();

    bool IsPlaying() const
    {
        return m_engineMode == EngineMode::Playing;
    }

   
    Game& GetGame()
    {
        return m_game;
    }

    const Game& GetGame() const
    {
        return m_game;
    }
    
    // ----------------------------------------
    // Game Engine
    // ----------------------------------------
    Entity* CreateRuntimePlayer(const glm::vec3& position);

    bool PlayerCollidesAt(const glm::vec3& position, const Entity* ignoreEntity = nullptr);

    bool FindGround(const glm::vec3& position, float maxDistance, GroundHit& hit);

    bool CheckCharacterCollision(const glm::vec3& position, float radius, float halfHeight, CollisionHit& outHit);

    bool GetGroundHeightAt(const glm::vec3& position, float& outGroundY);

    void DestroyRuntimeEntity(Entity* entity);

	// ----------------------------------------
	// Collectible items
	// ----------------------------------------

    Entity* CreateRuntimeCollectible(const glm::vec3& position);
   



private:
    void RenderSelectedEntityOutline(const glm::mat4& view, const glm::mat4& projection); // RenderPreview the outline of the selected entity

	Texture m_defaultTexture; // The Default texture for loading and rendering, checkerboard texture. 

	std::vector<std::unique_ptr<Texture>> m_textures; // the main texture storage for the engine.


	// skybox
    std::unique_ptr<Sky> m_sky;
    std::unique_ptr<Shader> m_skyShader;

    // ============================================
    // SKYBOX SCENE RESTORATION
    // ============================================

    // Filename to select once the image is loaded.
    std::filesystem::path m_pendingSceneSkyPath;

    // True while a scene sky is waiting to be restored.
    bool m_restoreSceneSky = false;

	// Terrain
    std::unique_ptr<Terrain> m_terrain;
    std::unique_ptr<Shader> m_terrainShader;
	// Terrain brush for painting on the terrain
    std::unique_ptr<TerrainBrush> m_terrainBrush;
    std::unique_ptr<Shader> m_terrainBrushShader;
    TerrainBrushType m_terrainBrushType = TerrainBrushType::Raise;
    float m_terrainBrushSize = 5.0f;
    float m_terrainBrushStrength = 0.05f;
	

	// Water
    std::unique_ptr<Water> m_water;
    std::unique_ptr<Shader> m_waterShader;
    bool m_waterEnabled = false;
    float m_waterHeight = 0.0f;
	float m_waveSpeed = 0.30f;
	float m_waveStrength = 0.15f;
	float m_waterSpecularPower = 8.0f;

    // ============================================
    // Grass blade shader
    std::unique_ptr<Shader> m_grassBladeShader;
    // =====================================================
    // GRASS GPU INSTANCE CACHE
    // =====================================================

    // Last transformations uploaded to the GPU.
    std::vector<glm::mat4> m_cachedGrassMatrices;
	// Shared grass blade mesh for surface scattering.
    std::unique_ptr<GrassBlade> m_testGrassBlade;

    // Shared broken blade mesh for surface scattering.
    std::unique_ptr<GrassBlade> m_brokenGrassBlade;


    // Separate mesh and instance buffer for the preview clump.
    std::unique_ptr<GrassBlade> m_previewGrassBlade;

    // Broken blade used by Plant Preview.
    std::unique_ptr<GrassBlade> m_previewBrokenBlade;

    bool m_showPlantPreview = false;

    GrassClump m_testGrassClump;
   

    // End Test Objects
    // ============================================


    // ============================================
    // BOX RENDERER
    // ============================================

    std::unique_ptr<Render> m_boxRenderer;

    bool m_showFinalRender = false;

    // Default directional light.
    glm::vec3 m_renderLightDirection{ -0.5f, 1.0f, 0.7f };
    float m_renderLightIntensity = 1.0f;

private:
    Framebuffer m_sceneFramebuffer;

	std::unique_ptr<Shader> m_sceneShader;      // for rendering the scene entities
	std::unique_ptr<Shader> m_outlineShader;    // for rendering the outline of the selected entity

	// Grid rendering for the editor
	std::unique_ptr<Shader> m_gridShader;       // for rendering the editor grid
	std::unique_ptr<Grid> m_grid; // for the editor grid not an entity
	bool m_gridVisible = true; // for the editor grid visibility

public:
	

	std::vector<std::unique_ptr<Entity>> m_entities; // for the editable cubes and other entities
    
    std::unique_ptr<Camera> m_camera;

    int m_nextEntityID = 0;

	int m_selectedEntityID = -1; // used to track the selected entity in the editor panels

	std::vector<int> m_selectedEntityIDs; // used to track the selected entities in the editor panels for multi-selection

    const std::string checkerboardPath = m_defaultTexture.GetSourcePath().string();
	std::string m_defaultTexturePath; // The default texture path for the checkerboard texture for save and load purposes

	// piking helper function to check if a ray intersects an AABB in world space
    bool RayIntersectsAABB(
        const glm::vec3& rayOriginWorld,
        const glm::vec3& rayDirectionWorld,
        const glm::mat4& modelMatrix,
        const glm::vec3& aabbMinLocal,
        const glm::vec3& aabbMaxLocal,
        float& outDistanceWorld) const;

    // ----------------------------------------
	// Lighting
	// ----------------------------------------
	Lighting m_lighting; // Lighting system for the scene

private:

	// ----------------------------------------
	// Game Engine
	// ----------------------------------------
        EngineMode m_engineMode = EngineMode::Editor;

        Game m_game;
};


