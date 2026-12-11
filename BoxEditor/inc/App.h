#pragma once
#include <memory>
#include <ImGuiLayer.h>
#include "panels\MainMenuBar.h"
#include "panels\SceneViewportPanel.h"
#include "panels\SceneCollectionPanel.h"
#include "panels\ObjectExplorerPanel.h"

#include <UI/EditorIcons.h>
#include <fileManager\mbxManager.h> 
#include <miniBoxLog.h>
#include "panels\EcosystemPanel.h"
#include "panels/PanelMakerPanel.h"

#include <fileManager/objManager.h>

class BoxWindow;
class EditorIcons;
class BoxEngine;
class EditorInput;
class ObjectExplorerPanel;
class HelpPanel;
class RenderPanel;
class MaterialEditorPanel;
class MaterialDisplayPanel;
class ParticleSystemPanel;
class EcosystemPanel;
class UVPanel;

class App
{
public:
	App();
	~App();

	bool Init(); // Initialize the window and ImGui context
	int Run();        // set the main loop
	void Shutdown();

private:
	float m_deltaTime = 0.0f;
	float m_lastFrameTime = 0.0f;

	void HandleMenuAction(MenuAction action, BoxEngine& engine);		// Handle actions from the main menu bar
	void HandleViewportAction(ViewportAction action, BoxEngine& engine); // Handle actions from the main menu and viewport panels
	void HandleInput();							// Handle input events
	bool m_isRunning = false;						// Flag to indicate if the application is running
	std::unique_ptr<BoxWindow> m_window;			// BoxWindow instance for managing the application window
	std::unique_ptr<EditorIcons> m_editorIcons;		// EditorIcons instance for managing editor icons
	std::unique_ptr<EditorInput> m_input;		// EditorInput instance for managing input

	std::unique_ptr<BoxEngine> m_engine;			// BoxEngine instance for rendering and scene management

	// Imgui Initialize panels for the main window
	std::unique_ptr<ImGuiLayer> m_imgui;
	std::unique_ptr<MainMenuBar> m_imgMenu;			// menu bar panel for ImGui
	std::unique_ptr<SceneViewportPanel> m_imgScene; // Scene panel for ImGui
	std::unique_ptr<SceneCollectionPanel> m_imgSceneCollection; // Scene Collection for ImGui
	std::unique_ptr<SceneViewportPanel> m_sceneViewport; // Scene Viewport panel for ImGui
	std::unique_ptr<ObjectExplorerPanel> m_imgObjectExplorer; // Object Explorer panel for ImGui

	// Ecosystem, Rocks, floor, water, terrain, grass, plants & tree generation 
	std::unique_ptr<EcosystemPanel> m_ecosystemPanel;

	// Panel Maker - Pipes, Corridors, Greebles and Cables
	std::unique_ptr<PanelMakerPanel> m_panelMakerPanel;

	std::unique_ptr<mbxManager>m_mbxManager;

	std::unique_ptr<MaterialEditorPanel> m_materialEditorPanel; // Material Editor panel for ImGui

	std::unique_ptr<MaterialDisplayPanel> m_materialDisplayPanel; // Material Display panel for ImGui

	std::unique_ptr<ParticleSystemPanel> m_particleSystemPanel; // Particle System panel for ImGui

	std::unique_ptr<RenderPanel> m_renderPanel; // Render panel for ImGui	

	std::unique_ptr<HelpPanel> m_helpPanel; // Help panel for ImGui

	std::unique_ptr<UVPanel> m_uvPanel; // UV panel for ImGui

	// ------------------------------- Ecosystem Panel -------------------------------

	void HandleEcoSystemAction(EcoSystemAction action);

	int m_generatedTreeTrunkID = -1;	// ID of the generated tree trunk entity so we can join it with the leaves entity
	int m_generatedTreeLeavesID = -1;	// ID of the generated tree leaves entity so we can join it with the trunk entity
	int m_treeIndex = 1;				// Index for the generated tree entities so we can give them unique names

	// ------------------------------- Panel Maker Panel -------------------------------
	void HandlePanelMakerAction(PanelMakerAction action);
	

private: 

	void RebuildImportedMaterialSlots(BoxEngine& engine, Entity& entity,
		const MBXImportData& importedData
	);

	std::unique_ptr<objManager> m_objManager;
};