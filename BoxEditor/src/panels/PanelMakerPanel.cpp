#include "panels/PanelMakerPanel.h"

#include <BoxEngine.h>
#include <entity/Entity.h>
#include <imgui/imgui.h>
#include <miniBoxLog.h>
#include <algorithm>
#include <cmath>

// =====================================================
// INITIALIZE
// =====================================================

PanelMakerPanel::~PanelMakerPanel() = default;

bool PanelMakerPanel::Initialize()
{
    BOX_LOG_INFO("PanelMakerPanel initialized");

    return true;
}

// =====================================================
// OPEN / CLOSE
// =====================================================

void PanelMakerPanel::Open()
{
    m_isOpen = true;

    BOX_LOG_INFO("PanelMakerPanel opened");
}

void PanelMakerPanel::Close()
{
    m_isOpen = false;
}

bool PanelMakerPanel::IsOpen() const
{
    return m_isOpen;
}

// =====================================================
// DRAW PANEL MAKER
// =====================================================

PanelMakerAction PanelMakerPanel::Draw(
    BoxEngine& engine)
{
    PanelMakerAction action =
        PanelMakerAction::None;

    if (!m_isOpen)
    {
        return action;
    }

    ImGui::SetNextWindowSize(
        ImVec2(500.0f, 450.0f),
        ImGuiCond_FirstUseEver
    );

    if (!ImGui::Begin(
        "Panel Maker",
        &m_isOpen,
        ImGuiWindowFlags_NoCollapse))
    {
        ImGui::End();

        return action;
    }

    // =================================================
    // PANEL MAKER TABS
    // =================================================

    if (ImGui::BeginTabBar("##PanelMakerTabs"))
    {
        // ---------------------------------------------
        // PIPES
        // ---------------------------------------------

        if (ImGui::BeginTabItem("Pipes"))
        {
            action = PipesTab(engine);

            ImGui::EndTabItem();
        }

        // ---------------------------------------------
        // CORRIDORS
        // ---------------------------------------------

        if (ImGui::BeginTabItem("Corridors"))
        {
            CorridorsTab(engine);

            ImGui::EndTabItem();
        }

        // ---------------------------------------------
        // GREEBLES
        // ---------------------------------------------

        if (ImGui::BeginTabItem("Greebles"))
        {
            GreeblesTab(engine);

            ImGui::EndTabItem();
        }

        // ---------------------------------------------
        // CABLES
        // ---------------------------------------------

        if (ImGui::BeginTabItem("Cables"))
        {
            CablesTab(engine);

            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::End();

    return action;
}

// =====================================================
// PIPE GENERATOR TAB
// =====================================================

// =====================================================
// PIPE GENERATOR TAB
// =====================================================

PanelMakerAction PanelMakerPanel::PipesTab(
    BoxEngine& engine)
{
    PanelMakerAction action =
        PanelMakerAction::None;

    PipeSettings& settings = m_pipeSettings;

    ImGui::Text("Procedural Pipe Generator");

    ImGui::Spacing();

    // =================================================
    // PIPE TYPE
    // =================================================

    const char* pipeTypes[] =
    {
        "Straight Pipe",
        "45 Degree Bend",
        "90 Degree Bend"
    };

    int pipeType =
        static_cast<int>(settings.type);

    ImGui::SetNextItemWidth(180.0f);

    if (ImGui::Combo(
        "Pipe Type",
        &pipeType,
        pipeTypes,
        IM_ARRAYSIZE(pipeTypes)))
    {
        settings.type =
            static_cast<PipeType>(pipeType);
    }

    const bool isBend =
        settings.type != PipeType::Straight;

    ImGui::Spacing();

    // =================================================
    // PIPE GEOMETRY
    // =================================================

    if (ImGui::CollapsingHeader(
        "Pipe Geometry",
        ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::SetNextItemWidth(140.0f);

        ImGui::InputFloat(
            "Radius",
            &settings.radius,
            0.01f,
            0.10f,
            "%.3f"
        );

        // Length only applies to straight pipes.

        if (!isBend)
        {
            ImGui::SetNextItemWidth(140.0f);

            ImGui::InputFloat(
                "Length",
                &settings.length,
                0.10f,
                1.0f,
                "%.3f"
            );
        }

        ImGui::SetNextItemWidth(140.0f);

        ImGui::InputFloat(
            "Wall Thickness",
            &settings.wallThickness,
            0.005f,
            0.01f,
            "%.3f"
        );

        ImGui::SetNextItemWidth(140.0f);

        ImGui::InputInt(
            "Radial Segments",
            &settings.sectors
        );
    }

    // =================================================
    // BEND SETTINGS
    // =================================================

    if (isBend)
    {
        ImGui::Spacing();

        if (ImGui::CollapsingHeader(
            "Bend Settings",
            ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::SetNextItemWidth(140.0f);

            ImGui::InputFloat(
                "Bend Radius",
                &settings.bendRadius,
                0.05f,
                0.10f,
                "%.3f"
            );

            ImGui::SetNextItemWidth(140.0f);

            ImGui::InputInt(
                "Bend Segments",
                &settings.bendSegments
            );
        }
    }

    // =================================================
    // FLANGE SETTINGS
    // =================================================

    ImGui::Spacing();

    if (ImGui::CollapsingHeader(
        "Flange Settings",
        ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Checkbox(
            isBend ?
            "End Flange" :
            "Top Flange",

            &settings.topFlange
        );

        ImGui::Checkbox(
            isBend ?
            "Start Flange" :
            "Bottom Flange",

            &settings.bottomFlange
        );

        const bool hasFlanges =
            settings.topFlange ||
            settings.bottomFlange;

        ImGui::BeginDisabled(!hasFlanges);

        ImGui::SetNextItemWidth(140.0f);

        ImGui::InputFloat(
            "Flange Radius",
            &settings.flangeRadius,
            0.01f,
            0.05f,
            "%.3f"
        );

        ImGui::SetNextItemWidth(140.0f);

        ImGui::InputFloat(
            "Flange Thickness",
            &settings.flangeThickness,
            0.005f,
            0.01f,
            "%.3f"
        );

        ImGui::EndDisabled();
    }

    // =================================================
    // VALIDATE PIPE SETTINGS
    // =================================================

    if (!std::isfinite(settings.radius))
        settings.radius = 0.15f;

    if (!std::isfinite(settings.length))
        settings.length = 2.0f;

    if (!std::isfinite(settings.wallThickness))
        settings.wallThickness = 0.02f;

    settings.radius = std::clamp(
        settings.radius,
        0.01f,
        10.0f
    );

    settings.length = std::clamp(
        settings.length,
        0.01f,
        100.0f
    );

    settings.wallThickness = std::clamp(
        settings.wallThickness,
        0.001f,
        settings.radius * 0.95f
    );

    settings.sectors = std::clamp(
        settings.sectors,
        3,
        128
    );

    // =================================================
    // VALIDATE BEND SETTINGS
    // =================================================

    if (!std::isfinite(settings.bendRadius))
        settings.bendRadius = 0.40f;

    settings.bendRadius = std::clamp(
        settings.bendRadius,
        settings.radius + 0.01f,
        100.0f
    );

    settings.bendSegments = std::clamp(
        settings.bendSegments,
        2,
        128
    );

    // =================================================
    // VALIDATE FLANGE SETTINGS
    // =================================================

    const int flangeCount =
        static_cast<int>(settings.topFlange) +
        static_cast<int>(settings.bottomFlange);

    if (!std::isfinite(settings.flangeRadius))
        settings.flangeRadius = 0.21f;

    if (!std::isfinite(settings.flangeThickness))
        settings.flangeThickness = 0.05f;

    if (flangeCount > 0)
    {
        float maxFlangeRadius =
            settings.radius * 4.0f;

        // Prevent oversized flanges from crossing
        // the centre of the bend.

        if (isBend)
        {
            maxFlangeRadius = std::min(
                maxFlangeRadius,
                settings.bendRadius - 0.001f
            );
        }

        settings.flangeRadius = std::clamp(
            settings.flangeRadius,
            settings.radius + 0.001f,
            maxFlangeRadius
        );

        float maxFlangeThickness = 1.0f;

        if (!isBend)
        {
            maxFlangeThickness =
                (settings.length * 0.90f) /
                static_cast<float>(flangeCount);
        }

        settings.flangeThickness = std::clamp(
            settings.flangeThickness,
            0.001f,
            maxFlangeThickness
        );
    }

    // =================================================
    // PIPE INFORMATION
    // =================================================

    ImGui::Spacing();

    ImGui::SeparatorText("Pipe Information");

    const float outsideDiameter =
        settings.radius * 2.0f;

    const float insideDiameter =
        (settings.radius -
            settings.wallThickness) * 2.0f;

    ImGui::Text(
        "Outside Diameter: %.3f m",
        outsideDiameter
    );

    ImGui::Text(
        "Inside Diameter: %.3f m",
        insideDiameter
    );

    if (flangeCount > 0)
    {
        ImGui::Text(
            "Flange Diameter: %.3f m",
            settings.flangeRadius * 2.0f
        );
    }

    int ringCount = 0;

    // =================================================
    // BEND INFORMATION
    // =================================================

    if (isBend)
    {
        const float angleDegrees =
            settings.type == PipeType::Bend45
            ? 45.0f
            : 90.0f;

        constexpr float PI =
            3.14159265358979323846f;

        const float angleRadians =
            angleDegrees * PI / 180.0f;

        const float arcLength =
            settings.bendRadius * angleRadians;

        const float totalLength =
            arcLength +
            settings.flangeThickness *
            flangeCount;

        ImGui::Text(
            "Bend Angle: %.0f degrees",
            angleDegrees
        );

        ImGui::Text(
            "Arc Length: %.3f m",
            arcLength
        );

        ImGui::Text(
            "Centreline Length: %.3f m",
            totalLength
        );

        ringCount =
            2 * (settings.bendSegments + 1) +
            flangeCount * 3;
    }
    else
    {
        ImGui::Text(
            "Overall Length: %.3f m",
            settings.length
        );

        ringCount =
            4 + flangeCount * 2;
    }

    // =================================================
    // GEOMETRY COUNTS
    // =================================================

    const int vertexCount =
        settings.sectors * ringCount;

    const int edgeCount =
        vertexCount * 2;

    const int faceCount =
        vertexCount;

    const int triangleCount =
        faceCount * 2;

    ImGui::Spacing();

    ImGui::Text("Rings: %d", ringCount);
    ImGui::Text("Vertices: %d", vertexCount);
    ImGui::Text("Edges: %d", edgeCount);
    ImGui::Text("Faces: %d", faceCount);
    ImGui::Text("Triangles: %d", triangleCount);

    // =================================================
    // PIPE GENERATION
    // =================================================

    ImGui::Spacing();

    ImGui::SeparatorText("Pipe Generation");

    if (ImGui::Button(
        "Generate Pipe",
        ImVec2(160.0f, 32.0f)))
    {
        action = PanelMakerAction::AddPipe;
    }

    // =================================================
    // CHECK SELECTED ENTITY
    // =================================================

    const Entity* selectedPipe =
        engine.GetSelectedEntity();

    const bool isPipe =
        selectedPipe != nullptr &&
        selectedPipe->GetPrimitiveType() ==
        EntityPrimitiveType::Pipe;

    const bool canRegenerate =
        isPipe &&
        selectedPipe->GetModifiers().empty();

    ImGui::Spacing();

    if (isPipe)
    {
        ImGui::TextColored(
            ImVec4(0.3f, 0.9f, 0.4f, 1.0f),
            "Selected: %s",
            selectedPipe->GetName().c_str()
        );

        if (!canRegenerate)
        {
            ImGui::TextDisabled(
                "Remove modifiers before regenerating."
            );
        }
    }
    else
    {
        ImGui::TextDisabled(
            "No pipe selected"
        );
    }

    // =================================================
    // REGENERATE SELECTED PIPE
    // =================================================

    ImGui::BeginDisabled(!canRegenerate);

    if (ImGui::Button(
        "Regenerate Selected Pipe",
        ImVec2(210.0f, 32.0f)))
    {
        action = PanelMakerAction::RegeneratePipe;
    }

    ImGui::EndDisabled();

    if (canRegenerate)
    {
        ImGui::TextDisabled(
            "Regeneration replaces existing mesh edits."
        );
    }

    // =================================================
    // RESET SETTINGS
    // =================================================

    ImGui::Spacing();

    if (ImGui::Button(
        "Reset",
        ImVec2(100.0f, 32.0f)))
    {
        m_pipeSettings = PipeSettings{};
    }

    return action;
}

// =====================================================
// CORRIDOR GENERATOR TAB
// =====================================================

void PanelMakerPanel::CorridorsTab(
    BoxEngine& engine)
{
    ImGui::Text("Corridor Generator");

    ImGui::Separator();

    ImGui::TextDisabled(
        "Corridor generation coming soon..."
    );
}

// =====================================================
// GREEBLE GENERATOR TAB
// =====================================================

void PanelMakerPanel::GreeblesTab(
    BoxEngine& engine)
{
    ImGui::Text("Greeble Generator");

    ImGui::Separator();

    ImGui::TextDisabled(
        "Greeble generation coming soon..."
    );
}

// =====================================================
// CABLE GENERATOR TAB
// =====================================================

void PanelMakerPanel::CablesTab(
    BoxEngine& engine)
{
    ImGui::Text("Cable Generator");

    ImGui::Separator();

    ImGui::TextDisabled(
        "Cable generation coming soon..."
    );
}

// =====================================================
// COLUMN / PILLAR GENERATOR TAB
// =====================================================

void PanelMakerPanel::PillarsTab(
    BoxEngine& engine)
{
    ImGui::Text("Column / Pillar Generator");

    ImGui::Separator();

    ImGui::TextDisabled(
        "Column and pillar generation coming soon..."
    );
}