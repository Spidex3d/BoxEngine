#include <mesh\MeshEditing.h>
#include <miniBoxLog.h>
#include <cmath>
#include <tools\EdgeEditController.h>
#include <algorithm>
#include <random>
#include <glm\gtc\constants.hpp>
#include <unordered_map>
#include <cfloat>
#include <array>
#include <limits>




namespace
{
    // =====================================================
    // HASH FUNCTION
    // =====================================================

    std::uint32_t RockHash(std::uint32_t value)
    {
        value ^= value >> 16;
        value *= 0x7FEB352Du;
        value ^= value >> 15;
        value *= 0x846CA68Bu;
        value ^= value >> 16;

        return value;
    }

    // =====================================================
    // GRADIENT DIRECTION
    // =====================================================

    glm::vec3 RockGradient(
        int x,
        int y,
        int z,
        std::uint32_t seed)
    {
        std::uint32_t hash = RockHash(
            static_cast<std::uint32_t>(x) * 73856093u ^
            static_cast<std::uint32_t>(y) * 19349663u ^
            static_cast<std::uint32_t>(z) * 83492791u ^
            seed
        );

        static const glm::vec3 gradients[] =
        {
            { 1, 1, 0 }, { -1, 1, 0 },
            { 1,-1, 0 }, { -1,-1, 0 },

            { 1, 0, 1 }, { -1, 0, 1 },
            { 1, 0,-1 }, { -1, 0,-1 },

            { 0, 1, 1 }, { 0,-1, 1 },
            { 0, 1,-1 }, { 0,-1,-1 }
        };

        return glm::normalize(
            gradients[hash % 12]
        );
    }

    // =====================================================
    // SMOOTH INTERPOLATION
    // =====================================================

    float RockFade(float t)
    {
        return t * t * t *
            (t * (t * 6.0f - 15.0f) + 10.0f);
    }

    // =====================================================
    // 3D GRADIENT NOISE
    // =====================================================

    float RockGradientNoise(
        const glm::vec3& p,
        std::uint32_t seed)
    {
        const glm::vec3 cell = glm::floor(p);
        const glm::vec3 local = p - cell;

        const int x = static_cast<int>(cell.x);
        const int y = static_cast<int>(cell.y);
        const int z = static_cast<int>(cell.z);

        const glm::vec3 fade(
            RockFade(local.x),
            RockFade(local.y),
            RockFade(local.z)
        );

        float values[2][2][2];

        for (int dz = 0; dz < 2; ++dz)
        {
            for (int dy = 0; dy < 2; ++dy)
            {
                for (int dx = 0; dx < 2; ++dx)
                {
                    const glm::vec3 gradient =
                        RockGradient(
                            x + dx,
                            y + dy,
                            z + dz,
                            seed
                        );

                    const glm::vec3 offset =
                        local - glm::vec3(
                            static_cast<float>(dx),
                            static_cast<float>(dy),
                            static_cast<float>(dz)
                        );

                    values[dx][dy][dz] =
                        glm::dot(gradient, offset);
                }
            }
        }

        const float x00 = glm::mix(
            values[0][0][0],
            values[1][0][0],
            fade.x
        );

        const float x10 = glm::mix(
            values[0][1][0],
            values[1][1][0],
            fade.x
        );

        const float x01 = glm::mix(
            values[0][0][1],
            values[1][0][1],
            fade.x
        );

        const float x11 = glm::mix(
            values[0][1][1],
            values[1][1][1],
            fade.x
        );

        const float y0 = glm::mix(
            x00,
            x10,
            fade.y
        );

        const float y1 = glm::mix(
            x01,
            x11,
            fade.y
        );

        return glm::mix(
            y0,
            y1,
            fade.z
        );
    }

    // =====================================================
    // MULTI-OCTAVE ROCK NOISE
    // =====================================================

    float RockNoise(
        const glm::vec3& p,
        std::uint32_t seed)
    {
        float noise = 0.0f;
        float amplitude = 1.0f;
        float frequency = 1.6f;
        float totalAmplitude = 0.0f;

        constexpr int octaves = 4;

        for (int i = 0; i < octaves; ++i)
        {
            noise += RockGradientNoise(
                p * frequency,
                seed + static_cast<std::uint32_t>(i) * 1013u
            ) * amplitude;

            totalAmplitude += amplitude;

            amplitude *= 0.5f;
            frequency *= 2.0f;
        }

        return totalAmplitude > 0.0f
            ? noise / totalAmplitude
            : 0.0f;
    }
}


void MeshEditing::Clear()
{
    m_vertices.clear();
    m_edges.clear();
    m_faces.clear();
}

bool MeshEditing::CreateCube()
{
    Clear();

    m_shadingMode = ShadingMode::Flat;

    // 8 logical cube corners.
    m_vertices =
    {
        {{-0.5f, -0.5f,  0.5f}}, // 0 front bottom left
        {{ 0.5f, -0.5f,  0.5f}}, // 1 front bottom right
        {{ 0.5f,  0.5f,  0.5f}}, // 2 front top right
        {{-0.5f,  0.5f,  0.5f}}, // 3 front top left

        {{-0.5f, -0.5f, -0.5f}}, // 4 back bottom left
        {{ 0.5f, -0.5f, -0.5f}}, // 5 back bottom right
        {{ 0.5f,  0.5f, -0.5f}}, // 6 back top right
        {{-0.5f,  0.5f, -0.5f}}  // 7 back top left
    };

    // 12 real modelling edges.
    m_edges =
    {
        // Front
        {0, 1},
        {1, 2},
        {2, 3},
        {3, 0},

        // Back
        {4, 5},
        {5, 6},
        {6, 7},
        {7, 4},

        // Front to back
        {0, 4},
        {1, 5},
        {2, 6},
        {3, 7}
    };

    // 6 quad faces.
    m_faces =
    {
        {{0, 1, 2, 3}}, // Front
        {{5, 4, 7, 6}}, // Back

        {{4, 0, 3, 7}}, // Left
        {{1, 5, 6, 2}}, // Right

        {{3, 2, 6, 7}}, // Top
        {{4, 5, 1, 0}}  // Bottom

    };
              

    return
        m_vertices.size() == 8 &&
        m_edges.size() == 12 &&
        m_faces.size() == 6;
}
// plane creation
bool MeshEditing::CreatePlane()
{
    Clear();

    m_shadingMode = ShadingMode::Flat;


    // 4 logical plane corners.
    m_vertices =
    {
        {{-0.5f, 0.0f, -0.5f}}, // 0 bottom left
        {{ 0.5f, 0.0f, -0.5f}}, // 1 bottom right
        {{ 0.5f, 0.0f,  0.5f}}, // 2 top right
        {{-0.5f, 0.0f,  0.5f}}  // 3 top left
    };
    // 4 real modelling edges.
    m_edges =
    {
        {0, 1},
        {1, 2},
        {2, 3},
        {3, 0}
    };
    // Single quad face.
    m_faces =
    {
        //{{0, 1, 2, 3}}
        {{0, 3, 2, 1}}
    };
    return
        m_vertices.size() == 4 &&
        m_edges.size() == 4 &&
		m_faces.size() == 1;
}

// ----------------------------- Ecosystem Creation -------------------------
// ----------------------------- Floor Creation -----------------------------
// --------------------------------------------------------------------------
 // I need to implement this function to create a floor mesh with the given width, depth,
 // and subdivisions. For now, I will return false to indicate that it is not yet implemented.
 // call mesh.CreateFloor(20.0f, 20.0f, 20, 20);
bool MeshEditing::CreateFloor(float width, float depth, int subdivisionsX, int subdivisionsZ)
{
    Clear();

    // A terrain-like floor is normally smooth shaded.
    // Change this to Flat if you want each quad to have
    // an independent flat normal.
    m_shadingMode = ShadingMode::Flat;

    if (width <= 0.0f ||
        depth <= 0.0f ||
        subdivisionsX < 1 ||
        subdivisionsZ < 1)
    {
        BOX_LOG_ERROR(
            "MeshEditing::CreateFloor: "
            "Invalid floor dimensions or subdivisions"
        );

        return false;
    }

    const std::size_t verticesX =
        static_cast<std::size_t>(subdivisionsX) + 1;

    const std::size_t verticesZ =
        static_cast<std::size_t>(subdivisionsZ) + 1;

    const float halfWidth =
        width * 0.5f;

    const float halfDepth =
        depth * 0.5f;

    const float stepX =
        width /
        static_cast<float>(subdivisionsX);

    const float stepZ =
        depth /
        static_cast<float>(subdivisionsZ);

    // Convert a grid coordinate into a vertex index.
    auto VertexIndex =
        [verticesX](std::size_t x, std::size_t z)
    {
        return z * verticesX + x;
    };

    // -------------------------------------------------
    // CREATE GRID VERTICES
    // -------------------------------------------------
    //
    // The floor is centered around the origin.
    //
    // x goes from -width / 2 to +width / 2
    // z goes from -depth / 2 to +depth / 2
    // y starts at zero and can be changed later
    // to sculpt the terrain.
    // -------------------------------------------------

    m_vertices.reserve(
        verticesX * verticesZ
    );

    for (std::size_t z = 0;
        z < verticesZ;
        ++z)
    {
        for (std::size_t x = 0;
            x < verticesX;
            ++x)
        {
            const float worldX =
                -halfWidth +
                static_cast<float>(x) * stepX;

            const float worldZ =
                -halfDepth +
                static_cast<float>(z) * stepZ;

            AddVertex(
                glm::vec3(
                    worldX,
                    0.0f,
                    worldZ
                )
            );
        }
    }

    // -------------------------------------------------
    // CREATE QUAD FACES
    // -------------------------------------------------
    //
    // Each cell is one editable quad.
    //
    // Winding:
    //
    // bottom-left -> top-left -> top-right -> bottom-right
    //
    // This matches the winding used by CreatePlane()
    // and produces an upward-facing normal.
    // -------------------------------------------------

    m_faces.reserve(
        static_cast<std::size_t>(subdivisionsX) *
        static_cast<std::size_t>(subdivisionsZ)
    );

    for (int z = 0;
        z < subdivisionsZ;
        ++z)
    {
        for (int x = 0;
            x < subdivisionsX;
            ++x)
        {
            const std::size_t bottomLeft =
                VertexIndex(
                    static_cast<std::size_t>(x),
                    static_cast<std::size_t>(z)
                );

            const std::size_t topLeft =
                VertexIndex(
                    static_cast<std::size_t>(x),
                    static_cast<std::size_t>(z + 1)
                );

            const std::size_t topRight =
                VertexIndex(
                    static_cast<std::size_t>(x + 1),
                    static_cast<std::size_t>(z + 1)
                );

            const std::size_t bottomRight =
                VertexIndex(
                    static_cast<std::size_t>(x + 1),
                    static_cast<std::size_t>(z)
                );

            AddFace(
                {
                    bottomLeft,
                    topLeft,
                    topRight,
                    bottomRight
                }
            );
        }
    }

    // Build all unique edges from the quad faces.
    // This creates shared edges between neighboring faces.
    RebuildEdges();

    BOX_LOG_INFO(
        "Created editable floor. "
        << "Width="
        << width
        << " Depth="
        << depth
        << " SubdivisionsX="
        << subdivisionsX
        << " SubdivisionsZ="
        << subdivisionsZ
        << " Vertices="
        << GetVertexCount()
        << " Edges="
        << GetEdgeCount()
        << " Faces="
        << GetFaceCount()
    );

    return
        GetVertexCount() ==
        verticesX * verticesZ &&
        GetFaceCount() ==
        static_cast<std::size_t>(subdivisionsX) *
        static_cast<std::size_t>(subdivisionsZ) &&
        !m_edges.empty();
}

// ----------------------------- Rock Creation -----------------------------
//bool MeshEditing::CreateRock(int rockSubdivisions, float rockRadius, float rockRadius, float rockRoughness, std::uint32_t rockSeed, float rockFlattening)
bool MeshEditing::CreateRock(int rockSubdivisions, float rockRadius, float rockRoughness, std::uint32_t rockSeed, float rockFlattening,
    float rockElongation, float rockAngularity, int flatFaceCount, float cutDepth, bool randomFaceDirection)

