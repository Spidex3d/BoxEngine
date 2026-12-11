#include "panels/PanelMakerPanel.h"

#include <BoxEngine.h>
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

PanelMakerAction PanelMakerPanel::PipesTab(
    BoxEngine& engine)
{
    PanelMakerAction action =
        PanelMakerAction::None;

    ImGui::Text("Straight Pipe Generator");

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
            &m_pipeRadius,
            0.01f,
            0.10f,
            "%.3f"
        );

        ImGui::SetNextItemWidth(140.0f);

        ImGui::InputFloat(
            "Length",
            &m_pipeLength,
            0.10f,
            1.0f,
            "%.3f"
        );

        ImGui::SetNextItemWidth(140.0f);

        ImGui::InputFloat(
            "Wall Thickness",
            &m_pipeWallThickness,
            0.005f,
            0.01f,
            "%.3f"
        );

        ImGui::SetNextItemWidth(140.0f);

        ImGui::InputInt(
            "Radial Segments",
            &m_pipeSectors
        );
    }

    // =================================================
    // VALIDATE SETTINGS
    // =================================================

    if (!std::isfinite(m_pipeRadius))
        m_pipeRadius = 0.15f;

    if (!std::isfinite(m_pipeLength))
        m_pipeLength = 2.0f;

    if (!std::isfinite(m_pipeWallThickness))
        m_pipeWallThickness = 0.02f;

    m_pipeRadius = std::clamp(
        m_pipeRadius, 0.01f, 10.0f
    );

    m_pipeLength = std::clamp(
        m_pipeLength, 0.01f, 100.0f
    );

    m_pipeWallThickness = std::clamp(
        m_pipeWallThickness,
        0.001f,
        m_pipeRadius * 0.95f
    );

    m_pipeSectors = std::clamp(
        m_pipeSectors, 3, 128
    );

    ImGui::Spacing();

    // =================================================
    // PIPE INFORMATION
    // =================================================

    ImGui::SeparatorText("Pipe Information");

    const float outsideDiameter =
        m_pipeRadius * 2.0f;

    const float insideDiameter =
        (m_pipeRadius - m_pipeWallThickness) * 2.0f;

    const int vertexCount =
        m_pipeSectors * 4;

    const int edgeCount =
        m_pipeSectors * 8;

    const int faceCount =
        m_pipeSectors * 4;

    const int triangleCount =
        faceCount * 2;

    ImGui::Text(
        "Outside Diameter: %.3f m",
        outsideDiameter
    );

    ImGui::Text(
        "Inside Diameter: %.3f m",
        insideDiameter
    );

    ImGui::Spacing();

    ImGui::Text("Vertices: %d", vertexCount);
    ImGui::Text("Edges: %d", edgeCount);
    ImGui::Text("Faces: %d", faceCount);
    ImGui::Text("Triangles: %d", triangleCount);

    ImGui::Spacing();

    // =================================================
    // PIPE GENERATION
    // =================================================

    ImGui::SeparatorText("Pipe Generation");

    if (ImGui::Button(
        "Generate Pipe",
        ImVec2(160.0f, 32.0f)))
    {
        action = PanelMakerAction::AddPipe;
    }

    ImGui::SameLine();

    if (ImGui::Button(
        "Reset",
        ImVec2(100.0f, 32.0f)))
    {
        m_pipeRadius = 0.15f;

        m_pipeLength = 2.0f;

        m_pipeWallThickness = 0.02f;

        m_pipeSectors = 32;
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