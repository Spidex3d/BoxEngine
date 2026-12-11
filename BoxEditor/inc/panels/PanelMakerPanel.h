#pragma once

#include <mesh/PipeSettings.h>

class BoxEngine;

// =====================================================
// PANEL MAKER ACTIONS
// =====================================================

enum class PanelMakerAction
{
    None,
    AddPipe,
    RegeneratePipe
};

// =====================================================
// PANEL MAKER PANEL
// =====================================================

class PanelMakerPanel
{
public:

    PanelMakerPanel() = default;
    ~PanelMakerPanel();

    bool Initialize();

    void Open();
    void Close();

    bool IsOpen() const;

    PanelMakerAction Draw(BoxEngine& engine);

    // =================================================
    // PIPE GENERATOR SETTINGS
    // =================================================

    const PipeSettings& GetPipeSettings() const
    {
        return m_pipeSettings;
    }

private:

    bool m_isOpen = false;

    // =================================================
    // PANEL MAKER TABS
    // =================================================

    PanelMakerAction PipesTab(BoxEngine& engine);

    void CorridorsTab(BoxEngine& engine);

    void GreeblesTab(BoxEngine& engine);

    void CablesTab(BoxEngine& engine);

    void PillarsTab(BoxEngine& engine);

    // =================================================
    // PIPE SETTINGS
    // =================================================

    PipeSettings m_pipeSettings;

};

//#pragma once
//
//class BoxEngine;
//
//// =====================================================
//// PANEL MAKER ACTIONS
//// =====================================================
//
//enum class PanelMakerAction
//{
//    None,
//    AddPipe
//};
//
//// =====================================================
//// PANEL MAKER PANEL
//// =====================================================
//
//class PanelMakerPanel
//{
//public:
//
//    PanelMakerPanel() = default;
//    ~PanelMakerPanel();
//
//    bool Initialize();
//
//    void Open();
//    void Close();
//
//    bool IsOpen() const;
//
//    PanelMakerAction Draw(BoxEngine& engine);
//
//    // =================================================
//    // PIPE GENERATOR GETTERS
//    // =================================================
//
//    float GetPipeRadius() const
//    {
//        return m_pipeRadius;
//    }
//
//    float GetPipeLength() const
//    {
//        return m_pipeLength;
//    }
//
//    float GetPipeWallThickness() const
//    {
//        return m_pipeWallThickness;
//    }
//
//    int GetPipeSectors() const
//    {
//        return m_pipeSectors;
//    }
//
//private:
//
//    bool m_isOpen = false;
//
//    // =================================================
//    // PANEL MAKER TABS
//    // =================================================
//
//    PanelMakerAction PipesTab(BoxEngine& engine);
//
//    void CorridorsTab(BoxEngine& engine);
//
//    void GreeblesTab(BoxEngine& engine);
//
//    void CablesTab(BoxEngine& engine);
//
//    // =================================================
//    // PIPE GENERATOR SETTINGS
//    // =================================================
//
//    float m_pipeRadius = 0.15f;
//
//    float m_pipeLength = 2.0f;
//
//    float m_pipeWallThickness = 0.02f;
//
//    int m_pipeSectors = 32;
//
//};