{
    // -------------------------------------------------
   // Create IcoSphere base mesh
   // -------------------------------------------------

    if (!CreateIcoSphere(rockSubdivisions))
    {
        BOX_LOG_ERROR(
            "MeshEditing::CreateRock: "
            "Failed to create IcoSphere"
        );

        return false;
    }

    // Rocks start flat shaded.
    m_shadingMode = ShadingMode::Flat;

    rockElongation = glm::clamp(rockElongation, 0.25f, 4.0f);

    rockAngularity = glm::clamp(rockAngularity, 0.0f, 1.0f);

    // -------------------------------------------------
    // Scale IcoSphere to requested rock radius
    //
    // CreateIcoSphere() has a radius of 0.5.
    // Therefore radius 1.0 requires a scale of 2.0.
    // -------------------------------------------------

    const float radiusScale = rockRadius / 0.5f;


    for (EditVertex& vertex : m_vertices)
    {
        // Direction from the IcoSphere centre.
        const glm::vec3 direction =
            glm::normalize(vertex.position);

        // ================================================
        // PROCEDURAL ROUGHNESS
        // ================================================

        const float noise = RockNoise(
            direction,
            rockSeed
        );

        const float distortion =
            1.0f + noise * rockRoughness;

        // ================================================
        // ANGULARITY
        // ================================================
        // Intersect the radial direction with an
        // imaginary collection of planar rock faces.
        // Blending this radius with the sphere radius
        // produces increasingly faceted shapes.

        const glm::vec3 planes[] =
        {
            { 1.0f,  0.0f,  0.0f },
            {-1.0f,  0.0f,  0.0f },
            { 0.0f,  1.0f,  0.0f },
            { 0.0f, -1.0f,  0.0f },
            { 0.0f,  0.0f,  1.0f },
            { 0.0f,  0.0f, -1.0f },

            glm::normalize(glm::vec3(1,  1,  1)),
            glm::normalize(glm::vec3(-1,  1,  1)),
            glm::normalize(glm::vec3(1, -1,  1)),
            glm::normalize(glm::vec3(1,  1, -1)),

            glm::normalize(glm::vec3(-1, -1,  1)),
            glm::normalize(glm::vec3(-1,  1, -1)),
            glm::normalize(glm::vec3(1, -1, -1)),
            glm::normalize(glm::vec3(-1, -1, -1))
        };

        float angularRadius = 2.0f;

        for (const glm::vec3& plane : planes)
        {
            const float projection =
                glm::dot(direction, plane);

            if (projection > 0.001f)
            {
                // Distance to the supporting plane.
                const float distance =
                    0.85f / projection;

                angularRadius = glm::min(
                    angularRadius,
                    distance
                );
            }
        }

        const float shapeFactor = glm::mix(
            1.0f,
            angularRadius,
            rockAngularity
        );

        // ================================================
        // FINAL ROCK SHAPE
        // ================================================

        vertex.position *=
            radiusScale * distortion * shapeFactor;

        // Elongation along the X axis.
        vertex.position.x *= rockElongation;

        // Slight natural depth compression.
        vertex.position.z *= 0.95f;

        // Vertical flattening.
        vertex.position.y *=
            (1.0f - rockFlattening);
    }

    // =====================================================
    // CREATE LARGE FLAT ROCK FACES
    // =====================================================

    flatFaceCount = std::clamp(flatFaceCount, 0, 4);
    cutDepth = glm::clamp(cutDepth, 0.0f, 0.45f);

    // Fixed cutting directions.
    // The first one creates the side-facing cut
    // that we liked in the previous test.
    const std::array<glm::vec3, 4> fixedNormals =
    {
        glm::normalize(glm::vec3(1.0f, 0.20f, 0.15f)),
        glm::normalize(glm::vec3(0.20f, 1.0f, 0.15f)),
        glm::normalize(glm::vec3(0.15f, 0.20f, 1.0f)),
        glm::normalize(glm::vec3(-0.85f, 0.30f, -0.40f))
    };

    // Deterministic random directions.
    std::mt19937 rng(rockSeed ^ 0x5A17C9E3u);

    std::uniform_real_distribution<float> random01(
        0.0f, 1.0f
    );

    constexpr float PI = 3.14159265358979323846f;

    for (int faceIndex = 0;
        faceIndex < flatFaceCount;
        ++faceIndex)
    {
        glm::vec3 planeNormal = fixedNormals[faceIndex];

        // ---------------------------------------------
        // Random plane direction
        // ---------------------------------------------

        if (randomFaceDirection)
        {
            const float angle =
                random01(rng) * 2.0f * PI;

            const float y =
                random01(rng) * 2.0f - 1.0f;

            const float horizontal =
                std::sqrt(std::max(
                    0.0f,
                    1.0f - y * y
                ));

            planeNormal = glm::vec3(
                std::cos(angle) * horizontal,
                y,
                std::sin(angle) * horizontal
            );
        }

        // ---------------------------------------------
        // Find the rock's extent along the normal
        // ---------------------------------------------

        float maxDistance =
            std::numeric_limits<float>::lowest();

        float minDistance =
            std::numeric_limits<float>::max();

        for (const EditVertex& vertex : m_vertices)
        {
            const float distance =
                glm::dot(
                    vertex.position,
                    planeNormal
                );

            maxDistance = std::max(
                maxDistance,
                distance
            );

            minDistance = std::min(
                minDistance,
                distance
            );
        }

        // ---------------------------------------------
        // Calculate the cutting plane
        // ---------------------------------------------

        const float rockExtent =
            maxDistance - minDistance;

        if (rockExtent <= 0.00001f)
            continue;

        const float planeDistance =
            maxDistance - rockExtent * cutDepth;

        // ---------------------------------------------
        // Flatten vertices outside the plane
        // ---------------------------------------------

        for (EditVertex& vertex : m_vertices)
        {
            const float distance =
                glm::dot(
                    vertex.position,
                    planeNormal
                );

            if (distance > planeDistance)
            {
                vertex.position -=
                    planeNormal *
                    (distance - planeDistance);
            }
        }
    }



    //// Direction of our imaginary cutting plane.
    //// This produces a slightly angled flat face.
    //const glm::vec3 planeNormal = glm::normalize(
    //    glm::vec3(1.0f, 0.20f, 0.15f)
    //);

    //// Find the outermost extent of the rock along
    //// the cutting plane direction.
    //float maxDistance = -FLT_MAX;
    //float minDistance = FLT_MAX;

    //for (const EditVertex& vertex : m_vertices)
    //{
    //    const float distance =
    //        glm::dot(vertex.position, planeNormal);

    //    maxDistance = glm::max(maxDistance, distance);
    //    minDistance = glm::min(minDistance, distance);
    //}

    //// How deeply the plane cuts into the rock.
    //// Higher angularity creates a larger flat face.
    ////const float cutDepth = glm::mix(0.0f, 0.40f, rockAngularity);

    //const float planeDistance =
    //    maxDistance -
    //    (maxDistance - minDistance) * cutDepth;

    //// Project any vertices outside the plane
    //// directly onto the flat surface.
    //for (EditVertex& vertex : m_vertices)
    //{
    //    const float distance =
    //        glm::dot(vertex.position, planeNormal);

    //    if (distance > planeDistance)
    //    {
    //        vertex.position -=
    //            planeNormal * (distance - planeDistance);
    //    }
    //}


    

    BOX_LOG_INFO(
        "Created IcoSphere based rock. "
        << "Subdivisions=" << rockSubdivisions
        << " Radius=" << rockRadius
        << " Roughness=" << rockRoughness
        << " Seed=" << rockSeed
        << " Flattening=" << rockFlattening
        << " Vertices=" << GetVertexCount()
        << " Edges=" << GetEdgeCount()
        << " Faces=" << GetFaceCount()
    );

    return
        !m_vertices.empty() &&
        !m_edges.empty() &&
        !m_faces.empty();
}


// ----------------------------- End of Ecosystem Creation -----------------------------


bool MeshEditing::CreateFromMeshData(const MeshData& meshData)
{
    Clear();

    m_shadingMode = ShadingMode::Flat;


    // -------------------------------------------------
    // Validate source mesh
    // -------------------------------------------------

    if (meshData.vertices.empty())
    {
        BOX_LOG_ERROR(
            "MeshEditing::CreateFromMeshData: "
            "Mesh has no vertices"
        );

        return false;
    }


    if (meshData.faces.empty())
    {
        BOX_LOG_ERROR(
            "MeshEditing::CreateFromMeshData: "
            "Mesh has no logical faces"
        );

        return false;
    }


    // -------------------------------------------------
    // COPY LOGICAL VERTICES
    // -------------------------------------------------

    m_vertices.reserve(
        meshData.vertices.size()
    );


    for (const MeshVertex& vertex :
        meshData.vertices)
    {
        AddVertex(
            vertex.position
        );
    }


    // -------------------------------------------------
    // COPY LOGICAL FACES
    // -------------------------------------------------

    m_faces.reserve(
        meshData.faces.size()
    );


    for (const LogicalFace& sourceFace : meshData.faces)
    {
        if (sourceFace.vertexIndices.size() < 3)
        {
            continue;
        }


        bool validFace = true;


        for (const std::size_t vertexIndex :
        sourceFace.vertexIndices)
        {
            if (vertexIndex >=
                m_vertices.size())
            {
                validFace = false;
                break;
            }
        }


        if (!validFace)
        {
            BOX_LOG_ERROR(
                "MeshEditing::CreateFromMeshData: "
                "Face contains invalid vertex index"
            );

            Clear();

            return false;
        }


        AddFace(
            sourceFace.vertexIndices
        );
    }


    // -------------------------------------------------
    // BUILD EDITABLE EDGES
    // -------------------------------------------------

    RebuildEdges();


    BOX_LOG_INFO(
        "Created editable mesh from MeshData. "
        << "Vertices="
        << GetVertexCount()
        << " Edges="
        << GetEdgeCount()
        << " Faces="
        << GetFaceCount()
    );


    return
        !m_vertices.empty() &&
        !m_edges.empty() &&
        !m_faces.empty();
}


 


bool MeshEditing::CreatePyramid()
{
	Clear();

    m_shadingMode = ShadingMode::Flat;


    m_vertices =
        {
        {{-0.5f, 0.0f, -0.5f}}, // 0 bottom left
        {{ 0.5f, 0.0f, -0.5f}}, // 1 bottom right
        {{ 0.5f, 0.0f,  0.5f}}, // 2 top right
        {{-0.5f, 0.0f,  0.5f}}, // 3 top left
        {{ 0.0f, 1.0f,  0.0f}}  // 4 apex
	};
    m_edges =
    {
        {0, 1},
        {1, 2},
        {2, 3},
        {3, 0},
        {0, 4},
        {1, 4},
        {2, 4},
        {3, 4}
	};
    m_faces =
    {
    {{1, 0, 4}}, // Front
    {{2, 1, 4}}, // Right
    {{3, 2, 4}}, // Back
    {{0, 3, 4}}, // Left
    {{0, 1, 2,3}} // Bottom correct
	};

    return
        m_vertices.size() == 5 &&
        m_edges.size() == 8 &&
		m_faces.size() == 5;
}

bool MeshEditing::CreateSphere(
    int sectors,
    int stacks)
{
    Clear();

    //-------------------------------------------------
    // Set default shading mode to smooth for spheres.
    // -------------------------------------------------
    m_shadingMode = ShadingMode::Smooth;

    if (sectors < 3)
    {
        sectors = 3;
    }

    if (stacks < 2)
    {
        stacks = 2;
    }


    constexpr float radius =
        0.5f;


    // =================================================
    // TOP POLE
    // =================================================

    const std::size_t topPole =
        AddVertex(
            glm::vec3(
                0.0f,
                radius,
                0.0f
            )
        );


    // =================================================
    // INTERMEDIATE RINGS
    //
    // We deliberately do NOT duplicate the UV seam.
    //
    // This is modelling topology rather than
    // render topology, so the first and last vertex
    // of each ring are connected using modulo.
    // =================================================

    for (int stack = 1;
        stack < stacks;
        ++stack)
    {
        const float stackAngle =
            glm::half_pi<float>() -
            static_cast<float>(stack) *
            glm::pi<float>() /
            static_cast<float>(stacks);


        const float ringRadius =
            radius *
            std::cos(stackAngle);


        const float y =
            radius *
            std::sin(stackAngle);


        for (int sector = 0;
            sector < sectors;
            ++sector)
        {
            const float sectorAngle =
                static_cast<float>(sector) *
                glm::two_pi<float>() /
                static_cast<float>(sectors);


            const float x =
                ringRadius *
                std::cos(sectorAngle);


            const float z =
                ringRadius *
                std::sin(sectorAngle);


            AddVertex(
                glm::vec3(
                    x,
                    y,
                    z
                )
            );
        }
    }


    // =================================================
    // BOTTOM POLE
    // =================================================

    const std::size_t bottomPole =
        AddVertex(
            glm::vec3(
                0.0f,
                -radius,
                0.0f
            )
        );


    // =================================================
    // TOP CAP
    // =================================================

    const std::size_t firstRing =
        1;


    for (int sector = 0;
        sector < sectors;
        ++sector)
    {
        const int next =
            (sector + 1) %
            sectors;


        const std::size_t currentVertex =
            firstRing +
            static_cast<std::size_t>(
                sector
                );


        const std::size_t nextVertex =
            firstRing +
            static_cast<std::size_t>(
                next
                );


        AddFace(
            {
                topPole,
                nextVertex,
                currentVertex
            }
        );
    }


    // =================================================
    // MIDDLE QUADS
    // =================================================

    const int ringCount =
        stacks - 1;


    for (int ring = 0;
        ring < ringCount - 1;
        ++ring)
    {
        const std::size_t upperRing =
            1 +
            static_cast<std::size_t>(
                ring * sectors
                );


        const std::size_t lowerRing =
            upperRing +
            static_cast<std::size_t>(
                sectors
                );


        for (int sector = 0;
            sector < sectors;
            ++sector)
        {
            const int next =
                (sector + 1) %
                sectors;


            const std::size_t upperA =
                upperRing +
                static_cast<std::size_t>(
                    sector
                    );


            const std::size_t upperB =
                upperRing +
                static_cast<std::size_t>(
                    next
                    );


            const std::size_t lowerA =
                lowerRing +
                static_cast<std::size_t>(
                    sector
                    );


            const std::size_t lowerB =
                lowerRing +
                static_cast<std::size_t>(
                    next
                    );


            AddFace(
                {
                    upperA,
                    upperB,
                    lowerB,
                    lowerA
                }
            );
        }
    }


    // =================================================
    // BOTTOM CAP
    // =================================================

    const std::size_t lastRing =
        1 +
        static_cast<std::size_t>(
            (ringCount - 1) *
            sectors
            );


    for (int sector = 0;
        sector < sectors;
        ++sector)
    {
        const int next =
            (sector + 1) %
            sectors;


        const std::size_t currentVertex =
            lastRing +
            static_cast<std::size_t>(
                sector
                );


        const std::size_t nextVertex =
            lastRing +
            static_cast<std::size_t>(
                next
                );


        AddFace(
            {
                currentVertex,
                nextVertex,
                bottomPole
            }
        );
    }
    

    // =================================================
    // BUILD EDITABLE EDGES
    // =================================================

    RebuildEdges();


    BOX_LOG_INFO(
        "Created editable sphere. "
        << "Sectors="
        << sectors
        << " Stacks="
        << stacks
        << " Vertices="
        << GetVertexCount()
        << " Edges="
        << GetEdgeCount()
        << " Faces="
        << GetFaceCount()
    );


    return
        !m_vertices.empty() &&
        !m_edges.empty() &&
        !m_faces.empty();
}
// ----------------------------- IcoSphere Creation -----------------------------

