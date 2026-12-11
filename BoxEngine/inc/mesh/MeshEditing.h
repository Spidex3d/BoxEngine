#pragma once
#include <glm/glm.hpp>
#include <cstddef>
#include <vector>   
#include "MeshData.h"
#include <cstdint>

#include "PipeSettings.h"

// this will be dedicated to editing of the mesh data, such as adding vertices, edges, faces, and other mesh editing operations.
struct EditVertex
{
    glm::vec3 position{ 0.0f };
};

struct EditEdge
{
    std::size_t vertexA = 0;
    std::size_t vertexB = 0;

	bool loose = false; // Indicates if the edge is not part of any face.
};

struct EditFace
{
    // Indices into MeshEditing::m_vertices.
    std::vector<std::size_t> vertices;

    // UV coordinate for each corner of this face.
    //
    // uvs[i] belongs to vertices[i].
    //
    // UVs are stored per face-corner rather than
    // per EditVertex because the same 3D vertex
    // may have different UV coordinates on
    // neighbouring faces.
    std::vector<glm::vec2> uvs;

    std::size_t materialIndex = 0;
};

enum class ShadingMode
{
    Flat,
    Smooth
};

class MeshEditing
{
public:
    MeshEditing() = default;

    void Clear();

    bool CreateCube();
    bool CreatePlane();

    bool CreateFromMeshData(const MeshData& meshData);


	bool CreatePyramid();
	bool CreateSphere(int sectors = 32, int stacks = 16);
	bool CreateIcoSphere(int recursionLevel = 2);
	bool CreateCapsule(int sectors = 32, int stacks = 8, float radius = 0.5f, float height = 2.0f); // use for player capsule
    bool CreateCylinder(int sectors = 32, int stacks = 1, float radius = 0.5f, float height = 1.0f);
	// ----------------------------------------- Pipes -----------------------------------------
    bool CreatePipe(int sectors = 32, float radius = 0.15f, float height = 2.0f, float wallThickness = 0.02f);
    bool CreatePipe(const PipeSettings& settings);
    bool CreatePipeBend(const PipeSettings& settings);

	bool CreateCone(int sectors = 32, float radius = 0.5f, float height = 1.0f, int stacks = 4);
	bool CreateTorus(int sides = 16, int rings = 32, float innerRadius = 0.2f, float outerRadius = 0.5f);

    

	// ----------------------------- Ecosystem Mesh Creation -----------------------------
	bool CreateFloor(float width, float depth, int subdivisionsX, int subdivisionsZ);
    //bool CreateRock(int rockSectors, int rockStacks, float rockRadius, float rockRoughness, std::uint32_t rockSeed, float rockFlattening);
    bool CreateRock(int rockSubdivisions, float rockRadius, float rockRoughness, std::uint32_t rockSeed, float rockFlattening, 
        float rockElongation, float rockAngularity, int flatFaceCount = 0, float cutDepth = 0.0f, bool randomFaceDirection = false);


    std::size_t GetVertexCount() const;
    std::size_t GetEdgeCount() const;
    std::size_t GetFaceCount() const;

    EditVertex& GetVertex(std::size_t index);
    const EditVertex& GetVertex(std::size_t index) const;

    EditEdge& GetEdge(std::size_t index);
    const EditEdge& GetEdge(std::size_t index) const;

    EditFace& GetFace(std::size_t index);
    const EditFace& GetFace(std::size_t index) const;

	// ########################################## Mesh Editing add vertex, face,  #########################################
    std::size_t AddVertex(const glm::vec3& position);

    std::size_t AddFace(const std::vector<std::size_t>& vertices);

    bool SetFace(std::size_t faceIndex, const std::vector<std::size_t>& vertices);

	// Add an edge, returns the index of the new edge or existing edge if it already exists. for free edges,
    // set loose to true. for edges that are part of a face, set loose to false.
	std::size_t AddEdge(std::size_t vertexA, std::size_t vertexB, bool loose = true); 

    bool RemoveFace(std::size_t faceIndex); // Remove a face

    // -------------------------------------
	// Shading mode
	// -------------------------------------

    void SetShadingMode(ShadingMode mode)
    {
        m_shadingMode = mode;
    }

    ShadingMode GetShadingMode() const
    {
        return m_shadingMode;
    }

    std::size_t FindMirroredEdge(std::size_t edgeIndex, int mirrorAxis, float tolerance = 0.001f) const;


	// -------------------------------------
	// Rebuild edges based on the current faces and vertices.
	// -------------------------------------

    void RebuildEdges();

	
    bool BuildRenderMesh(MeshData& meshData) const;

    const std::vector<EditVertex>& GetVertices() const;
    const std::vector<EditEdge>& GetEdges() const;
    const std::vector<EditFace>& GetFaces() const;
	

    
	std::vector<std::size_t>FindEdgeRing(std::size_t startEdgeIndex) const; // Finds an edge loop starting from a given edge index.
	std::vector<std::size_t>FindEdgeLoop(std::size_t startEdgeIndex) const; // Finds an edge loop starting from a given edge index.

private:
    float pi = 3.14159265358979323846f;

    std::vector<EditVertex> m_vertices;
    std::vector<EditEdge> m_edges;
    std::vector<EditFace> m_faces;

	// shading mode for the mesh, either flat or smooth.
    ShadingMode m_shadingMode = ShadingMode::Flat;

	std::size_t FindEdgeIndex(std::size_t vertexA, std::size_t vertexB) const; // Finds the index of an edge given its two vertex indices. Returns -1 if not found.

	bool FaceContainsEdge(const EditFace& face, std::size_t vertexA, std::size_t vertexB) const; // Checks if a given face contains an edge defined by two vertex indices.

};
