#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>
#include <string>
#include <array>
#include <cstdint>

#include <mesh/modifiers/ModifierData.h>

class Shader;

struct TerrainImage
{
	GLuint textureID;
	std::string path;
};

// ============================================
// SAVED TERRAIN WATER SETTINGS
// ============================================

struct TerrainWaterSettings
{
	bool enabled = false;

	float height = 0.0f;
	float waveSpeed = 0.30f;
	float waveStrength = 0.15f;
	float specularPower = 8.0f;

	// True when settings were read from a V2 file.
	bool hasWaterSettings = false;
};


class Terrain
{
public:


	// =====================================================
	// TERRAIN MODIFIERS
	// =====================================================

	std::vector<ModifierData>& GetModifiers()
	{
		return m_modifiers;
	}

	const std::vector<ModifierData>& GetModifiers() const
	{
		return m_modifiers;
	}

	int GetSelectedModifierIndex() const
	{
		return m_selectedModifierIndex;
	}

	void SetSelectedModifierIndex(int index)
	{
		m_selectedModifierIndex = index;
	}

	// =====================================================
	// END TERRAIN MODIFIERS
	// =====================================================



		
	bool Initialize();

	// build a terrain vertex array object
	bool GenerateTerrainMesh(); 

	// Render the terrain mesh
	void RenderTerrain(Shader& shader, const glm::mat4& view, const glm::mat4& projection);

	float GetHeightAt(int x, int z) const;

	// Load terrain textures from a folder and return a vector of TerrainImage
	std::vector<TerrainImage> LoadTerrainTextureFromFolder(const std::string& folderPath);

	// update the terrain texture with a new texture, and save the new texture to the terrain folder
	unsigned int loadSaveTerrainTexture(const std::string& terrainPath);

	// update the terrain mesh with new width, depth, and scale values
	void ReloadTerrainMeshFromFile(const std::string& heightmapPath);


	// ============================================
    // TERRAIN SAVE / LOAD
    // ============================================

	bool SaveHeightMap(const std::string& filePath, const TerrainWaterSettings& water) const;

	bool LoadHeightMap(const std::string& filePath, TerrainWaterSettings& water);


	//bool SaveHeightMap(const std::string& filePath) const;
	//bool LoadHeightMap(const std::string& filePath);


	// Set the position of the terrain in world space
	void SetPosition(
		const glm::vec3& position)
	{
		m_position = position;
	}

	const glm::vec3& GetPosition() const
	{
		return m_position;
	}

	const std::vector<float>& GetHeightMap() const
	{
		return m_heightMap;
	}

	bool GetHeightAtWorldPosition(
		float worldX,
		float worldZ,
		float& outHeight) const;

	bool Raycast(
		const glm::vec3& rayOrigin,
		const glm::vec3& rayDirection,
		glm::vec3& outHitPosition) const;

	void RaiseTerrain(const glm::vec3& worldPosition, float radius,	float strength);

	void LowerTerrain(const glm::vec3& worldPosition, float radius, float strength);

	void SmoothTerrain(const glm::vec3& worldPosition, float radius, float strength);

	void FlattenTerrain(const glm::vec3& worldPosition,	float radius, float strength, float targetHeight);

	void NoiseTerrain(const glm::vec3& worldPosition, float radius, float strength);

	// ============================================
	// TERRAIN SCATTER SELECTION
	// ============================================


// ============================================
// TERRAIN SCATTER SELECTION
// ============================================

// Paint multiple cells inside a circular brush.
	void PaintScatterSelection(const glm::vec3& worldPosition,
		float radius, bool addSelection = true);

	// Remove all selected cells.
	void ClearScatterSelection();

	// Get selected terrain cells.
	const std::vector<glm::ivec2>&
		GetSelectedScatterCells() const
	{
		return m_selectedScatterCells;
	}

	// Get the four world-space corners of a cell.
	bool GetScatterCellCorners(
		int cellX,
		int cellZ,
		std::array<glm::vec3, 4>& corners
	) const;




	void UpdateMeshFromHeightMap();


	// Find the terrain cell at a world position.
// Returns false when the position is outside the terrain.
	bool GetCellAtWorldPosition(const glm::vec3& worldPosition, int& outCellX, int& outCellZ) const;

	void SetRockSlopeStart(float value)
	{
		m_rockSlopeStart = value;
	}

	void SetRockSlopeEnd(float value)
	{
		m_rockSlopeEnd = value;
	}

	void SetDirtHeightStart(float value)
	{
		m_dirtHeightStart = value;
	}

	void SetDirtHeightEnd(float value)
	{
		m_dirtHeightEnd = value;
	}

	void SetDirtAmount(float value)
	{
		m_dirtAmount = value;
	}

	void SetTextureTiling(float value)
	{
		m_textureTiling = value;
	}

	void SetRockNormalStrength(float value)
	{
		m_rockNormalStrength = value;
	}

	float GetRockNormalStrength() const
	{
		return m_rockNormalStrength;
	}

	void SetDirtNormalStrength(float value)
	{
		m_dirtNormalStrength = value;
	}

	float GetDirtNormalStrength() const
	{
		return m_dirtNormalStrength;
	}

	void SetGrassNormalStrength(float value)
	{
		m_grassNormalStrength = value;
	}

	float GetGrassNormalStrength() const
	{
		return m_grassNormalStrength;
	}

	void Destroy();

	// Getters for terrain mesh data
	const std::vector<float>& GetVertices() const { return m_vertices; }
	const std::vector<unsigned int>& GetIndices() const { return m_indices; }

	int GetHeightMapWidth() const
	{
		return heightmapWidth;
	}

	int GetHeightMapHeight() const
	{
		return heightmapHeight;
	}



private:
	//GLuint m_VAO, m_VBO, m_EBO;
	GLuint m_VAO = 0;
	GLuint m_VBO = 0;
	GLuint m_EBO = 0;


	// =====================================================
	// TERRAIN MODIFIER STORAGE
	// =====================================================

	std::vector<ModifierData> m_modifiers;

	int m_selectedModifierIndex = -1;
	// =====================================================

	std::vector<float> m_vertices;
	std::vector<unsigned int> m_indices;

	std::vector<float> m_heightMap;


	glm::vec3 m_position = glm::vec3(0.0f);

	int heightmapWidth = 0;
	int heightmapHeight = 0;
	int heightmapChannels = 0;
	
	// texturemap
	int textureMapWidth = 0;
	int textureMapHeight = 0;
	int textureMapChannels = 0;
	// texture IDs for the terrain textures
	unsigned int m_terrainTexture = 0;
	unsigned int m_grassTexture = 0;
	unsigned int m_rockTexture = 0;
	unsigned int m_dirtTexture = 0;

	// normal map texture ID for the terrain
	unsigned int m_rockNormalTexture = 0;
	unsigned int m_dirtNormalTexture = 0;
	unsigned int m_grassNormalTexture = 0;

	// Selected grid cells (X, Z).
	std::vector<glm::ivec2> m_selectedScatterCells;

	// Lookup mask prevents duplicate selection.
	std::vector<std::uint8_t> m_scatterSelectionMask;

	int rez = 1;
	int numStrips = 0;
	int vertsPerStrip = 0;

	float m_rockSlopeStart = 0.30f;
	float m_rockSlopeEnd = 0.65f;
	float m_dirtHeightStart = 0.0f;
	float m_dirtHeightEnd = 8.0f;
	float m_dirtAmount = 0.8f;
	float m_textureTiling = 32.0f;
	float m_rockNormalStrength = 0.35f;
	float m_dirtNormalStrength = 0.35f;
	float m_grassNormalStrength = 0.35f;





};