bool MeshEditing::CreateIcoSphere(int recursionLevel)
{
    Clear();

    m_shadingMode = ShadingMode::Flat;

    if (recursionLevel < 0)
    {
        recursionLevel = 0;
    }

    if (recursionLevel > 5)
    {
        BOX_LOG_WARNING("MeshEditing::CreateIcoSphere: " "Recursion level too high, clamping to 5");

        recursionLevel = 5;
    }

    constexpr float radius = 0.5f;

    // -------------------------------------------------
    // CREATE 12 BASE ICOSAHEDRON VERTICES
    // -------------------------------------------------
    //
    // Golden ratio based construction - three
    // orthogonal "golden rectangles".
    // -------------------------------------------------

    const float goldenRatio =
        (1.0f + std::sqrt(5.0f)) * 0.5f;

    std::vector<glm::vec3> baseVertices =
    {
        { -1.0f,  goldenRatio, 0.0f },
        {  1.0f,  goldenRatio, 0.0f },
        { -1.0f, -goldenRatio, 0.0f },
        {  1.0f, -goldenRatio, 0.0f },

        { 0.0f, -1.0f,  goldenRatio },
        { 0.0f,  1.0f,  goldenRatio },
        { 0.0f, -1.0f, -goldenRatio },
        { 0.0f,  1.0f, -goldenRatio },

        {  goldenRatio, 0.0f, -1.0f },
        {  goldenRatio, 0.0f,  1.0f },
        { -goldenRatio, 0.0f, -1.0f },
        { -goldenRatio, 0.0f,  1.0f }
    };

    // Normalize each base vertex onto the sphere
    // and add it as an editable vertex.
    for (const glm::vec3& position : baseVertices)
    {
        AddVertex(
            glm::normalize(position) * radius
        );
    }

    // -------------------------------------------------
    // 20 BASE TRIANGLE FACES
    // -------------------------------------------------

    struct Triangle
    {
        std::size_t a;
        std::size_t b;
        std::size_t c;
    };

    std::vector<Triangle> triangles =
    {
        { 0, 11, 5 },
        { 0, 5, 1 },
        { 0, 1, 7 },
        { 0, 7, 10 },
        { 0, 10, 11 },

        { 1, 5, 9 },
        { 5, 11, 4 },
        { 11, 10, 2 },
        { 10, 7, 6 },
        { 7, 1, 8 },

        { 3, 9, 4 },
        { 3, 4, 2 },
        { 3, 2, 6 },
        { 3, 6, 8 },
        { 3, 8, 9 },

        { 4, 9, 5 },
        { 2, 4, 11 },
        { 6, 2, 10 },
        { 8, 6, 7 },
        { 9, 8, 1 }
    };

    // -------------------------------------------------
    // SUBDIVISION
    // -------------------------------------------------
    //
    // Each subdivision step splits every triangle into
    // four smaller triangles by inserting a new vertex
    // at the midpoint of each edge, then projecting it
    // back onto the sphere.
    //
    // A midpoint cache avoids creating duplicate
    // vertices along shared edges.
    // -------------------------------------------------

    std::unordered_map<std::uint64_t, std::size_t>midpointCache;

    // Combine two vertex indices into a single cache
    // key regardless of order.
    auto MakeEdgeKey =
        [](std::size_t first, std::size_t second) -> std::uint64_t
    {
        std::size_t low = std::min(first, second);
        std::size_t high = std::max(first, second);

        return (static_cast<std::uint64_t>(low) << 32) |
            static_cast<std::uint64_t>(high);
    };

    auto GetMidpointVertex =
        [&](std::size_t first, std::size_t second) -> std::size_t
    {
        const std::uint64_t key =
            MakeEdgeKey(first, second);

        const auto existing =
            midpointCache.find(key);

        if (existing != midpointCache.end())
        {
            return existing->second;
        }

        const glm::vec3 midpoint =
            (m_vertices[first].position +
                m_vertices[second].position) * 0.5f;

        const glm::vec3 projected =
            glm::normalize(midpoint) * radius;

        const std::size_t newIndex =
            AddVertex(projected);

        midpointCache[key] = newIndex;

        return newIndex;
    };

    for (int level = 0; level < recursionLevel; ++level)
    {
        std::vector<Triangle> subdivided;
        subdivided.reserve(triangles.size() * 4);

        for (const Triangle& triangle : triangles)
        {
            const std::size_t ab =
                GetMidpointVertex(triangle.a, triangle.b);

            const std::size_t bc =
                GetMidpointVertex(triangle.b, triangle.c);

            const std::size_t ca =
                GetMidpointVertex(triangle.c, triangle.a);

            subdivided.push_back({ triangle.a, ab, ca });
            subdivided.push_back({ triangle.b, bc, ab });
            subdivided.push_back({ triangle.c, ca, bc });
            subdivided.push_back({ ab, bc, ca });
        }

        triangles = std::move(subdivided);
    }

    // -------------------------------------------------
    // ADD FINAL FACES
    // -------------------------------------------------

    m_faces.reserve(triangles.size());

    for (const Triangle& triangle : triangles)
    {
        AddFace(
            {
                triangle.a,
                triangle.b,
                triangle.c
            }
        );
    }

    // -------------------------------------------------
    // BUILD EDITABLE EDGES
    // -------------------------------------------------

    RebuildEdges();

    BOX_LOG_INFO(
        "Created editable icosphere. "
        << "RecursionLevel="
        << recursionLevel
        << " Vertices="
        << GetVertexCount()
        << " Edges="
        << GetEdgeCount()
        << " Faces="
        << GetFaceCount()
    );

    return
        !m_vertices.empty() &&
        !m_edges.empty() &&
        !m_faces.empty();
}
// --------------------------------------- End of IcoSphere Creation ---------------------------------------


// ---------------------------------------
// Capsule Creation use for are player character
// ---------------------------------------
bool MeshEditing::CreateCapsule(int sectors, int stacks, float radius, float height)
{
    Clear();

    m_shadingMode = ShadingMode::Flat;

    if (sectors < 3)
    {
        sectors = 3;
    }

    if (stacks < 1)
    {
        stacks = 1;
    }

    if (radius <= 0.0f ||
        height <= 0.0f)
    {
        BOX_LOG_ERROR(
            "MeshEditing::CreateCapsule: "
            "Invalid radius or height"
        );

        return false;
    }

    // A capsule cannot be shorter than its two hemispheres.
    // If height is less than 2 * radius, make it sphere-like.
    const float minimumHeight =
        radius * 2.0f;

    if (height < minimumHeight)
    {
        BOX_LOG_WARNING(
            "MeshEditing::CreateCapsule: "
            "Height is smaller than the capsule diameter. "
            "Clamping height to 2 * radius."
        );

        height = minimumHeight;
    }

    const float halfHeight =
        height * 0.5f;

    // The distance from the origin to the centre of
    // either hemispherical end.
    //
    // Example:
    //
    // total height = 2.0
    // radius       = 0.5
    // cylinder     = 1.0
    //
    const float hemisphereCenterOffset =
        halfHeight - radius;

    const float cylinderHeight =
        hemisphereCenterOffset * 2.0f;

    const float twoPi =
        2.0f * pi;

    // Each ring contains one vertex per sector.
    std::vector<std::vector<std::size_t>> rings;

    rings.reserve(
        static_cast<std::size_t>(stacks * 2 + 2)
    );

    // -------------------------------------------------
    // BOTTOM POLE
    // -------------------------------------------------

    const std::size_t bottomPole =
        AddVertex(
            glm::vec3(
                0.0f,
                -halfHeight,
                0.0f
            )
        );

    // -------------------------------------------------
    // BOTTOM HEMISPHERE
    // -------------------------------------------------
    //
    // The final ring of this section is the bottom
    // equator of the cylindrical body.
    // -------------------------------------------------

    for (int stack = 1;
        stack <= stacks;
        ++stack)
    {
        const float angle =
            -glm::half_pi<float>() +
            static_cast<float>(stack) *
            glm::half_pi<float>() /
            static_cast<float>(stacks);

        const float ringRadius =
            radius * std::cos(angle);

        const float y =
            -hemisphereCenterOffset +
            radius * std::sin(angle);

        std::vector<std::size_t> ring;

        ring.reserve(
            static_cast<std::size_t>(sectors)
        );

        for (int sector = 0;
            sector < sectors;
            ++sector)
        {
            const float sectorAngle =
                static_cast<float>(sector) *
                twoPi /
                static_cast<float>(sectors);

            const float x =
                ringRadius *
                std::cos(sectorAngle);

            const float z =
                ringRadius *
                std::sin(sectorAngle);

            ring.push_back(
                AddVertex(
                    glm::vec3(
                        x,
                        y,
                        z
                    )
                )
            );
        }

        rings.push_back(
            std::move(ring)
        );
    }

    // -------------------------------------------------
    // CYLINDRICAL BODY
    // -------------------------------------------------
    //
    // The bottom hemisphere already created the
    // bottom equator ring. Create the top equator
    // ring only when the capsule has a cylindrical
    // section.
    // -------------------------------------------------

    if (cylinderHeight > 0.000001f)
    {
        std::vector<std::size_t> topEquatorRing;

        topEquatorRing.reserve(
            static_cast<std::size_t>(sectors)
        );

        for (int sector = 0;
            sector < sectors;
            ++sector)
        {
            const float sectorAngle =
                static_cast<float>(sector) *
                twoPi /
                static_cast<float>(sectors);

            const float x =
                radius *
                std::cos(sectorAngle);

            const float z =
                radius *
                std::sin(sectorAngle);

            topEquatorRing.push_back(
                AddVertex(
                    glm::vec3(
                        x,
                        hemisphereCenterOffset,
                        z
                    )
                )
            );
        }

        rings.push_back(
            std::move(topEquatorRing)
        );
    }

    // -------------------------------------------------
    // TOP HEMISPHERE
    // -------------------------------------------------
    //
    // The top pole is added separately after the final
    // curved ring.
    // -------------------------------------------------

    for (int stack = 1;
        stack < stacks;
        ++stack)
    {
        const float angle =
            static_cast<float>(stack) *
            glm::half_pi<float>() /
            static_cast<float>(stacks);

        const float ringRadius =
            radius * std::cos(angle);

        const float y =
            hemisphereCenterOffset +
            radius * std::sin(angle);

        std::vector<std::size_t> ring;

        ring.reserve(
            static_cast<std::size_t>(sectors)
        );

        for (int sector = 0;
            sector < sectors;
            ++sector)
        {
            const float sectorAngle =
                static_cast<float>(sector) *
                twoPi /
                static_cast<float>(sectors);

            const float x =
                ringRadius *
                std::cos(sectorAngle);

            const float z =
                ringRadius *
                std::sin(sectorAngle);

            ring.push_back(
                AddVertex(
                    glm::vec3(
                        x,
                        y,
                        z
                    )
                )
            );
        }

        rings.push_back(
            std::move(ring)
        );
    }

    // -------------------------------------------------
    // TOP POLE
    // -------------------------------------------------

    const std::size_t topPole =
        AddVertex(
            glm::vec3(
                0.0f,
                halfHeight,
                0.0f
            )
        );

    // -------------------------------------------------
    // BOTTOM CAP
    // -------------------------------------------------
    //
    // Reverse order produces an outward-facing
    // downward normal.
    // -------------------------------------------------

    if (!rings.empty())
    {
        const std::vector<std::size_t>& bottomRing =
            rings.front();

        for (int sector = 0;
            sector < sectors;
            ++sector)
        {
            const int nextSector =
                (sector + 1) % sectors;

            AddFace(
                {
                    bottomPole,
                    bottomRing[
                        static_cast<std::size_t>(sector)
                    ],
                    bottomRing[
                        static_cast<std::size_t>(nextSector)
                    ]
                }
            );
        }
    }

    // -------------------------------------------------
    // CONNECT ALL RINGS
    // -------------------------------------------------
    //
    // Every neighbouring pair of rings creates
    // sectors quad faces.
    // -------------------------------------------------

    for (std::size_t ringIndex = 0;
        ringIndex + 1 < rings.size();
        ++ringIndex)
    {
        const std::vector<std::size_t>& lowerRing =
            rings[ringIndex];

        const std::vector<std::size_t>& upperRing =
            rings[ringIndex + 1];

        for (int sector = 0;
            sector < sectors;
            ++sector)
        {
            const int nextSector =
                (sector + 1) % sectors;

            const std::size_t lowerCurrent =
                lowerRing[
                    static_cast<std::size_t>(sector)
                ];

            const std::size_t lowerNext =
                lowerRing[
                    static_cast<std::size_t>(nextSector)
                ];

            const std::size_t upperCurrent =
                upperRing[
                    static_cast<std::size_t>(sector)
                ];

            const std::size_t upperNext =
                upperRing[
                    static_cast<std::size_t>(nextSector)
                ];

            // Outward-facing winding.
            AddFace(
                {
                    lowerCurrent,
                    upperCurrent,
                    upperNext,
                    lowerNext
                }
            );
        }
    }

    // -------------------------------------------------
    // TOP CAP
    // -------------------------------------------------
    //
    // Reverse order produces an outward-facing
    // upward normal.
    // -------------------------------------------------

    if (!rings.empty())
    {
        const std::vector<std::size_t>& topRing =
            rings.back();

        for (int sector = 0;
            sector < sectors;
            ++sector)
        {
            const int nextSector =
                (sector + 1) % sectors;

            AddFace(
                {
                    topPole,
                    topRing[
                        static_cast<std::size_t>(nextSector)
                    ],
                    topRing[
                        static_cast<std::size_t>(sector)
                    ]
                }
            );
        }
    }

    // -------------------------------------------------
    // BUILD UNIQUE EDITABLE EDGES
    // -------------------------------------------------

    RebuildEdges();

    BOX_LOG_INFO(
        "Created editable capsule. "
        << "Sectors="
        << sectors
        << " Stacks="
        << stacks
        << " Radius="
        << radius
        << " Height="
        << height
        << " Vertices="
        << GetVertexCount()
        << " Edges="
        << GetEdgeCount()
        << " Faces="
        << GetFaceCount()
    );

    return
        !m_vertices.empty() &&
        !m_edges.empty() &&
        !m_faces.empty();
}
// -------------------------------------------- End of Capsule Creation --------------------------------------------


// ############################################## Mesh Editing create cylinder  #########################################
bool MeshEditing::CreateCylinder(int sectors, int stacks, float radius, float height)
{
    Clear();

    m_shadingMode = ShadingMode::Flat;

    if (sectors < 3)
    {
        sectors = 3;
    }

    if (stacks < 1)
    {
        stacks = 1;
    }

    if (radius <= 0.0f ||
        height <= 0.0f)
    {
        BOX_LOG_ERROR(
            "MeshEditing::CreateCylinder: "
            "Invalid radius or height"
        );

        return false;
    }

    const float halfHeight =
        height * 0.5f;


    // =================================================
    // CREATE HORIZONTAL RINGS
    //
    // stacks = 1  -> 2 rings
    // stacks = 2  -> 3 rings
    // stacks = 4  -> 5 rings
    // =================================================

    for (int stack = 0;
        stack <= stacks;
        ++stack)
    {
        const float t =
            static_cast<float>(stack) /
            static_cast<float>(stacks);

        const float y =
            -halfHeight +
            t * height;


        for (int sector = 0;
            sector < sectors;
            ++sector)
        {
            const float angle =
                static_cast<float>(sector) *
                2.0f *
                pi /
                static_cast<float>(sectors);

            const float x =
                std::cos(angle) *
                radius;

            const float z =
                std::sin(angle) *
                radius;

            AddVertex(
                glm::vec3(
                    x,
                    y,
                    z
                )
            );
        }
    }


    // =================================================
    // CREATE SIDE QUADS
    // =================================================

    for (int stack = 0;
        stack < stacks;
        ++stack)
    {
        const std::size_t lowerRing =
            static_cast<std::size_t>(
                stack * sectors
                );

        const std::size_t upperRing =
            static_cast<std::size_t>(
                (stack + 1) * sectors
                );


        for (int sector = 0;
            sector < sectors;
            ++sector)
        {
            const int next =
                (sector + 1) %
                sectors;


            const std::size_t bottomA =
                lowerRing +
                static_cast<std::size_t>(
                    sector
                    );

            const std::size_t bottomB =
                lowerRing +
                static_cast<std::size_t>(
                    next
                    );

            const std::size_t topA =
                upperRing +
                static_cast<std::size_t>(
                    sector
                    );

            const std::size_t topB =
                upperRing +
                static_cast<std::size_t>(
                    next
                    );


            // Outward winding.
            AddFace(
                {
                    bottomA,
                    topA,
                    topB,
                    bottomB
                }
            );
        }
    }


    // =================================================
    // TOP CAP
    // =================================================

    std::vector<std::size_t>
        topFace;

    topFace.reserve(
        sectors
    );

    const std::size_t topRing =
        static_cast<std::size_t>(
            stacks * sectors
            );


    // Reverse order so normal points +Y.
    for (int sector = sectors - 1;
        sector >= 0;
        --sector)
    {
        topFace.push_back(
            topRing +
            static_cast<std::size_t>(
                sector
                )
        );
    }

    AddFace(
        topFace
    );


    // =================================================
    // BOTTOM CAP
    // =================================================

    std::vector<std::size_t>
        bottomFace;

    bottomFace.reserve(
        sectors
    );


    // Forward order so normal points -Y.
    for (int sector = 0;
        sector < sectors;
        ++sector)
    {
        bottomFace.push_back(
            static_cast<std::size_t>(
                sector
                )
        );
    }

    AddFace(
        bottomFace
    );


    // =================================================
    // EDGES
    // =================================================

    RebuildEdges();


    BOX_LOG_INFO(
        "Created editable cylinder. "
        << "Sectors="
        << sectors
        << " Stacks="
        << stacks
        << " Vertices="
        << GetVertexCount()
        << " Edges="
        << GetEdgeCount()
        << " Faces="
        << GetFaceCount()
    );


    return
        !m_vertices.empty() &&
        !m_faces.empty();
}

// ---------------------------------------------- End of Cylinder Creation ----------------------------------------------

// =====================================================
// CREATE STRAIGHT HOLLOW PIPE
// =====================================================

bool MeshEditing::CreatePipe(
    int sectors,
    float radius,
    float height,
    float wallThickness)
{
    PipeSettings settings;

    settings.sectors = sectors;
    settings.radius = radius;
    settings.length = height;
    settings.wallThickness = wallThickness;

    return CreatePipe(settings);
}

// =====================================================
// CREATE PROCEDURAL PIPE WITH OPTIONAL FLANGES
// =====================================================

bool MeshEditing::CreatePipe(const PipeSettings& settings)
{
    // Redirect curved pipes to the bend generator.

    if (settings.type != PipeType::Straight)
    {
        return CreatePipeBend(settings);
    }

    const int sectors =
        std::clamp(settings.sectors, 3, 128);

    const float radius = settings.radius;

    const float height = settings.length;

    const float wallThickness =
        settings.wallThickness;

    const float flangeRadius =
        settings.flangeRadius;

    const float flangeThickness =
        settings.flangeThickness;

    const bool topFlange =
        settings.topFlange;

    const bool bottomFlange =
        settings.bottomFlange;

    // =================================================
    // VALIDATE PIPE DIMENSIONS
    // =================================================

    if (!std::isfinite(radius) ||
        !std::isfinite(height) ||
        !std::isfinite(wallThickness) ||
        radius <= 0.0f ||
        height <= 0.0f ||
        wallThickness <= 0.0f ||
        wallThickness >= radius)
    {
        BOX_LOG_ERROR(
            "CreatePipe: Invalid pipe dimensions"
        );

        return false;
    }

    // =================================================
    // VALIDATE FLANGE DIMENSIONS
    // =================================================

    if (topFlange || bottomFlange)
    {
        const int flangeCount =
            static_cast<int>(topFlange) +
            static_cast<int>(bottomFlange);

        if (!std::isfinite(flangeRadius) ||
            !std::isfinite(flangeThickness) ||
            flangeRadius <= radius ||
            flangeThickness <= 0.0f ||
            flangeThickness * flangeCount >= height)
        {
            BOX_LOG_ERROR(
                "CreatePipe: Invalid flange dimensions"
            );

            return false;
        }
    }

    Clear();

    m_shadingMode = ShadingMode::Flat;

    const float halfHeight =
        height * 0.5f;

    const float innerRadius =
        radius - wallThickness;

    const float uvRadius =
        (topFlange || bottomFlange)
        ? flangeRadius
        : radius;

    // =================================================
    // PIPE CROSS-SECTION PROFILE
    // =================================================

    struct PipeProfilePoint
    {
        float radius;
        float y;
    };

    std::vector<PipeProfilePoint> profile;

    // Start at the bottom of the inner wall.

    profile.push_back(
        { innerRadius, -halfHeight }
    );

    // =================================================
    // BOTTOM FLANGE
    // =================================================

    if (bottomFlange)
    {
        profile.push_back(
            { flangeRadius, -halfHeight }
        );

        profile.push_back(
            {
                flangeRadius,
                -halfHeight + flangeThickness
            }
        );

        profile.push_back(
            {
                radius,
                -halfHeight + flangeThickness
            }
        );
    }
    else
    {
        profile.push_back(
            { radius, -halfHeight }
        );
    }

    // =================================================
    // TOP FLANGE
    // =================================================

    if (topFlange)
    {
        profile.push_back(
            {
                radius,
                halfHeight - flangeThickness
            }
        );

        profile.push_back(
            {
                flangeRadius,
                halfHeight - flangeThickness
            }
        );

        profile.push_back(
            { flangeRadius, halfHeight }
        );
    }
    else
    {
        profile.push_back(
            { radius, halfHeight }
        );
    }

    // Finish at the top of the inner wall.

    profile.push_back(
        { innerRadius, halfHeight }
    );

    // =================================================
    // CREATE ALL VERTEX RINGS
    // =================================================

    std::vector<std::size_t> rings;

    rings.reserve(profile.size());

    for (const PipeProfilePoint& point : profile)
    {
        rings.push_back(m_vertices.size());

        for (int i = 0; i < sectors; ++i)
        {
            const float angle =
                static_cast<float>(i) *
                2.0f * pi /
                static_cast<float>(sectors);

            AddVertex(
                glm::vec3(
                    std::cos(angle) * point.radius,
                    point.y,
                    std::sin(angle) * point.radius
                )
            );
        }
    }

    // =================================================
    // CONNECT ALL RINGS
    // =================================================

    for (std::size_t ring = 0;
        ring < rings.size();
        ++ring)
    {
        const std::size_t nextRing =
            (ring + 1) % rings.size();

        const PipeProfilePoint& pointA =
            profile[ring];

        const PipeProfilePoint& pointB =
            profile[nextRing];

        // =================================================
        // DETERMINE FLANGE MATERIAL
        // =================================================

        // The bottom flange consists of the first
        // three profile sections.

        const bool isBottomFlange =
            bottomFlange &&
            ring < 3;

        // The top flange consists of the three sections
        // immediately before the inner wall.

        const bool isTopFlange =
            topFlange &&
            ring >= rings.size() - 4 &&
            ring < rings.size() - 1;

        // Determine which material slot this surface uses.

        const std::size_t materialIndex =
            (isBottomFlange || isTopFlange) ? 1 : 0;



        // Determine the type of surface.

        const bool planarSurface =
            pointA.y == pointB.y;

        const bool innerSurface =
            !planarSurface &&
            pointB.y < pointA.y;

        const bool upwardFacing =
            pointB.radius < pointA.radius;

        // Vertical texture coordinates.

        const float v0 =
            (pointA.y + halfHeight) / height;

        const float v1 =
            (pointB.y + halfHeight) / height;

        for (int i = 0; i < sectors; ++i)
        {
            const int next =
                (i + 1) % sectors;

            const float u0 =
                static_cast<float>(i) / sectors;

            const float u1 =
                static_cast<float>(i + 1) / sectors;

            const std::size_t a =
                rings[ring] + i;

            const std::size_t b =
                rings[nextRing] + i;

            const std::size_t c =
                rings[nextRing] + next;

            const std::size_t d =
                rings[ring] + next;

            // Create an editable quad.

            const std::size_t faceIndex =
                AddFace({ a, b, c, d });

            EditFace& face =
                m_faces[faceIndex];

            // =========================================
            // PLANAR UV MAPPING
            // Used for rims and flange shoulders.
            // =========================================

            if (planarSurface)
            {
                for (std::size_t index :
                face.vertices)
                {
                    const glm::vec3& p =
                        m_vertices[index].position;

                    const float u =
                        0.5f +
                        p.x / (uvRadius * 2.0f);

                    const float v =
                        upwardFacing
                        ? 0.5f -
                        p.z / (uvRadius * 2.0f)
                        : 0.5f +
                        p.z / (uvRadius * 2.0f);

                    face.uvs.emplace_back(u, v);
                }
            }

            // =========================================
            // INNER WALL UV MAPPING
            // =========================================

            else if (innerSurface)
            {
                face.uvs =
                {
                    { u0, v0 },
                    { u0, v1 },
                    { u1, v1 },
                    { u1, v0 }
                };
            }

            // =========================================
            // OUTER WALL UV MAPPING
            // =========================================

            else
            {
                face.uvs =
                {
                    { 1.0f - u0, v0 },
                    { 1.0f - u0, v1 },
                    { 1.0f - u1, v1 },
                    { 1.0f - u1, v0 }
                };
            }

            // Default material for now.
            // Assign pipe body or flange material.

            face.materialIndex = materialIndex;
            //face.materialIndex = 0;
        }
    }

    // =================================================
    // REBUILD EDITABLE EDGES
    // =================================================

    RebuildEdges();

    BOX_LOG_INFO(
        "Created procedural pipe. "
        << "Sectors=" << sectors
        << " Rings=" << rings.size()
        << " Vertices=" << GetVertexCount()
        << " Edges=" << GetEdgeCount()
        << " Faces=" << GetFaceCount()
    );

    return
        !m_vertices.empty() &&
        !m_faces.empty() &&
        !m_edges.empty();
}

// =====================================================
// CREATE PROCEDURAL PIPE BEND WITH OPTIONAL FLANGES
// =====================================================

bool MeshEditing::CreatePipeBend(
    const PipeSettings& settings)
{
    const int sectors =
        std::clamp(settings.sectors, 3, 128);

    const int bendSegments =
        std::clamp(settings.bendSegments, 2, 128);

    const float radius = settings.radius;

    const float wallThickness =
        settings.wallThickness;

    const float bendRadius =
        settings.bendRadius;

    const float flangeRadius =
        settings.flangeRadius;

    const float flangeThickness =
        settings.flangeThickness;

    const bool startFlange =
        settings.bottomFlange;

    const bool endFlange =
        settings.topFlange;

    const bool hasFlanges =
        startFlange || endFlange;

    // =================================================
    // DETERMINE BEND ANGLE
    // =================================================

    float bendAngle = 0.0f;

    switch (settings.type)
    {
    case PipeType::Bend45:
        bendAngle = glm::radians(45.0f);
        break;

    case PipeType::Bend90:
        bendAngle = glm::radians(90.0f);
        break;

    default:
        return false;
    }

    // =================================================
    // VALIDATE PIPE DIMENSIONS
    // =================================================

    if (!std::isfinite(radius) ||
        !std::isfinite(wallThickness) ||
        !std::isfinite(bendRadius) ||
        radius <= 0.0f ||
        wallThickness <= 0.0f ||
        wallThickness >= radius ||
        bendRadius <= radius)
    {
        BOX_LOG_ERROR(
            "CreatePipeBend: Invalid pipe dimensions"
        );

        return false;
    }

    // =================================================
    // VALIDATE FLANGE DIMENSIONS
    // =================================================

    if (hasFlanges)
    {
        if (!std::isfinite(flangeRadius) ||
            !std::isfinite(flangeThickness) ||
            flangeRadius <= radius ||
            flangeRadius >= bendRadius ||
            flangeThickness <= 0.0f)
        {
            BOX_LOG_ERROR(
                "CreatePipeBend: Invalid flange dimensions"
            );

            return false;
        }
    }

    Clear();

    m_shadingMode = ShadingMode::Smooth;

    const float innerRadius =
        radius - wallThickness;

    const float twoPi =
        glm::two_pi<float>();

    const float arcLength =
        bendRadius * bendAngle;

    const float startDistance =
        startFlange ? -flangeThickness : 0.0f;

    const float endDistance =
        arcLength +
        (endFlange ? flangeThickness : 0.0f);

    const float totalLength =
        endDistance - startDistance;

    const float uvRadius =
        hasFlanges ? flangeRadius : radius;

    // =================================================
    // PIPE PROFILE
    // =================================================

    struct BendProfilePoint
    {
        float distance;

        float radius;

        std::size_t materialIndex;
    };

    std::vector<BendProfilePoint> profile;

    // Material index describes the surface connecting
    // this profile point to the next profile point.

    auto AddProfilePoint =
        [&](float distance,
            float ringRadius,
            std::size_t materialIndex)
    {
        profile.push_back(
            {
                distance,
                ringRadius,
                materialIndex
            }
        );
    };

    // =================================================
    // START FLANGE
    // =================================================

    if (startFlange)
    {
        // Outside edge of the start flange.

        AddProfilePoint(
            startDistance,
            flangeRadius,
            1
        );

        // Flange shoulder.

        AddProfilePoint(
            0.0f,
            flangeRadius,
            1
        );
    }

    // =================================================
    // OUTER CURVED PIPE WALL
    // =================================================

    for (int segment = 0;
        segment <= bendSegments;
        ++segment)
    {
        const float t =
            static_cast<float>(segment) /
            static_cast<float>(bendSegments);

        const bool lastSegment =
            segment == bendSegments;

        AddProfilePoint(
            arcLength * t,
            radius,
            lastSegment && endFlange ? 1 : 0
        );
    }

    // =================================================
    // END FLANGE
    // =================================================

    if (endFlange)
    {
        AddProfilePoint(
            arcLength,
            flangeRadius,
            1
        );

        AddProfilePoint(
            endDistance,
            flangeRadius,
            1
        );

        // Inner edge of the end rim.

        AddProfilePoint(
            endDistance,
            innerRadius,
            0
        );
    }

    // =================================================
    // INNER CURVED PIPE WALL
    //
    // Travel back towards the beginning of the pipe.
    // This automatically reverses the face winding.
    // =================================================

    for (int segment = bendSegments;
        segment >= 0;
        --segment)
    {
        const float t =
            static_cast<float>(segment) /
            static_cast<float>(bendSegments);

        AddProfilePoint(
            arcLength * t,
            innerRadius,
            0
        );
    }

    // =================================================
    // INNER WALL OF START FLANGE
    // =================================================

    if (startFlange)
    {
        AddProfilePoint(
            startDistance,
            innerRadius,
            1
        );
    }

    // =================================================
    // CREATE ALL VERTEX RINGS
    // =================================================

    std::vector<std::size_t> rings;

    rings.reserve(profile.size());

    for (const BendProfilePoint& point : profile)
    {
        rings.push_back(m_vertices.size());

        // Restrict the angle to the curved body.

        const float angle = std::clamp(
            point.distance / bendRadius,
            0.0f,
            bendAngle
        );

        const float cosAngle =
            std::cos(angle);

        const float sinAngle =
            std::sin(angle);

        glm::vec3 centre(
            bendRadius * (1.0f - cosAngle),
            bendRadius * sinAngle,
            0.0f
        );

        // Direction along the pipe centreline.

        const glm::vec3 tangent(
            sinAngle,
            cosAngle,
            0.0f
        );

        // Direction across the pipe.

        const glm::vec3 radialDirection(
            cosAngle,
            -sinAngle,
            0.0f
        );

        const glm::vec3 binormal(
            0.0f,
            0.0f,
            1.0f
        );

        // =============================================
        // STRAIGHT FLANGE EXTENSIONS
        // =============================================

        if (point.distance < 0.0f)
        {
            centre +=
                tangent * point.distance;
        }
        else if (point.distance > arcLength)
        {
            centre += tangent *
                (point.distance - arcLength);
        }

        // =============================================
        // GENERATE THIS RING
        // =============================================

        for (int i = 0; i < sectors; ++i)
        {
            const float sectorAngle =
                static_cast<float>(i) *
                twoPi /
                static_cast<float>(sectors);

            const glm::vec3 position =
                centre +
                radialDirection *
                (std::cos(sectorAngle) *
                    point.radius) +
                binormal *
                (std::sin(sectorAngle) *
                    point.radius);

            AddVertex(position);
        }
    }

    // =================================================
    // CONNECT ALL PROFILE RINGS
    // =================================================

    for (std::size_t ring = 0;
        ring < rings.size();
        ++ring)
    {
        const std::size_t nextRing =
            (ring + 1) % rings.size();

        const BendProfilePoint& pointA =
            profile[ring];

        const BendProfilePoint& pointB =
            profile[nextRing];

        const bool planarSurface =
            pointA.distance == pointB.distance;

        const bool innerSurface =
            !planarSurface &&
            pointB.distance < pointA.distance;

        const bool forwardFacing =
            pointB.radius < pointA.radius;

        const float v0 =
            (pointA.distance - startDistance) /
            totalLength;

        const float v1 =
            (pointB.distance - startDistance) /
            totalLength;

        for (int i = 0; i < sectors; ++i)
        {
            const int next =
                (i + 1) % sectors;

            const float u0 =
                static_cast<float>(i) / sectors;

            const float u1 =
                static_cast<float>(i + 1) / sectors;

            const std::size_t a =
                rings[ring] + i;

            const std::size_t b =
                rings[nextRing] + i;

            const std::size_t c =
                rings[nextRing] + next;

            const std::size_t d =
                rings[ring] + next;

            const std::size_t faceIndex =
                AddFace({ a, b, c, d });

            EditFace& face =
                m_faces[faceIndex];

            // =========================================
            // PLANAR UV MAPPING
            // Rims and flange shoulders.
            // =========================================

            if (planarSurface)
            {
                auto PlanarUV =
                    [&](float u, float r)
                    -> glm::vec2
                {
                    const float angle =
                        u * twoPi;

                    const float scale =
                        r / (uvRadius * 2.0f);

                    return glm::vec2(
                        0.5f +
                        std::cos(angle) * scale,

                        0.5f +
                        (forwardFacing ? -1.0f : 1.0f) *
                        std::sin(angle) * scale
                    );
                };

                face.uvs =
                {
                    PlanarUV(u0, pointA.radius),
                    PlanarUV(u0, pointB.radius),
                    PlanarUV(u1, pointB.radius),
                    PlanarUV(u1, pointA.radius)
                };
            }

            // =========================================
            // INNER PIPE WALL UV MAPPING
            // =========================================

            else if (innerSurface)
            {
                face.uvs =
                {
                    { u0, v0 },
                    { u0, v1 },
                    { u1, v1 },
                    { u1, v0 }
                };
            }

            // =========================================
            // OUTER PIPE WALL UV MAPPING
            // =========================================

            else
            {
                face.uvs =
                {
                    { 1.0f - u0, v0 },
                    { 1.0f - u0, v1 },
                    { 1.0f - u1, v1 },
                    { 1.0f - u1, v0 }
                };
            }

            // =========================================
            // MATERIAL ASSIGNMENT
            // =========================================

            face.materialIndex =
                pointA.materialIndex;
        }
    }

    // =================================================
    // REBUILD EDITABLE EDGES
    // =================================================

    RebuildEdges();

    BOX_LOG_INFO(
        "Created procedural pipe bend. "
        << "Angle=" << glm::degrees(bendAngle)
        << " BendRadius=" << bendRadius
        << " Rings=" << rings.size()
        << " Vertices=" << GetVertexCount()
        << " Edges=" << GetEdgeCount()
        << " Faces=" << GetFaceCount()
    );

    return
        !m_vertices.empty() &&
        !m_faces.empty() &&
        !m_edges.empty();
}

//// =====================================================
//// CREATE PROCEDURAL PIPE BEND
//// =====================================================
//
//bool MeshEditing::CreatePipeBend(const PipeSettings& settings)
//{
//    const int sectors =
//        std::clamp(settings.sectors, 3, 128);
//
//    const int bendSegments =
//        std::clamp(settings.bendSegments, 2, 128);
//
//    const float radius =
//        settings.radius;
//
//    const float wallThickness =
//        settings.wallThickness;
//
//    const float bendRadius =
//        settings.bendRadius;
//
//    // =================================================
//    // DETERMINE BEND ANGLE
//    // =================================================
//
//    float bendAngle = 0.0f;
//
//    switch (settings.type)
//    {
//    case PipeType::Bend45:
//
//        bendAngle = glm::radians(45.0f);
//
//        break;
//
//    case PipeType::Bend90:
//
//        bendAngle = glm::radians(90.0f);
//
//        break;
//
//    default:
//
//        return false;
//    }
//
//    // =================================================
//    // VALIDATE SETTINGS
//    // =================================================
//
//    if (!std::isfinite(radius) ||
//        !std::isfinite(wallThickness) ||
//        !std::isfinite(bendRadius) ||
//        radius <= 0.0f ||
//        wallThickness <= 0.0f ||
//        wallThickness >= radius ||
//        bendRadius <= radius)
//    {
//        BOX_LOG_ERROR(
//            "CreatePipeBend: Invalid pipe dimensions"
//        );
//
//        return false;
//    }
//
//    Clear();
//
//    m_shadingMode = ShadingMode::Smooth;
//
//    const float innerRadius =
//        radius - wallThickness;
//
//    const float twoPi =
//        glm::two_pi<float>();
//
//    // =================================================
//    // STORE INNER AND OUTER RINGS
//    // =================================================
//
//    std::vector<std::size_t> outerRings;
//
//    std::vector<std::size_t> innerRings;
//
//    outerRings.reserve(bendSegments + 1);
//
//    innerRings.reserve(bendSegments + 1);
//
//    // =================================================
//    // CREATE A SINGLE VERTEX RING
//    // =================================================
//
//    auto CreateRing =
//        [&](float angle, float ringRadius)
//        -> std::size_t
//    {
//        const std::size_t firstVertex =
//            m_vertices.size();
//
//        const float cosAngle =
//            std::cos(angle);
//
//        const float sinAngle =
//            std::sin(angle);
//
//        // Centre of this ring along the bend.
//
//        const glm::vec3 centre(
//            bendRadius * (1.0f - cosAngle),
//            bendRadius * sinAngle,
//            0.0f
//        );
//
//        // Local horizontal direction.
//        // Rotates with the bend.
//
//        const glm::vec3 radialDirection(
//            cosAngle,
//            -sinAngle,
//            0.0f
//        );
//
//        const glm::vec3 binormal(
//            0.0f,
//            0.0f,
//            1.0f
//        );
//
//        for (int i = 0; i < sectors; ++i)
//        {
//            const float sectorAngle =
//                static_cast<float>(i) *
//                twoPi /
//                static_cast<float>(sectors);
//
//            const glm::vec3 position =
//                centre +
//                radialDirection *
//                (std::cos(sectorAngle) * ringRadius) +
//                binormal *
//                (std::sin(sectorAngle) * ringRadius);
//
//            AddVertex(position);
//        }
//
//        return firstVertex;
//    };
//
//    // =================================================
//    // GENERATE ALL BEND RINGS
//    // =================================================
//
//    for (int segment = 0;
//        segment <= bendSegments;
//        ++segment)
//    {
//        const float t =
//            static_cast<float>(segment) /
//            static_cast<float>(bendSegments);
//
//        const float angle =
//            bendAngle * t;
//
//        outerRings.push_back(
//            CreateRing(angle, radius)
//        );
//
//        innerRings.push_back(
//            CreateRing(angle, innerRadius)
//        );
//    }
//
//    // =================================================
//    // CONNECT THE BEND RINGS
//    // =================================================
//
//    for (int segment = 0;
//        segment < bendSegments;
//        ++segment)
//    {
//        const float v0 =
//            static_cast<float>(segment) /
//            bendSegments;
//
//        const float v1 =
//            static_cast<float>(segment + 1) /
//            bendSegments;
//
//        for (int i = 0; i < sectors; ++i)
//        {
//            const int next =
//                (i + 1) % sectors;
//
//            const float u0 =
//                static_cast<float>(i) / sectors;
//
//            const float u1 =
//                static_cast<float>(i + 1) /
//                sectors;
//
//            // =========================================
//            // OUTER PIPE WALL
//            // =========================================
//
//            const std::size_t outerA =
//                outerRings[segment] + i;
//
//            const std::size_t outerB =
//                outerRings[segment + 1] + i;
//
//            const std::size_t outerC =
//                outerRings[segment + 1] + next;
//
//            const std::size_t outerD =
//                outerRings[segment] + next;
//
//            const std::size_t outerFace =
//                AddFace(
//                    {
//                        outerA,
//                        outerB,
//                        outerC,
//                        outerD
//                    }
//                );
//
//            m_faces[outerFace].uvs =
//            {
//                { 1.0f - u0, v0 },
//                { 1.0f - u0, v1 },
//                { 1.0f - u1, v1 },
//                { 1.0f - u1, v0 }
//            };
//
//            m_faces[outerFace].materialIndex = 0;
//
//            // =========================================
//            // INNER PIPE WALL
//            // Reverse winding for inward normals.
//            // =========================================
//
//            const std::size_t innerA =
//                innerRings[segment] + i;
//
//            const std::size_t innerB =
//                innerRings[segment + 1] + i;
//
//            const std::size_t innerC =
//                innerRings[segment + 1] + next;
//
//            const std::size_t innerD =
//                innerRings[segment] + next;
//
//            const std::size_t innerFace =
//                AddFace(
//                    {
//                        innerA,
//                        innerD,
//                        innerC,
//                        innerB
//                    }
//                );
//
//            m_faces[innerFace].uvs =
//            {
//                { u0, v0 },
//                { u1, v0 },
//                { u1, v1 },
//                { u0, v1 }
//            };
//
//            m_faces[innerFace].materialIndex = 0;
//        }
//    }
//
//    // =================================================
//    // CREATE OPEN END RIMS
//    // =================================================
//
//    for (int i = 0; i < sectors; ++i)
//    {
//        const int next =
//            (i + 1) % sectors;
//
//        const float angleA =
//            static_cast<float>(i) *
//            twoPi / sectors;
//
//        const float angleB =
//            static_cast<float>(i + 1) *
//            twoPi / sectors;
//
//        // Planar UV coordinates for the rims.
//
//        auto RimUV =
//            [&](float angle,
//                float ringRadius,
//                bool endRim)
//            -> glm::vec2
//        {
//            const float scale =
//                ringRadius / (radius * 2.0f);
//
//            return glm::vec2(
//                0.5f + std::cos(angle) * scale,
//                0.5f +
//                (endRim ? -1.0f : 1.0f) *
//                std::sin(angle) * scale
//            );
//        };
//
//        // =============================================
//        // START RIM
//        // =============================================
//
//        const std::size_t startFace =
//            AddFace(
//                {
//                    outerRings.front() + i,
//                    outerRings.front() + next,
//                    innerRings.front() + next,
//                    innerRings.front() + i
//                }
//            );
//
//        m_faces[startFace].uvs =
//        {
//            RimUV(angleA, radius, false),
//            RimUV(angleB, radius, false),
//            RimUV(angleB, innerRadius, false),
//            RimUV(angleA, innerRadius, false)
//        };
//
//        m_faces[startFace].materialIndex = 0;
//
//        // =============================================
//        // END RIM
//        // =============================================
//
//        const std::size_t endFace =
//            AddFace(
//                {
//                    outerRings.back() + i,
//                    innerRings.back() + i,
//                    innerRings.back() + next,
//                    outerRings.back() + next
//                }
//            );
//
//        m_faces[endFace].uvs =
//        {
//            RimUV(angleA, radius, true),
//            RimUV(angleA, innerRadius, true),
//            RimUV(angleB, innerRadius, true),
//            RimUV(angleB, radius, true)
//        };
//
//        m_faces[endFace].materialIndex = 0;
//    }
//
//    // =================================================
//    // BUILD EDITABLE EDGES
//    // =================================================
//
//    RebuildEdges();
//
//    BOX_LOG_INFO(
//        "Created procedural pipe bend. "
//        << "Angle=" << glm::degrees(bendAngle)
//        << " BendRadius=" << bendRadius
//        << " BendSegments=" << bendSegments
//        << " RadialSegments=" << sectors
//        << " Vertices=" << GetVertexCount()
//        << " Edges=" << GetEdgeCount()
//        << " Faces=" << GetFaceCount()
//    );
//
//    return
//        !m_vertices.empty() &&
//        !m_faces.empty() &&
//        !m_edges.empty();
//}
//

// ----------------------------------------------
// Create a cone mesh with the specified number of sectors, radius, and height.
// ----------------------------------------------

bool MeshEditing::CreateCone(
    int sectors,
    float radius,
    float height,
    int stacks)
{
    Clear();

    m_shadingMode =
        ShadingMode::Flat;


    // -------------------------------------------------
    // VALIDATE
    // -------------------------------------------------

    if (sectors < 3)
    {
        sectors = 3;
    }

    if (stacks < 1)
    {
        stacks = 1;
    }

    if (radius <= 0.0f ||
        height <= 0.0f)
    {
        BOX_LOG_ERROR(
            "MeshEditing::CreateCone: "
            "Invalid radius or height"
        );

        return false;
    }


    const float halfHeight =
        height * 0.5f;

    const float twoPi =
        2.0f * pi;


    // -------------------------------------------------
    // CREATE RINGS
    //
    // stacks = 1:
    //
    //     apex
    //      /\
    //     /  \
    //    ------
    //
    //
    // stacks = 4:
    //
    //       apex
    //        /\
    //       ----
    //      ------
    //     --------
    //    ----------
    //
    // The apex itself is added separately.
    // -------------------------------------------------

    std::vector<std::vector<std::size_t>>
        rings;

    rings.reserve(
        static_cast<std::size_t>(stacks)
    );


    for (int stack = 0;
        stack < stacks;
        ++stack)
    {
        const float t =
            static_cast<float>(stack) /
            static_cast<float>(stacks);


        const float y =
            -halfHeight +
            t * height;


        const float ringRadius =
            radius * (1.0f - t);


        std::vector<std::size_t>
            ring;

        ring.reserve(
            static_cast<std::size_t>(
                sectors
                )
        );


        for (int sector = 0;
            sector < sectors;
            ++sector)
        {
            const float angle =
                static_cast<float>(sector) *
                twoPi /
                static_cast<float>(sectors);


            const float x =
                std::cos(angle) *
                ringRadius;

            const float z =
                std::sin(angle) *
                ringRadius;


            ring.push_back(
                AddVertex(
                    glm::vec3(
                        x,
                        y,
                        z
                    )
                )
            );
        }


        rings.push_back(
            std::move(ring)
        );
    }


    // -------------------------------------------------
    // CREATE APEX
    // -------------------------------------------------

    const std::size_t apex =
        AddVertex(
            glm::vec3(
                0.0f,
                halfHeight,
                0.0f
            )
        );


    // -------------------------------------------------
    // CONNECT RINGS WITH QUADS
    // -------------------------------------------------

    for (std::size_t ringIndex = 0;
        ringIndex + 1 < rings.size();
        ++ringIndex)
    {
        const std::vector<std::size_t>& lowerRing =
            rings[ringIndex];

        const std::vector<std::size_t>& upperRing =
            rings[ringIndex + 1];


        for (int sector = 0;
            sector < sectors;
            ++sector)
        {
            const int nextSector =
                (sector + 1) %
                sectors;


            const std::size_t lowerCurrent =
                lowerRing[
                    static_cast<std::size_t>(
                        sector
                        )
                ];

            const std::size_t lowerNext =
                lowerRing[
                    static_cast<std::size_t>(
                        nextSector
                        )
                ];

            const std::size_t upperCurrent =
                upperRing[
                    static_cast<std::size_t>(
                        sector
                        )
                ];

            const std::size_t upperNext =
                upperRing[
                    static_cast<std::size_t>(
                        nextSector
                        )
                ];


            AddFace(
                {
                    lowerCurrent,
                    upperCurrent,
                    upperNext,
                    lowerNext
                }
            );
        }
    }


    // -------------------------------------------------
    // CONNECT TOP RING TO APEX
    // -------------------------------------------------

    const std::vector<std::size_t>&
        topRing =
        rings.back();


    for (int sector = 0;
        sector < sectors;
        ++sector)
    {
        const int nextSector =
            (sector + 1) %
            sectors;


        const std::size_t current =
            topRing[
                static_cast<std::size_t>(
                    sector
                    )
            ];

        const std::size_t next =
            topRing[
                static_cast<std::size_t>(
                    nextSector
                    )
            ];


        AddFace(
            {
                current,
                apex,
                next
            }
        );
    }


    // -------------------------------------------------
    // CREATE BASE FACE
    // -------------------------------------------------

    std::vector<std::size_t>
        baseFace;

    baseFace.reserve(
        static_cast<std::size_t>(
            sectors
            )
    );


    const std::vector<std::size_t>&
        baseRing =
        rings.front();


    for (int sector = sectors - 1;
        sector >= 0;
        --sector)
    {
        baseFace.push_back(
            baseRing[
                static_cast<std::size_t>(
                    sector
                    )
            ]
        );
    }


    AddFace(
        baseFace
    );


    // -------------------------------------------------
    // BUILD EDGES
    // -------------------------------------------------

    RebuildEdges();


    BOX_LOG_INFO(
        "Created editable cone. "
        << "Sectors="
        << sectors
        << " Stacks="
        << stacks
        << " Radius="
        << radius
        << " Height="
        << height
        << " Vertices="
        << GetVertexCount()
        << " Edges="
        << GetEdgeCount()
        << " Faces="
        << GetFaceCount()
    );


    return
        !m_vertices.empty() &&
        !m_edges.empty() &&
        !m_faces.empty();
}

//bool MeshEditing::CreateCone(int sectors, float radius, float height, int stacks)
//{
//    Clear();
//
//    // Flat shading is usually preferable for a low-poly cone,
//    // especially because the base and side should have different
//    // normals.
//    m_shadingMode = ShadingMode::Flat;
//
//    if (sectors < 3)
//    {
//        sectors = 3;
//    }
//
//    if (radius <= 0.0f ||
//        height <= 0.0f)
//    {
//        BOX_LOG_ERROR(
//            "MeshEditing::CreateCone: "
//            "Invalid radius or height"
//        );
//
//        return false;
//    }
//
//    const float halfHeight =
//        height * 0.5f;
//
//    const float twoPi =
//        2.0f * pi;
//
//    // -------------------------------------------------
//    // CREATE BASE RING
//    // -------------------------------------------------
//
//    std::vector<std::size_t> baseVertices;
//
//    baseVertices.reserve(
//        static_cast<std::size_t>(sectors)
//    );
//
//    for (int sector = 0;
//        sector < sectors;
//        ++sector)
//    {
//        const float angle =
//            static_cast<float>(sector) *
//            twoPi /
//            static_cast<float>(sectors);
//
//        const float x =
//            std::cos(angle) *
//            radius;
//
//        const float z =
//            std::sin(angle) *
//            radius;
//
//        baseVertices.push_back(
//            AddVertex(
//                glm::vec3(
//                    x,
//                    -halfHeight,
//                    z
//                )
//            )
//        );
//    }
//
//    // -------------------------------------------------
//    // CREATE APEX
//    // -------------------------------------------------
//
//    const std::size_t apex =
//        AddVertex(
//            glm::vec3(
//                0.0f,
//                halfHeight,
//                0.0f
//            )
//        );
//
//    // -------------------------------------------------
//    // CREATE SIDE TRIANGLES
//    // -------------------------------------------------
//    //
//    // Each triangle is:
//    //
//    // base current -> apex -> base next
//    //
//    // This winding produces outward-facing side
//    // normals.
//    // -------------------------------------------------
//
//    for (int sector = 0;
//        sector < sectors;
//        ++sector)
//    {
//        const int nextSector =
//            (sector + 1) % sectors;
//
//        const std::size_t currentBase =
//            baseVertices[
//                static_cast<std::size_t>(sector)
//            ];
//
//        const std::size_t nextBase =
//            baseVertices[
//                static_cast<std::size_t>(nextSector)
//            ];
//
//        AddFace(
//            {
//                currentBase,
//                apex,
//                nextBase
//            }
//        );
//    }
//
//    // -------------------------------------------------
//    // CREATE BASE FACE
//    // -------------------------------------------------
//    //
//    // The base must be wound in reverse order so its
//    // normal points downward.
//    // -------------------------------------------------
//
//    std::vector<std::size_t> baseFace;
//
//    baseFace.reserve(
//        static_cast<std::size_t>(sectors)
//    );
//
//    for (int sector = sectors - 1;
//        sector >= 0;
//        --sector)
//    {
//        baseFace.push_back(
//            baseVertices[
//                static_cast<std::size_t>(sector)
//            ]
//        );
//    }
//
//    AddFace(baseFace);
//
//    // -------------------------------------------------
//    // BUILD UNIQUE EDITABLE EDGES
//    // -------------------------------------------------
//
//    RebuildEdges();
//
//    BOX_LOG_INFO(
//        "Created editable cone. "
//        << "Sectors="
//        << sectors
//        << " Radius="
//        << radius
//        << " Height="
//        << height
//        << " Vertices="
//        << GetVertexCount()
//        << " Edges="
//        << GetEdgeCount()
//        << " Faces="
//        << GetFaceCount()
//    );
//
//    return
//        !m_vertices.empty() &&
//        !m_edges.empty() &&
//        !m_faces.empty();
//}

// ---------------------------------------------- End of Cone Creation ----------------------------------------------

// ----------------------------------------------
// Create a torus mesh with the specified number of sides, rings, inner radius, and outer radius.
// ----------------------------------------------

bool MeshEditing::CreateTorus(int sides, int rings, float innerRadius, float outerRadius)
{
    Clear();
    m_shadingMode = ShadingMode::Smooth;

    if (sides < 3)
    {
        sides = 3;
    }

    if (rings < 3)
    {
        rings = 3;
    }

    if (innerRadius <= 0.0f ||
        outerRadius <= 0.0f ||
        innerRadius >= outerRadius)
    {
        BOX_LOG_ERROR(
            "MeshEditing::CreateTorus: "
            "Invalid innerRadius or outerRadius"
        );

        return false;
    }

    const float twoPi =
        2.0f * pi;

    // -------------------------------------------------
    // Create vertices
    // -------------------------------------------------
    //
    // outerRadius = distance from torus center
    // to the center of the tube.
    //
    // innerRadius = radius of the tube itself.
    // -------------------------------------------------

    m_vertices.reserve(
        static_cast<std::size_t>(sides) *
        static_cast<std::size_t>(rings)
    );

    for (int ring = 0;
        ring < rings;
        ++ring)
    {
        const float ringAngle =
            static_cast<float>(ring) *
            twoPi /
            static_cast<float>(rings);

        const float cosRing =
            std::cos(ringAngle);

        const float sinRing =
            std::sin(ringAngle);

        // Center of the tube for this ring.
        const float ringCenterX =
            outerRadius * cosRing;

        const float ringCenterZ =
            outerRadius * sinRing;

        for (int side = 0;
            side < sides;
            ++side)
        {
            const float sideAngle =
                static_cast<float>(side) *
                twoPi /
                static_cast<float>(sides);

            const float cosSide =
                std::cos(sideAngle);

            const float sinSide =
                std::sin(sideAngle);

            const float x =
                (outerRadius + innerRadius * cosSide) * cosRing;

            const float y =
                innerRadius * sinSide;

            const float z =
                (outerRadius + innerRadius * cosSide) * sinRing;

            AddVertex(
                glm::vec3(
                    x,
                    y,
                    z
                )
            );
        }
    }

    auto VertexIndex =
        [sides](int ring, int side) -> std::size_t
    {
        return static_cast<std::size_t>(ring * sides + side);
    };

    // -------------------------------------------------
    // Create quad faces
    // -------------------------------------------------

    for (int ring = 0;
        ring < rings;
        ++ring)
    {
        const int nextRing =
            (ring + 1) % rings;

        for (int side = 0;
            side < sides;
            ++side)
        {
            const int nextSide =
                (side + 1) % sides;

            const std::size_t v0 =
                VertexIndex(ring, side);

            const std::size_t v1 =
                VertexIndex(nextRing, side);

            const std::size_t v2 =
                VertexIndex(nextRing, nextSide);

            const std::size_t v3 =
                VertexIndex(ring, nextSide);

            // Outward winding.
            AddFace(
                {
                    v0,
                    v1,
                    v2,
                    v3
                }
            );
        }
    }

    // -------------------------------------------------
    // Build edges
    // -------------------------------------------------

    RebuildEdges();

    BOX_LOG_INFO(
        "Created editable torus. "
        << "Sides=" << sides
        << " Rings=" << rings
        << " InnerRadius=" << innerRadius
        << " OuterRadius=" << outerRadius
        << " Vertices=" << GetVertexCount()
        << " Edges=" << GetEdgeCount()
        << " Faces=" << GetFaceCount()
    );

    return
        !m_vertices.empty() &&
        !m_edges.empty() &&
        !m_faces.empty();

}



std::size_t MeshEditing::GetVertexCount() const
{
    return m_vertices.size();
}

std::size_t MeshEditing::GetEdgeCount() const
{
    return m_edges.size();
}

std::size_t MeshEditing::GetFaceCount() const
{
    return m_faces.size();
}
// ############################################ Mesh Editing get vertex, edge, face  #########################################
EditVertex& MeshEditing::GetVertex(
    std::size_t index)
{
    return m_vertices.at(index);
}

const EditVertex& MeshEditing::GetVertex(
    std::size_t index) const
{
    return m_vertices.at(index);
}

EditEdge& MeshEditing::GetEdge(
    std::size_t index)
{
    return m_edges.at(index);
}

const EditEdge& MeshEditing::GetEdge(
    std::size_t index) const
{
    return m_edges.at(index);
}

EditFace& MeshEditing::GetFace(
    std::size_t index)
{
    return m_faces.at(index);
}

const EditFace& MeshEditing::GetFace(
    std::size_t index) const
{
    return m_faces.at(index);
}




// ############################################ Mesh Editing add vertex, face,  #########################################
std::size_t MeshEditing::AddVertex(
    const glm::vec3& position)
{
    m_vertices.push_back(
        EditVertex{ position }
    );

    return m_vertices.size() - 1;
}

std::size_t MeshEditing::AddFace(
    const std::vector<std::size_t>& vertices)
{
    m_faces.push_back(
        EditFace{ vertices }
    );

    return m_faces.size() - 1;
}

bool MeshEditing::SetFace(
    std::size_t faceIndex,
    const std::vector<std::size_t>& vertices)
{
    if (faceIndex >= m_faces.size())
    {
        return false;
    }

    m_faces[faceIndex].vertices =
        vertices;

    return true;
}
// ----------------------------------------------
// Add an edge, returns the index of the new edge or existing edge if it already exists. for free edges,
// set loose to true. for edges that are part of a face, set loose to false.
// ----------------------------------------------
std::size_t MeshEditing::AddEdge(
    std::size_t vertexA,
    std::size_t vertexB,
    bool loose)
{
    if (vertexA >= m_vertices.size() ||
        vertexB >= m_vertices.size())
    {
        BOX_LOG_ERROR(
            "MeshEditing::AddEdge: Invalid vertex index"
        );

        return static_cast<std::size_t>(-1);
    }

    if (vertexA == vertexB)
    {
        BOX_LOG_WARNING(
            "MeshEditing::AddEdge: Cannot connect vertex to itself"
        );

        return static_cast<std::size_t>(-1);
    }

    const std::size_t existing =
        FindEdgeIndex(
            vertexA,
            vertexB
        );

    if (existing !=
        static_cast<std::size_t>(-1))
    {
        return existing;
    }

    m_edges.push_back(
        {
            vertexA,
            vertexB,
            loose
        }
    );

    return m_edges.size() - 1;
}




// -----------------------------------------------
// Remove a face from the mesh by its index.
// -----------------------------------------------

bool MeshEditing::RemoveFace(
    std::size_t faceIndex)
{
    if (faceIndex >= m_faces.size())
    {
        BOX_LOG_ERROR(
            "MeshEditing::RemoveFace: Invalid face index"
        );

        return false;
    }

    m_faces.erase(
        m_faces.begin() +
        static_cast<std::ptrdiff_t>(
            faceIndex
            )
    );

    RebuildEdges();

    return true;
}


void MeshEditing::RebuildEdges()
{
	// Preserve loose edges that are not part of any face.
    std::vector<EditEdge>looseEdges;

    for (const EditEdge& edge : m_edges)
    {
        if (edge.loose)
        {
            looseEdges.push_back(edge);
        }
    }

    m_edges.clear();

    auto EdgeExists = [&](std::size_t a, std::size_t b)
    {
        for (const EditEdge& edge : m_edges)
        {
            const bool same =
                edge.vertexA == a &&
                edge.vertexB == b;

            const bool reversed =
                edge.vertexA == b &&
                edge.vertexB == a;

            if (same || reversed)
            {
                return true;
            }
        }

        return false;
    };

    for (const EditFace& face : m_faces)
    {
        if (face.vertices.size() < 2)
        {
            continue;
        }

        for (std::size_t i = 0;
            i < face.vertices.size();
            ++i)
        {
            const std::size_t a =
                face.vertices[i];

            const std::size_t b =
                face.vertices[
                    (i + 1) %
                        face.vertices.size()
                ];

            if (!EdgeExists(a, b))
            {
                m_edges.push_back(
                    { a, b }
                );
            }
        }
    }

    // -------------------------------------------------
    // Restore manually created loose edges.
    // -------------------------------------------------

    for (const EditEdge& looseEdge :
        looseEdges)
    {
        bool alreadyExists =
            false;

        for (const EditEdge& edge :
            m_edges)
        {
            const bool same =
                edge.vertexA ==
                looseEdge.vertexA &&
                edge.vertexB ==
                looseEdge.vertexB;

            const bool reversed =
                edge.vertexA ==
                looseEdge.vertexB &&
                edge.vertexB ==
                looseEdge.vertexA;

            if (same || reversed)
            {
                alreadyExists =
                    true;

                break;
            }
        }

        if (!alreadyExists)
        {
            m_edges.push_back(looseEdge);
        }
    }
}

    // ========================================
    // FIND MIRRORED EDGE
    // ========================================

std::size_t MeshEditing::FindMirroredEdge(
    std::size_t edgeIndex,
    int mirrorAxis,
    float tolerance) const
{
    constexpr std::size_t InvalidIndex =
        static_cast<std::size_t>(-1);

    if (edgeIndex >= m_edges.size())
        return InvalidIndex;

    if (mirrorAxis < 0 || mirrorAxis > 2)
        return InvalidIndex;

    const EditEdge& source = m_edges[edgeIndex];

    if (source.vertexA >= m_vertices.size() ||
        source.vertexB >= m_vertices.size())
    {
        return InvalidIndex;
    }

    // ========================================
    // MIRROR THE TWO ENDPOINTS
    // ========================================

    glm::vec3 a =
        m_vertices[source.vertexA].position;

    glm::vec3 b =
        m_vertices[source.vertexB].position;

    a[mirrorAxis] = -a[mirrorAxis];
    b[mirrorAxis] = -b[mirrorAxis];

    const float toleranceSquared =
        tolerance * tolerance;

    auto positionsMatch =
        [&](const glm::vec3& p,
            const glm::vec3& q) -> bool
    {
        const glm::vec3 difference = p - q;

        return glm::dot(difference, difference)
            <= toleranceSquared;
    };

    // ========================================
    // SEARCH FOR THE OPPOSITE EDGE
    // ========================================

    for (std::size_t i = 0;
        i < m_edges.size();
        ++i)
    {
        const EditEdge& candidate = m_edges[i];

        if (candidate.vertexA >= m_vertices.size() ||
            candidate.vertexB >= m_vertices.size())
        {
            continue;
        }

        const glm::vec3& c =
            m_vertices[candidate.vertexA].position;

        const glm::vec3& d =
            m_vertices[candidate.vertexB].position;

        // Same endpoint order.
        const bool directMatch =
            positionsMatch(a, c) &&
            positionsMatch(b, d);

        // Reversed endpoint order.
        const bool reversedMatch =
            positionsMatch(a, d) &&
            positionsMatch(b, c);

        if (directMatch || reversedMatch)
        {
            return i;
        }
    }

    return InvalidIndex;
}





// ####################################################################################################################
// ############################################ Mesh Editing add edge LoopCut #########################################
// ####################################################################################################################


bool MeshEditing::BuildRenderMesh(MeshData& meshData) const
{
    if (m_vertices.empty() || m_faces.empty())
    {
        BOX_LOG_ERROR("MeshEditing::BuildRenderMesh: No vertices, edges, or faces to build mesh");
        return false;
	}
    
    meshData.vertices.clear();
    meshData.indices.clear();

    // =================================================
    // SMOOTH VERTEX NORMALS
    // =================================================
    //
    // MeshEditing vertices are logical modelling
    // vertices.
    //
    // When smooth shading is enabled, each logical
    // vertex gets the average normal of all faces
    // that touch it.
    //
    // BuildRenderMesh can still duplicate vertices
    // for materials and UVs, but those duplicates
    // will share the same smooth normal.
    // =================================================

    std::vector<glm::vec3> smoothNormals;

    if (m_shadingMode ==
        ShadingMode::Smooth)
    {
        smoothNormals.resize(
            m_vertices.size(),
            glm::vec3(0.0f)
        );


        // ---------------------------------------------
        // Accumulate face normals into each vertex.
        // ---------------------------------------------

        for (const EditFace& face :
            m_faces)
        {
            if (face.vertices.size() < 3)
            {
                continue;
            }


            bool validFace = true;

            for (std::size_t vertexIndex :
            face.vertices)
            {
                if (vertexIndex >=
                    m_vertices.size())
                {
                    validFace = false;
                    break;
                }
            }


            if (!validFace)
            {
                continue;
            }


            const glm::vec3& a =
                m_vertices[
                    face.vertices[0]
                ].position;

            const glm::vec3& b =
                m_vertices[
                    face.vertices[1]
                ].position;

            const glm::vec3& c =
                m_vertices[
                    face.vertices[2]
                ].position;


            const glm::vec3 crossProduct =
                glm::cross(
                    b - a,
                    c - a
                );


            const float length =
                glm::length(
                    crossProduct
                );


            if (length <= 0.000001f)
            {
                continue;
            }


            const glm::vec3 normal = crossProduct / length;


            for (std::size_t vertexIndex :
            face.vertices)
            {
                //smoothNormals[vertexIndex] += normal;
                smoothNormals[vertexIndex] += crossProduct;
            }
        }


        // ---------------------------------------------
        // Normalize accumulated normals.
        // ---------------------------------------------

        for (glm::vec3& normal :
            smoothNormals)
        {
            const float length =
                glm::length(normal);

            if (length >
                0.000001f)
            {
                normal /= length;
            }
        }
    }

    /*
     * Build every modelling face separately.
     *
     * This deliberately creates duplicated
     * render vertices so each face can have
     * its own flat normal and UV coordinates.
     */
    for (const EditFace& face : m_faces)
    {
        if (face.vertices.size() < 3)
        {
            continue;
        }

        /*
         * Validate every logical vertex index.
         */
        bool validFace = true;

        for (const std::size_t vertexIndex :
        face.vertices)
        {
            if (vertexIndex >=
                m_vertices.size())
            {
                validFace = false;
                break;
            }
        }

        if (!validFace)
        {
            BOX_LOG_ERROR(
                "MeshEditing::BuildRenderMesh: "
                "Face contains invalid vertex index"
            );

            return false;
        }

        /*
         * Calculate one flat normal for the
         * complete modelling face.
         */
        const glm::vec3& positionA =
            m_vertices[
                face.vertices[0]
            ].position;

        const glm::vec3& positionB =
            m_vertices[
                face.vertices[1]
            ].position;

        const glm::vec3& positionC =
            m_vertices[
                face.vertices[2]
            ].position;

        const glm::vec3 edgeAB =
            positionB - positionA;

        const glm::vec3 edgeAC =
            positionC - positionA;

        const glm::vec3 crossProduct =
            glm::cross(
                edgeAB,
                edgeAC
            );

        const float normalLength =
            glm::length(
                crossProduct
            );

        if (normalLength <= 0.000001f)
        {
            BOX_LOG_WARNING("MeshEditing::BuildRenderMesh: "
                "Skipping degenerate face");

            continue;
        }

        const glm::vec3 faceNormal =
            crossProduct /
            normalLength;

        /*
         * Remember where this face starts in
         * the render-vertex array.
         */
        const std::uint32_t baseVertex =
            static_cast<std::uint32_t>(
                meshData.vertices.size()
                );

        /*
         * Create one render vertex for each
         * logical corner of this face.
         */
        for (std::size_t corner = 0;
            corner < face.vertices.size();
            ++corner)
        {
            MeshVertex renderVertex;

            renderVertex.position =
                m_vertices[
                    face.vertices[corner]
                ].position;

            /*renderVertex.normal =
                faceNormal;*/

            const std::size_t logicalVertexIndex =
                face.vertices[corner];


            if (m_shadingMode ==
                ShadingMode::Smooth &&
                logicalVertexIndex <
                smoothNormals.size())
            {
                renderVertex.normal =
                    smoothNormals[
                        logicalVertexIndex
                    ];
            }
            else
            {
                renderVertex.normal =
                    faceNormal;
            }



            // ################### new for matirials ##########################
            renderVertex.materialIndex = face.materialIndex;

            /*
             * Simple quad UV mapping.
             *
             * For our first editable cube
             * every face contains four corners.
             */
            
             // -------------------------------------------------
 // Use stored face-corner UV coordinates when
 // available.
 //
 // Each UV corresponds directly to the same corner
 // in face.vertices.
 // -------------------------------------------------

            if (face.uvs.size() == face.vertices.size())
            {
                // ---------------------------------------------
                // Stored face-corner UV.
                // ---------------------------------------------
                renderVertex.uv =
                    face.uvs[corner];
            }
            else
            {
                // ---------------------------------------------
                // Legacy fallback UV generation.
                // ---------------------------------------------

                if (face.vertices.size() == 4)
                {
                    switch (corner)
                    {
                    case 0:
                        renderVertex.uv =
                            glm::vec2(0.0f, 0.0f);
                        break;

                    case 1:
                        renderVertex.uv =
                            glm::vec2(1.0f, 0.0f);
                        break;

                    case 2:
                        renderVertex.uv =
                            glm::vec2(1.0f, 1.0f);
                        break;

                    case 3:
                        renderVertex.uv =
                            glm::vec2(0.0f, 1.0f);
                        break;
                    }
                }
                else if (face.vertices.size() == 3)
                {
                    switch (corner)
                    {
                    case 0:
                        renderVertex.uv =
                            glm::vec2(0.0f, 0.0f);
                        break;

                    case 1:
                        renderVertex.uv =
                            glm::vec2(1.0f, 0.0f);
                        break;

                    case 2:
                        renderVertex.uv =
                            glm::vec2(0.5f, 1.0f);
                        break;
                    }
                }
                else
                {
                    // -----------------------------------------
                    // Temporary planar UV projection for n-gons.
                    // -----------------------------------------

                    const glm::vec3& p =
                        renderVertex.position;

                    const glm::vec3 absNormal =
                        glm::abs(faceNormal);

                    if (absNormal.y >= absNormal.x &&
                        absNormal.y >= absNormal.z)
                    {
                        // Mostly horizontal face:
                        // project X/Z.
                        renderVertex.uv =
                            glm::vec2(
                                p.x + 0.5f,
                                p.z + 0.5f
                            );
                    }
                    else if (
                        absNormal.x >= absNormal.y &&
                        absNormal.x >= absNormal.z)
                    {
                        // Mostly X-facing:
                        // project Z/Y.
                        renderVertex.uv =
                            glm::vec2(
                                p.z + 0.5f,
                                p.y + 0.5f
                            );
                    }
                    else
                    {
                        // Mostly Z-facing:
                        // project X/Y.
                        renderVertex.uv =
                            glm::vec2(
                                p.x + 0.5f,
                                p.y + 0.5f
                            );
                    }
                }
            }
           
            meshData.vertices.push_back(renderVertex);
        }

        /*
         * Triangulate the face using a
         * triangle fan:
         *
         * quad:
         *
         * 0----1
         * |   /|
         * | /  |
         * 3----2
         *
         * triangles:
         * 0,1,2
         * 0,2,3
         *
         * This also works for faces with
         * more than four vertices.
         */
        for (std::size_t corner = 1;
            corner + 1 <
            face.vertices.size();
            ++corner)
        {
            meshData.indices.push_back(
                baseVertex
            );

            meshData.indices.push_back(
                baseVertex +
                static_cast<std::uint32_t>(
                    corner
                    )
            );

            meshData.indices.push_back(
                baseVertex +
                static_cast<std::uint32_t>(
                    corner + 1
                    )
            );
        }
    }

    

    // =================================================
    // CALCULATE TANGENTS
    // =================================================

    // Start all tangents at zero.
    for (MeshVertex& vertex : meshData.vertices)
    {
        vertex.tangent =
            glm::vec3(0.0f);
    }


    // Calculate a tangent for every triangle.
    for (std::size_t index = 0;
        index + 2 < meshData.indices.size();
        index += 3)
    {
        const std::uint32_t i0 =
            meshData.indices[index + 0];

        const std::uint32_t i1 =
            meshData.indices[index + 1];

        const std::uint32_t i2 =
            meshData.indices[index + 2];


        if (i0 >= meshData.vertices.size() ||
            i1 >= meshData.vertices.size() ||
            i2 >= meshData.vertices.size())
        {
            continue;
        }


        MeshVertex& v0 =
            meshData.vertices[i0];

        MeshVertex& v1 =
            meshData.vertices[i1];

        MeshVertex& v2 =
            meshData.vertices[i2];


        const glm::vec3 edge1 =
            v1.position -
            v0.position;

        const glm::vec3 edge2 =
            v2.position -
            v0.position;


        const glm::vec2 deltaUV1 =
            v1.uv -
            v0.uv;

        const glm::vec2 deltaUV2 =
            v2.uv -
            v0.uv;


        const float denominator =
            deltaUV1.x * deltaUV2.y -
            deltaUV2.x * deltaUV1.y;


        // Degenerate UV mapping.
        if (std::abs(denominator) <=
            0.000001f)
        {
            continue;
        }


        const float inverse =
            1.0f /
            denominator;


        glm::vec3 tangent =
            inverse *
            (
                edge1 * deltaUV2.y -
                edge2 * deltaUV1.y
                );


        v0.tangent += tangent;
        v1.tangent += tangent;
        v2.tangent += tangent;
    }


    // =================================================
    // NORMALIZE TANGENTS
    // =================================================
    for (MeshVertex& vertex :
        meshData.vertices)
    {
        // Make tangent perpendicular
        // to the vertex normal.
        vertex.tangent =
            vertex.tangent -
            vertex.normal *
            glm::dot(
                vertex.normal,
                vertex.tangent
            );


        const float tangentLength =
            glm::length(
                vertex.tangent
            );


        if (tangentLength >
            0.000001f)
        {
            vertex.tangent /=
                tangentLength;
        }
        else
        {
            glm::vec3 reference =
                std::abs(vertex.normal.y) <
                0.999f
                ? glm::vec3(0.0f, 1.0f, 0.0f)
                : glm::vec3(1.0f, 0.0f, 0.0f);


            vertex.tangent =
                glm::normalize(
                    glm::cross(
                        reference,
                        vertex.normal
                    )
                );
        }
    }
   
	// ================================================= End Tangent Calculation =================================================

    if (meshData.vertices.empty())
    {
        BOX_LOG_ERROR(
            "MeshEditing::BuildRenderMesh: "
            "No render vertices were generated"
        );

        return false;
    }

    if (meshData.indices.empty())
    {
        BOX_LOG_ERROR(
            "MeshEditing::BuildRenderMesh: "
            "No triangle indices were generated"
        );

        return false;
    }

    BOX_LOG_INFO(
        "Built render mesh: "
        << meshData.vertices.size()
        << " vertices, "
        << meshData.indices.size()
        << " indices"
    );

    return true;
   
}

const std::vector<EditVertex>&
MeshEditing::GetVertices() const
{
    return m_vertices;
}

const std::vector<EditEdge>&
MeshEditing::GetEdges() const
{
    return m_edges;
}

const std::vector<EditFace>&

MeshEditing::GetFaces() const
{
    return m_faces;
}

// ####################################################################################################################
// ############################################ Mesh Editing add edge LoopCut #########################################
// ####################################################################################################################
std::vector<std::size_t> MeshEditing::FindEdgeRing(std::size_t startEdgeIndex) const
//std::vector<std::size_t> MeshEditing::FindEdgeLoop(std::size_t startEdgeIndex) const

{
    //std::vector<std::size_t> loopEdges;
    std::vector<std::size_t> ringEdges;

    // -------------------------------------------------
    // Validate starting edge.
    // -------------------------------------------------

    if (startEdgeIndex >= m_edges.size())
    {
        return ringEdges;
    }


    // Always include the clicked edge.
    ringEdges.push_back(
        startEdgeIndex
    );


    // -------------------------------------------------
    // Walk in one direction from an edge.
    // -------------------------------------------------

    auto WalkDirection =
        [&](std::size_t firstEdge,
            std::size_t firstFace)
    {
        std::size_t currentEdge =
            firstEdge;

       // std::size_t previousFace = static_cast<std::size_t>(-1);

        std::size_t currentFace =
            firstFace;


        // Safety guard against malformed topology.
        const std::size_t maxSteps =
            m_edges.size() + 1;


        for (std::size_t step = 0;
            step < maxSteps;
            ++step)
        {
            if (currentFace >= m_faces.size())
            {
                break;
            }


            const EditFace& face =
                m_faces[currentFace];


            // -----------------------------------------
            // For now edge loops only travel cleanly
            // through quad faces.
            // -----------------------------------------

            if (face.vertices.size() != 4)
            {
                break;
            }


            const EditEdge& edge =
                m_edges[currentEdge];


            // -----------------------------------------
            // Find which side of this quad is our
            // current edge.
            // -----------------------------------------

            int edgeSide = -1;

            for (int side = 0;
                side < 4;
                ++side)
            {
                const std::size_t a =
                    face.vertices[side];

                const std::size_t b =
                    face.vertices[
                        (side + 1) % 4
                    ];


                if ((a == edge.vertexA &&
                    b == edge.vertexB) ||
                    (a == edge.vertexB &&
                        b == edge.vertexA))
                {
                    edgeSide = side;
                    break;
                }
            }


            if (edgeSide == -1)
            {
                break;
            }


            // -----------------------------------------
            // Opposite side of a quad is two sides
            // away.
            //
            // 0 -> 2
            // 1 -> 3
            // 2 -> 0
            // 3 -> 1
            // -----------------------------------------

            const int oppositeSide =
                (edgeSide + 2) % 4;


            const std::size_t oppositeA =
                face.vertices[
                    oppositeSide
                ];

            const std::size_t oppositeB =
                face.vertices[
                    (oppositeSide + 1) % 4
                ];


            const std::size_t oppositeEdge =
                FindEdgeIndex(
                    oppositeA,
                    oppositeB
                );


            if (oppositeEdge ==
                static_cast<std::size_t>(-1))
            {
                break;
            }


            // We've returned to the beginning.
            if (oppositeEdge ==
                startEdgeIndex)
            {
                break;
            }


            // Prevent duplicates.
            if (std::find(
                ringEdges.begin(),
                ringEdges.end(),
                oppositeEdge) ==
                ringEdges.end())
            {
                ringEdges.push_back(
                    oppositeEdge
                );
            }
            else
            {
                break;
            }


            // -----------------------------------------
            // Find the next quad connected to the
            // opposite edge.
            // -----------------------------------------

            const EditEdge& nextEdge =
                m_edges[oppositeEdge];

            std::size_t nextFace =
                static_cast<std::size_t>(-1);


            for (std::size_t faceIndex = 0;
                faceIndex < m_faces.size();
                ++faceIndex)
            {
                if (faceIndex == currentFace)
                {
                    continue;
                }


                const EditFace& candidate =
                    m_faces[faceIndex];


                if (FaceContainsEdge(
                    candidate,
                    nextEdge.vertexA,
                    nextEdge.vertexB))
                {
                    nextFace =
                        faceIndex;

                    break;
                }
            }


            if (nextFace ==
                static_cast<std::size_t>(-1))
            {
                break;
            }


            // previousFace = currentFace;

            currentFace =
                nextFace;

            currentEdge =
                oppositeEdge;
        }
    };


    // -------------------------------------------------
    // Find every face touching the starting edge.
    //
    // Normally:
    // interior edge = 2 faces
    // boundary edge = 1 face
    // -------------------------------------------------

    const EditEdge& startEdge =
        m_edges[startEdgeIndex];


    std::vector<std::size_t>
        startFaces;


    for (std::size_t faceIndex = 0;
        faceIndex < m_faces.size();
        ++faceIndex)
    {
        if (FaceContainsEdge(
            m_faces[faceIndex],
            startEdge.vertexA,
            startEdge.vertexB))
        {
            startFaces.push_back(
                faceIndex
            );
        }
    }


    // -------------------------------------------------
    // Walk away from the clicked edge through each
    // attached face.
    //
    // Walking both directions is important for an
    // open edge loop.
    // -------------------------------------------------

    for (const std::size_t faceIndex :
    startFaces)
    {
        WalkDirection(
            startEdgeIndex,
            faceIndex
        );
    }


    

    return ringEdges;
}

std::vector<std::size_t> MeshEditing::FindEdgeLoop(std::size_t startEdgeIndex) const
{
   
    std::vector<std::size_t> loopEdges;

    const std::size_t invalid =
        static_cast<std::size_t>(-1);


    if (startEdgeIndex >= m_edges.size())
    {
        return loopEdges;
    }


    // Always include clicked edge.
    loopEdges.push_back(
        startEdgeIndex
    );


    const EditEdge& startEdge =
        m_edges[startEdgeIndex];

    // =================================================
    // N-GON BOUNDARY LOOP
    //
    // Cylinder top/bottom caps are n-gons.
    // If the selected edge belongs to one,
    // select the complete boundary of that face.
    // =================================================

    for (const EditFace& face :
        m_faces)
    {
        // Regular quad topology is handled
        // by the normal edge-loop code below.
        if (face.vertices.size() <= 4)
        {
            continue;
        }


        // Does this n-gon contain our clicked edge?
        if (!FaceContainsEdge(
            face,
            startEdge.vertexA,
            startEdge.vertexB))
        {
            continue;
        }


        // We found the n-gon containing the edge.
        // Replace the current result with the
        // complete boundary of that face.
        loopEdges.clear();


        for (std::size_t index = 0;
            index < face.vertices.size();
            ++index)
        {
            const std::size_t vertexA =
                face.vertices[index];

            const std::size_t vertexB =
                face.vertices[
                    (index + 1) %
                        face.vertices.size()
                ];


            const std::size_t edgeIndex =
                FindEdgeIndex(
                    vertexA,
                    vertexB
                );


            if (edgeIndex != invalid)
            {
                loopEdges.push_back(
                    edgeIndex
                );
            }
        }


        // We have the complete n-gon boundary,
        // so no normal traversal is required.
        return loopEdges;
    }


    // -------------------------------------------------
    // Returns true if two edges belong to the
    // same face.
    // -------------------------------------------------

    auto EdgesShareFace =
        [&](std::size_t edgeAIndex,
            std::size_t edgeBIndex)
    {
        if (edgeAIndex >= m_edges.size() ||
            edgeBIndex >= m_edges.size())
        {
            return false;
        }


        const EditEdge& edgeA =
            m_edges[edgeAIndex];

        const EditEdge& edgeB =
            m_edges[edgeBIndex];


        for (const EditFace& face :
            m_faces)
        {
            const bool containsA =
                FaceContainsEdge(
                    face,
                    edgeA.vertexA,
                    edgeA.vertexB
                );

            if (!containsA)
            {
                continue;
            }


            const bool containsB =
                FaceContainsEdge(
                    face,
                    edgeB.vertexA,
                    edgeB.vertexB
                );


            if (containsB)
            {
                return true;
            }
        }


        return false;
    };


    // -------------------------------------------------
    // Walk from one endpoint of the clicked edge.
    // -------------------------------------------------

    auto WalkDirection =
        [&](std::size_t startVertex)
    {
        std::size_t currentVertex =
            startVertex;

        std::size_t incomingEdge =
            startEdgeIndex;


        const std::size_t maxSteps =
            m_edges.size() + 1;


        for (std::size_t step = 0;
            step < maxSteps;
            ++step)
        {
            std::size_t nextEdge =
                invalid;


            // -----------------------------------------
            // Examine every edge attached to the
            // current vertex.
            // -----------------------------------------

            for (std::size_t edgeIndex = 0;
                edgeIndex < m_edges.size();
                ++edgeIndex)
            {
                if (edgeIndex == incomingEdge)
                {
                    continue;
                }


                const EditEdge& candidate =
                    m_edges[edgeIndex];


                const bool connected =
                    candidate.vertexA ==
                    currentVertex ||
                    candidate.vertexB ==
                    currentVertex;


                if (!connected)
                {
                    continue;
                }


                // -------------------------------------
                // A real loop continuation should be
                // the edge opposite the incoming edge
                // in the topology.
                //
                // Therefore it must NOT share a face
                // with the incoming edge.
                // -------------------------------------

                if (!EdgesShareFace(
                    incomingEdge,
                    edgeIndex))
                {
                    // More than one valid candidate
                    // means ambiguous / irregular
                    // topology.
                    if (nextEdge != invalid)
                    {
                        nextEdge =
                            invalid;

                        break;
                    }


                    nextEdge =
                        edgeIndex;
                }
            }


            // No clean continuation.
            if (nextEdge == invalid)
            {
                break;
            }


            // Closed loop.
            if (nextEdge ==
                startEdgeIndex)
            {
                break;
            }


            // Prevent duplicates / infinite walks.
            if (std::find(
                loopEdges.begin(),
                loopEdges.end(),
                nextEdge) !=
                loopEdges.end())
            {
                break;
            }


            loopEdges.push_back(
                nextEdge
            );


            // -----------------------------------------
            // Move to the other end of nextEdge.
            // -----------------------------------------

            const EditEdge& edge =
                m_edges[nextEdge];


            const std::size_t nextVertex =
                edge.vertexA == currentVertex
                ? edge.vertexB
                : edge.vertexA;


            currentVertex =
                nextVertex;

            incomingEdge =
                nextEdge;
        }
    };


    // Walk both ways from the clicked edge.
    WalkDirection(
        startEdge.vertexA
    );

    WalkDirection(
        startEdge.vertexB
    );


    return loopEdges;
}


std::size_t MeshEditing::FindEdgeIndex(std::size_t vertexA, std::size_t vertexB) const
{
    for (std::size_t edgeIndex = 0;
        edgeIndex < m_edges.size();
        ++edgeIndex)
    {
        const EditEdge& edge =
            m_edges[edgeIndex];

        const bool same =
            edge.vertexA == vertexA &&
            edge.vertexB == vertexB;

        const bool reversed =
            edge.vertexA == vertexB &&
            edge.vertexB == vertexA;

        if (same || reversed)
        {
            return edgeIndex;
        }
    }

    return static_cast<std::size_t>(-1);
}


bool MeshEditing::FaceContainsEdge(const EditFace & face, std::size_t vertexA, std::size_t vertexB) const
{
        if (face.vertices.size() < 2)
        {
            return false;
        }

        for (std::size_t index = 0;
            index < face.vertices.size();
            ++index)
        {
            const std::size_t a =
                face.vertices[index];

            const std::size_t b =
                face.vertices[
                    (index + 1) %
                        face.vertices.size()
                ];

            if ((a == vertexA &&
                b == vertexB) ||
                (a == vertexB &&
                    b == vertexA))
            {
                return true;
            }
        }
    return false;
}


