#include "App.h"
#include "BoxWindow.h"

#include <BoxEngine.h>
#include <UI/EditorIcons.h>
#include "camera/Camera.h"
#include <EditorInput.h>
#include <imgui/imgui.h>
#include "panels/HelpPanel.h"
#include <panels/MaterialEditorPanel.h>
#include <panels/MaterialDisplayPanel.h>
#include <panels/ParticleSystemPanel.h>
#include <panels/EcosystemPanel.h>
#include <panels/RenderPanel.h>
#include <panels/UVPanel.h>
#include <FileDialog.h>
#include <string>
#include <random>
#include <cstdint>
#include <cmath>
#include <Helpers.h>

#include <mesh/modifiers/AngleExtrude.h>

App::App() = default;
App::~App() = default;

bool App::Init()
{
    WindowConfig config;
    config.width = 1280;
    config.height = 720;
    config.title = "3d Box Editor";
    config.resizable = true;
    config.vsync = true;

    m_window = std::make_unique<BoxWindow>(config);

    if (!m_window->GetWindow())
    {
        BOX_LOG_DEBUG("App: Failed to create BoxWindow");
        m_window.reset();
        return false;
    }

	// ################################### Initialize ImGuiLayer and panels #################################################
	m_imgui = std::make_unique<ImGuiLayer>();                           // ImGuiLayer for the main window docking and rendering
	m_imgMenu = std::make_unique<MainMenuBar>();                        // Main Menu Bar panel for the main window
	m_imgScene = std::make_unique<SceneViewportPanel>();                // Scene Viewport panel for the main window    
	m_imgSceneCollection = std::make_unique<SceneCollectionPanel>();    // Scene Collection panel for the main window
	m_imgObjectExplorer = std::make_unique<ObjectExplorerPanel>();      // Object Explorer panel for the main window

    m_imgui->SetEnableDocking(true);

    if (!m_imgui->Initialize(m_window->GetWindow()))
    {
        BOX_LOG_ERROR("Failed to initialize ImGui");

        m_imgui.reset();
        m_window->Shutdown();
        m_window.reset();

        return false;
    }

	m_editorIcons = std::make_unique<EditorIcons>();  // add the EditorIcons class to manage the icons for the editor

    if (!m_editorIcons->Initialize())
    {
        BOX_LOG_ERROR("Failed to initialize editor icons");
        return false;
    }

    m_sceneViewport = std::make_unique<SceneViewportPanel>();   

    m_input = std::make_unique<EditorInput>();

    if (!m_input->Initialize(
        m_window->GetWindow()))
    {
        BOX_LOG_ERROR(
            "Failed to initialize editor input"
        );

        m_input.reset();
        return false;
    }

	// Initialize the engine after the window and ImGui have been initialized
    m_engine = std::make_unique<BoxEngine>();

    if (!m_engine->Initialize())
    {
        BOX_LOG_ERROR("Failed to initialize BoxEngine");
        m_engine.reset();
        return false;
    }
   
    m_imgObjectExplorer = std::make_unique<ObjectExplorerPanel>();

    if (!m_imgObjectExplorer->Initialize())
    {
        BOX_LOG_ERROR(
            "ObjectExplorerPanel failed to initialize"
        );

        m_imgObjectExplorer.reset();
        return false;
    }
    
	m_renderPanel = std::make_unique<RenderPanel>(); // Render panel for the main window

	m_helpPanel = std::make_unique<HelpPanel>();     // Help panel for the main window

	m_uvPanel = std::make_unique<UVPanel>();         // UV panel for the main window

	m_materialEditorPanel = std::make_unique<MaterialEditorPanel>(); // Material Editor panel for the main window
    

	// ############################## Initialize the Particle System panel for ImGui ###############
	m_particleSystemPanel = std::make_unique<ParticleSystemPanel>();

    if (!m_particleSystemPanel->Initialize())
    {
        BOX_LOG_ERROR("ParticleSystemPanel failed to initialize");

        m_particleSystemPanel.reset();
        return false;
    }


	// ############################## Initialize the Material Editor panel for ImGui ###############
    if (!m_materialEditorPanel->Initialize())
    {
        BOX_LOG_ERROR(
            "MaterialEditorPanel failed to initialize"
        );

        m_materialEditorPanel.reset();
        return false;
    }

    m_materialDisplayPanel = std::make_unique<MaterialDisplayPanel>();

    if (!m_materialDisplayPanel->Initialize())
    {
        BOX_LOG_ERROR("MaterialDisplayPanel failed to initialize");

        m_materialDisplayPanel.reset();
        return false;
    }
    // ------------------------------------------------------------------------------
    // Ecosystem, Rocks, floor, water, terrain, grass, plants & tree generation 
	// ------------------------------------------------------------------------------
    m_ecosystemPanel = std::make_unique<EcosystemPanel>();

    if (!m_ecosystemPanel->Initialize())
    {
        BOX_LOG_ERROR(
            "EcosystemPanel failed to initialize"
        );

        m_ecosystemPanel.reset();

        return false;
    }
	// ------------------------------ End Ecosystem Panel ----------------------------------



    // =====================================================
    // INITIALIZE PANEL MAKER
    // =====================================================

    m_panelMakerPanel =
        std::make_unique<PanelMakerPanel>();

    if (!m_panelMakerPanel->Initialize())
    {
        BOX_LOG_ERROR(
            "PanelMakerPanel failed to initialize"
        );

        m_panelMakerPanel.reset();

        return false;
    }

	// ----------------------------------------- End Initialize Panel Maker -----------------------------------------

    // test texture units
    GLint maxTextureUnits = 0;

    glGetIntegerv(
        GL_MAX_TEXTURE_IMAGE_UNITS,
        &maxTextureUnits
    );

    std::cout
        << "Maximum Fragment Texture Units: "
        << maxTextureUnits
        << std::endl;
    GLint maxCombinedUnits = 0;

    glGetIntegerv(
        GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS,
        &maxCombinedUnits
    );

    std::cout
        << "Maximum Combined Texture Units: "
        << maxCombinedUnits
        << std::endl;

    // end test
   
    m_mbxManager = std::make_unique<mbxManager>();
    m_objManager = std::make_unique<objManager>();

    m_isRunning = true;

    BOX_LOG_INFO("App initialized successfully");
    return true;
}

int App::Run()
{
	m_window->SetIcon(m_window->GetWindow()); // set the window icon from the assets folder

    if (!m_window || !m_window->GetWindow())
    {
        BOX_LOG_DEBUG("App::Run called without a valid window");
        return -1;
    }

    GLFWwindow* nativeWindow = m_window->GetWindow();
        bool dockspaceOpen = true;

    m_lastFrameTime = static_cast<float>(glfwGetTime());
        
    while (m_isRunning && !glfwWindowShouldClose(nativeWindow))
    {
        const float currentFrameTime = static_cast<float>(glfwGetTime());
        m_deltaTime = currentFrameTime - m_lastFrameTime;
        m_lastFrameTime = currentFrameTime;

		m_input->BeginFrame(); // Begin a new input frame for the EditorInput class mouse and keyboard input handling

        glfwPollEvents();

        glClearColor(0.15f, 0.18f, 0.22f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

		m_input->Update(); // Update input with a fixed delta time (for now)
		HandleInput(); // Handle input events

		m_imgui->BeginFrame(); // Start a new ImGui frame

        m_imgui->MainDockSpace(&dockspaceOpen);
		// ########################################### Main Menu Bar ###########################################
        		
        MenuAction menuAction = m_imgMenu->DrawMainMenu();

        HandleMenuAction(menuAction, *m_engine);
       /* bool Look = true;
        if (Look)
        {
            ImGui::ShowDemoWindow();
        }*/

		// ############################################ Scene Viewport and Scene Collection Panels #################
        ViewportAction viewportAction = m_sceneViewport->DrawSceneViewport(*m_engine, *m_editorIcons);

        HandleViewportAction(viewportAction, *m_engine);

        // =====================================================
		// ===================================== PLANT PREVIEW SETTINGS WINDOW ========================================
        // =====================================================

        if (m_engine->m_plantPreview.IsVisible())
        {
            bool previewOpen = true;

            ImGui::SetNextWindowSize(
                ImVec2(340.0f, 360.0f),
                ImGuiCond_FirstUseEver
            );

            if (ImGui::Begin(
                "Plant Preview Settings",
                &previewOpen
            ))
            {
                PlantPreviewSettings& settings =
                    m_engine->m_plantPreview.GetSettings();

                ImGui::Text("Plant Geometry");

                ImGui::Separator();

                ImGui::InputFloat(
                    "Blade Width",
                    &settings.bladeWidth,
                    0.001f,
                    0.01f,
                    "%.4f"
                );

                ImGui::InputFloat(
                    "Blade Height",
                    &settings.bladeHeight,
                    0.01f,
                    0.10f,
                    "%.3f"
                );

                ImGui::InputFloat(
                    "Curvature",
                    &settings.curvature,
                    0.005f,
                    0.01f,
                    "%.4f"
                );

                ImGui::InputFloat(
                    "Concavity",
                    &settings.concavity,
                    0.0005f,
                    0.001f,
                    "%.4f"
                );

                ImGui::Spacing();

                ImGui::Text("Broken Blade");

                ImGui::Separator();

                ImGui::InputFloat(
                    "Break Position",
                    &settings.breakPosition,
                    0.05f,
                    0.10f,
                    "%.2f"
                );

                ImGui::InputFloat(
                    "Break Angle",
                    &settings.breakAngle,
                    5.0f,
                    10.0f,
                    "%.1f"
                );

                ImGui::Spacing();

                ImGui::Text("Preview");

                ImGui::Separator();

                ImGui::InputFloat(
                    "Preview Scale",
                    &settings.previewScale,
                    1.0f,
                    5.0f,
                    "%.2f"
                );

                ImGui::Spacing();

                if (ImGui::Button(
                    "Apply Settings",
                    ImVec2(-1.0f, 0.0f)
                ))
                {
                    m_engine->ApplyPlantPreviewSettings();
                }
            }

            ImGui::End();

            // Closing the settings window also hides the preview.
            if (!previewOpen)
            {
                m_engine->m_plantPreview.Hide();
            }
        }

		// ############################################# END PLANT PREVIEW ########################################
        
		m_imgSceneCollection->DrawSceneCollection(*m_engine); // Draw the Scene Collection panel cubes and other entities in the scene
		// ------------------------------ Object Explorer Panel --------------------------------------
        if (m_imgObjectExplorer)
        {
            m_imgObjectExplorer->DrawObjectExplorer(
                *m_engine,
                m_sceneViewport->GetFaceEditController(),
                m_sceneViewport->GetEdgeEditController(),
                m_sceneViewport->GetVertexEditController()
            );
        }
        
        /*if (m_imgObjectExplorer)
        {
            m_imgObjectExplorer->DrawObjectExplorer(*m_engine, m_sceneViewport->GetFaceEditController(),
                m_sceneViewport->GetEdgeEditController());
        }*/

        if (m_materialEditorPanel)
        {
            Entity* entity = m_engine->GetSelectedEntity();

            if (entity)
            {
                m_materialEditorPanel->Draw(*m_engine, *entity, m_sceneViewport->GetFaceEditController());

                MaterialEditorAction action = m_materialEditorPanel->GetAction();

                if (action == MaterialEditorAction::OpenMaterialLibrary)
                {
                    if (m_materialDisplayPanel)
                    {
                        m_materialDisplayPanel->Open();
                    }
                }
				// open the UV panel if the action is triggered from the Material Editor panel
                else if (action == MaterialEditorAction::OpenUVPanel)
                {
                    if (m_uvPanel)
                    {
                        m_uvPanel->Open();
                    }
                }
            }
        }

		// ----------------------- Draw the Material Display panel if it is open -----------------------
		if (m_materialDisplayPanel)
		{
			Entity* entity = m_engine->GetSelectedEntity();
			if (entity)
			{
				m_materialDisplayPanel->Draw(*m_engine, *entity, m_sceneViewport->GetFaceEditController());
			}
		}

		// ----------------------- Draw the Particle System panel if it is open -----------------------
		

        if (m_particleSystemPanel)
        {
            Entity* entity =
                m_engine->GetSelectedEntity();

            m_particleSystemPanel->Draw(entity, m_sceneViewport->GetFaceEditController());
        }
        
        // ------------------------------------------------------------------------------
        // Ecosystem, Rocks, floor, water, terrain, grass, plants & tree generation 
        // ------------------------------------------------------------------------------
        if (m_ecosystemPanel)
        {
            const EcoSystemAction ecoAction =
                m_ecosystemPanel->Draw(*m_engine);

            HandleEcoSystemAction(ecoAction);
        }
        // ------------------------------ End Ecosystem Panel ----------------------------------

        // =====================================================
        // DRAW PANEL MAKER
        // =====================================================

        if (m_panelMakerPanel)
        {
            const PanelMakerAction panelAction =
                m_panelMakerPanel->Draw(*m_engine);

            HandlePanelMakerAction(panelAction);
        }

		// ----------------------------------------- End Draw Panel Maker -----------------------------------------

		// ----------------------- Draw the Help panel if it is open -----------------------
        if (m_helpPanel)
        {
            m_helpPanel->Draw();
        }
		// ----------------------- Draw the Render panel if it is open -----------------------
        if (m_renderPanel)
        {
            m_renderPanel->Draw(*m_engine);
        }
		// ----------------------- Draw the UV panel if it is open -----------------------
        if (m_uvPanel)
        {
            m_uvPanel->Draw(*m_engine);
        }

        // -----------------------------------------
        // Runtime game update
        // -----------------------------------------

        if (m_engine->IsPlaying())
        {
            m_engine->GetGame().Update(*m_engine, m_deltaTime);
        }

		m_imgui->RenderImGui();

        glfwSwapBuffers(nativeWindow);
    }

    Shutdown();
    return 0;
}
// handle the top menu actions from the MainMenuBar
void App::HandleMenuAction(MenuAction action, BoxEngine& engine)
{
	
    switch (action)
    {
        // -------------------------------------
		// Handle scene actions Open, Save, New, Exit
		// -------------------------------------
	case MenuAction::NewScene:
	{
		engine.NewScene();
		BOX_LOG_INFO("New Scene menu action triggered");
		break;
	}


    case MenuAction::OpenScene:
    {
        
        std::string path = FileDialog::OpenScene();

        if (!path.empty())
        {
            engine.LoadScene(path);
        }
        BOX_LOG_INFO("Scene Load menu action triggered");
        break;
    }

    case MenuAction::SaveScene:
    {
        
        std::string path = FileDialog::SaveScene();

        if (!path.empty())
        {
            engine.SaveScene(path);
        }
        BOX_LOG_INFO("Scene Save menu action triggered");
        break;
    }
	// ---------------------------------------------
	//  save and load mbx actions 
	// ---------------------------------------------
    case MenuAction::Exportmbx:
        {
            Entity* selectedEntity = engine.GetSelectedEntity();

            if (!selectedEntity)
            {
                BOX_LOG_ERROR("No entity selected for export");

                break;
            }

            const std::string path = FileDialog::SaveMBX("mbx", "MBX Files\0*.mbx\0All Files\0*.*\0\0");

            if (!path.empty())
            {
                m_mbxManager->ExportMBX(*selectedEntity, path);
            }

            // implement export to .mbx file format
            BOX_LOG_INFO("Export .mbx menu action triggered");
            break;
        }
		// implement import from .mbx file format
    case MenuAction::Importmbx:
        {
        const std::string path = FileDialog::OpenMBX("mbx", "MBX Files\0*.mbx\0All Files\0*.*\0\0");

        if (path.empty())
        {
            break;
        }

        MBXImportData importedData;

        if (!m_mbxManager->ImportMBX(path, importedData))
        {
            BOX_LOG_ERROR("Failed to import MBX: " << path);

            break;
        }


        Entity* importedEntity = engine.AddImportedMesh(importedData.objectName,
                importedData.mesh);

        if (!importedEntity)
        {
            break;
        }

        importedEntity->SetScale(importedData.scale );

        RebuildImportedMaterialSlots(
            engine,
            *importedEntity,
            importedData
        );


        BOX_LOG_INFO("Imported MBX successfully: " << path);

        break;
        
       }

	// ---------------------------------------------
	// ObjImport and Export actions
	// ---------------------------------------------
    case MenuAction::ExportOBJ:
      {
        Entity* selectedEntity =
            engine.GetSelectedEntity();

        if (!selectedEntity)
        {
            BOX_LOG_WARNING(
                "No entity selected for OBJ export"
            );

            break;
        }

        const std::string path =
            FileDialog::SaveOBJ();

        if (path.empty())
        {
            break;
        }

        if (!m_objManager->ExportOBJ(
            *selectedEntity,
            path))
        {
            BOX_LOG_ERROR(
                "Failed to export OBJ: "
                << path
            );

            break;
        }

        BOX_LOG_INFO("OBJ exported successfully: " << path);

        break;
      }
	
	

	// ############################################ Handle other menu actions #####################################################
	
	// ---------------------------------------------
	// Handle the Render Scene menu action
	// ---------------------------------------------
    case MenuAction::RenderScene:

		if (m_renderPanel)
		{
			m_renderPanel->Open();
		}

		BOX_LOG_INFO("Render Scene menu action triggered");
		break;

    case MenuAction::Exit:
        glfwSetWindowShouldClose(
            m_window->GetWindow(),
            GLFW_TRUE
        );
        break;

    case MenuAction::AddCube:
        engine.AddEditableCube();
        break;
    case MenuAction::AddPlane:
        engine.AddEditablePlane();
        break;


    case MenuAction::AddSphere:
		engine.AddEditableSphere(glm::vec3(0.0f));
         
		 break;
    case MenuAction::AddPyramid:
        engine.AddEditablePyramid(glm::vec3(0.0f));

         break;
    // ###################### Modifiers
    case MenuAction::UseExtrudeModifier:
           // Implement the logic to apply the extrude modifier to the selected entity
         BOX_LOG_INFO("Use Extrude Modifier menu action triggered");
           
		break;
	case MenuAction::Ecosystem:
        if (m_ecosystemPanel)
        {
            m_ecosystemPanel->Open();
        }
        BOX_LOG_INFO("Ecosystem menu action triggered");
        break;
		// New menu action for the Panel Maker
    case MenuAction::Panels:

        if (m_panelMakerPanel)
        {
            m_panelMakerPanel->Open();
        }

        BOX_LOG_INFO(
            "Panel Maker menu action triggered"
        );

        break;

	case MenuAction::UV:
		if (m_uvPanel)
		{
			m_uvPanel->Open();
		}

		BOX_LOG_INFO("UV Editor menu action triggered");
		break;
    case MenuAction::Help:
        if (m_helpPanel)
        {
            m_helpPanel->Open();
        }
		BOX_LOG_INFO("Help menu action triggered");
		break;
    case MenuAction::About:

        // engine.
        BOX_LOG_INFO("About menu action triggered");
        break;
         
    case MenuAction::None:
    default:
        break;
    }
}



// handel the viewport actions from the SceneViewportPanel
void App::HandleViewportAction(ViewportAction action, BoxEngine& engine)
{
    switch (action)
    {
    case ViewportAction::AddMbxModel:
    {

        const std::string path = FileDialog::OpenMBX("mbx", "MBX Files\0*.mbx\0All Files\0*.*\0\0");

        MBXImportData importedData;

        if (!m_mbxManager->ImportMBX(path, importedData))
        {
            BOX_LOG_ERROR(
                "Failed to import MBX: "
                << path
            );

            break;
        }


        Entity* importedEntity = engine.AddImportedMesh(importedData.objectName,
            importedData.mesh);

        if (!importedEntity)
        {
            break;
        }

        // Apply the scale stored in the MBX file.
        importedEntity->SetScale(importedData.scale);


        RebuildImportedMaterialSlots(
            engine,
            *importedEntity,
            importedData
        );


        BOX_LOG_INFO("Imported MBX successfully: " << path);

        break;
       
    }

    case ViewportAction::AddEditableCube:

        engine.AddEditableCube();

        break;
    case ViewportAction::AddEditablePlane:

        engine.AddEditablePlane();

        break;
	
	case ViewportAction::AddEditableSphere:
		engine.AddEditableSphere(glm::vec3(0.0f));
		break;

	case ViewportAction::AddEditableIcoSphere:
		engine.AddEditableIcoSphere(glm::vec3(0.0f, 0.0f, 0.0f), 2); // 2 is the recursion level for the IcoSphere
		break;
	case ViewportAction::AddEditableCapsule:
		engine.AddEditableCapsule(glm::vec3(0.0f, 0.0f, 0.0f), 32, 8, 0.5f, 2.0f); // 32 sectors, 8 stacks, radius 0.5, height 2.0
		break;
    case ViewportAction::AddEditableCylinder:
        engine.AddEditableCylinder(glm::vec3(0.0f, 0.0f, 0.0f)); 
		break;

    case ViewportAction::AddEditablePyramid:

		engine.AddEditablePyramid(glm::vec3(0.0f, -0.5f, 0.0f)); // -0.5f on y to sit it on the ground plane

        break;

	case ViewportAction::AddEditableCone:

        engine.AddEditableCone(glm::vec3(0.0f, 0.0f, 0.0f)); 
        break;

	case ViewportAction::AddEditableTorus:

		engine.AddEditableTorus(glm::vec3(0.0f, 0.0f, 0.0f));
		break;
        
		// Material Editor action
    case ViewportAction::AddMaterial:
        
        if (m_materialEditorPanel)
        {
            m_materialEditorPanel->Open();
        }

        break;

	case ViewportAction::AddParticleSystem:
		if (m_particleSystemPanel)
		{
			m_particleSystemPanel->Open();
		}
		break;

        // =====================================================
		// TEST OBJECTS PLANT PREVIEW
        // =====================================================

    case ViewportAction::PlantPreview:
    {
        engine.TogglePlantPreview();
        break;
    }

    case ViewportAction::PreviewNormalBlade:
    {
        engine.SetPlantPreviewMode(PlantPreviewMode::NormalBlade);

        break;
    }

    case ViewportAction::PreviewBrokenBlade:
    {
        engine.SetPlantPreviewMode(PlantPreviewMode::BrokenBlade);

        break;
    }

    case ViewportAction::PreviewGrassClump:
    {
        engine.SetPlantPreviewMode(PlantPreviewMode::GrassClump);

        break;
    }


		// -------------------------------------------- Ecosystem Panel --------------------------------------------
	case ViewportAction::Ecosystem:

        if (m_ecosystemPanel)
        {
            m_ecosystemPanel->Open();
        }
        BOX_LOG_INFO("Ecosystem Viewport action triggered");
		break;

    case ViewportAction::Play:
    {
        m_engine->StartPlayMode();
        break;
    }

    case ViewportAction::Pause:
    {
        m_engine->PausePlayMode();
        break;
    }

    case ViewportAction::Stop:
    {
        m_engine->StopPlayMode();
        break;
    }




    case ViewportAction::None:
    default:
        break;
    }
}

void App::HandleEcoSystemAction(
    EcoSystemAction action)
{
    if (!m_engine || !m_ecosystemPanel)
    {
        return;
    }

    switch (action)
    {
    case EcoSystemAction::AddFloor:
    {
        m_engine->AddEditableFloor(
            glm::vec3(0.0f, -0.48f, 0.0f),
            m_ecosystemPanel->GetFloorWidth(),
            m_ecosystemPanel->GetFloorDepth(),
            m_ecosystemPanel->GetFloorSubdivisionsX(),
            m_ecosystemPanel->GetFloorSubdivisionsZ()
			
        );

        break;

    
    }
	// ---------------------------------------------
    // ADD ROCK
	// ---------------------------------------------

    case EcoSystemAction::AddRocks:
    {
        m_engine->AddEditableRock(
            glm::vec3(0.0f),
            m_ecosystemPanel->GetRockRadius(),
            m_ecosystemPanel->GetRockSubdivisions(),
            m_ecosystemPanel->GetRockRoughness(),
            static_cast<std::uint32_t>(m_ecosystemPanel->GetRockSeed()),
            m_ecosystemPanel->GetRockFlattening(),
            m_ecosystemPanel->GetRockElongation(),
            m_ecosystemPanel->GetRockAngularity(),
            m_ecosystemPanel->GetRockFlatFaceCount(),
            m_ecosystemPanel->GetRockCutDepth(),
            m_ecosystemPanel->GetRockRandomFaceDirection()
        );

        BOX_LOG_INFO(
            "UI Rock Seed: "
            << m_ecosystemPanel->GetRockSeed()
            << " Flattening: "
            << m_ecosystemPanel->GetRockFlattening()
            << " Elongation: "
            << m_ecosystemPanel->GetRockElongation()
            << " Angularity: "
            << m_ecosystemPanel->GetRockAngularity()
        );

        break;
    }


    case EcoSystemAction::RegenerateRock:
    {
        // ============================================
        // FIND THE SELECTED ROCK
        // ============================================

        Entity* rock = m_engine->GetSelectedEntity();

        if (!rock)
        {
            BOX_LOG_WARNING(
                "Regenerate Rock: No entity selected"
            );

            break;
        }

        if (rock->GetPrimitiveType() !=
            EntityPrimitiveType::Rock)
        {
            BOX_LOG_WARNING(
                "Regenerate Rock: Selected object is not a rock"
            );

            break;
        }

        // ============================================
        // REGENERATE THE ROCK GEOMETRY
        // ============================================

        const bool success = rock->CreateRock(
            m_ecosystemPanel->GetRockSubdivisions(),
            m_ecosystemPanel->GetRockRadius(),
            m_ecosystemPanel->GetRockRoughness(),
            static_cast<std::uint32_t>(
                m_ecosystemPanel->GetRockSeed()
                ),
            m_ecosystemPanel->GetRockFlattening(),
            m_ecosystemPanel->GetRockElongation(),
            m_ecosystemPanel->GetRockAngularity(),
            m_ecosystemPanel->GetRockFlatFaceCount(),
            m_ecosystemPanel->GetRockCutDepth(),
            m_ecosystemPanel->GetRockRandomFaceDirection()
        );

        if (!success)
        {
            BOX_LOG_ERROR(
                "Failed to regenerate selected rock"
            );

            break;
        }

        // Keep its procedural-rock identity.
        rock->SetPrimitiveType(EntityPrimitiveType::Rock);

        BOX_LOG_INFO("Regenerated rock: " << rock->GetName());

        break;
    }


    case EcoSystemAction::AddGrass:
    {
        Entity* selectedEntity =
            m_engine->GetSelectedEntity();

        if (!selectedEntity)
        {
            BOX_LOG_WARNING(
                "Grass Generator: No entity selected"
            );

            break;
        }

        if (!m_sceneViewport->GetFaceEditController().HasSelectedFace())
        {
            BOX_LOG_WARNING(
                "Grass Generator: No face selected"
            );

            break;
        }

        const std::size_t faceIndex =
            m_sceneViewport->GetFaceEditController().GetSelectedFace();

        MeshEditing& mesh =
            selectedEntity->GetEditableMesh();

        if (faceIndex >= mesh.GetFaceCount())
        {
            BOX_LOG_WARNING("Grass Generator: Invalid selected face");

            break;
        }
		// find the center of the selected face
        glm::vec3 faceCenter(0.0f);

        for (const std::size_t vertexIndex :
        mesh.GetFace(faceIndex).vertices)
        {
            faceCenter +=
                mesh.GetVertex(
                    vertexIndex
                ).position;
        }

        if (!mesh.GetFace(faceIndex).vertices.empty())
        {
            faceCenter /=
                static_cast<float>(
                    mesh.GetFace(faceIndex).vertices.size()
                    );
        }

        const int bladeCount =
            m_ecosystemPanel->GetGrassClumpDensity();

        const float clumpSize =
            m_ecosystemPanel->GetGrassClumpSize(); // not active

		const float bladeScale =
			m_ecosystemPanel->GetGrassClumpScale(); // not active

        std::mt19937 rng(
            static_cast<std::uint32_t>(
                m_ecosystemPanel->GetGrassSeed()));

        std::uniform_real_distribution<float>
            heightVariation(0.80f, 1.20f);

        std::uniform_real_distribution<float>
            radiusVariation(0.09f, 0.14f);

        std::uniform_real_distribution<float>
            positionVariation(-clumpSize, clumpSize);
		// Random angle and distance for clump placement
        std::uniform_real_distribution<float>
            angleVariation(0.0f, 6.283185f);

        std::uniform_real_distribution<float>
            distanceVariation(0.0f, clumpSize);
		// Random rotation for each blade
        std::uniform_real_distribution<float>
            rotationVariation(0.0f, 360.0f);
		// Random lean variation for each blade
        std::uniform_real_distribution<float>
            leanVariation(-10.0f, 10.0f);
		// Generate grass blades
        std::uniform_real_distribution<float>
            bendDirectionVariation(0.0f, 6.283185f);

        MeshEditing grassClumpMesh;
      
        for (int i = 0; i < bladeCount; ++i)
        {
            const float height =
                heightVariation(rng) *
                bladeScale;

            const float radius =
                radiusVariation(rng);

            const float angle =
                angleVariation(rng);

            const float distance =
                distanceVariation(rng);

            const float x =
                std::cos(angle) * distance;

            const float z =
                std::sin(angle) * distance;


            // -------------------------------------------------
            // Create one temporary grass blade
            // -------------------------------------------------

            MeshEditing bladeMesh;

            if (!bladeMesh.CreateCone(
                5,
                radius,
                height,
                4))
            {
                continue;
            }


            // -------------------------------------------------
            // Random direction / lean
            // -------------------------------------------------

            float rotationY = 0.0f;

            float leanX = 0.0f;
            float leanZ = 0.0f;


            if (m_ecosystemPanel
                ->GetGrassRandomDirection())
            {
                rotationY =
                    rotationVariation(rng);

                leanX =
                    leanVariation(rng);

                leanZ =
                    leanVariation(rng);
            }


            const glm::mat4 rotationMatrix =
                glm::rotate(
                    glm::mat4(1.0f),
                    glm::radians(rotationY),
                    glm::vec3(0.0f, 1.0f, 0.0f)
                )
                *
                glm::rotate(
                    glm::mat4(1.0f),
                    glm::radians(leanX),
                    glm::vec3(1.0f, 0.0f, 0.0f)
                )
                *
                glm::rotate(
                    glm::mat4(1.0f),
                    glm::radians(leanZ),
                    glm::vec3(0.0f, 0.0f, 1.0f)
                );


            // -------------------------------------------------
            // Bend direction
            // -------------------------------------------------

            const float bendAmount =
                m_ecosystemPanel
                ->GetGrassClumpCurve();


            float bendX = 1.0f;
            float bendZ = 0.0f;


            if (m_ecosystemPanel
                ->GetGrassRandomDirection())
            {
                const float bendAngle =
                    bendDirectionVariation(rng);

                bendX =
                    std::cos(bendAngle);

                bendZ =
                    std::sin(bendAngle);
            }


            // -------------------------------------------------
            // Transform / bend temporary blade
            // -------------------------------------------------

            for (std::size_t vertexIndex = 0;
                vertexIndex <
                bladeMesh.GetVertexCount();
                ++vertexIndex)
            {
                EditVertex& vertex =
                    bladeMesh.GetVertex(
                        vertexIndex
                    );


                const float normalizedHeight =
                    (vertex.position.y +
                        height * 0.5f) /
                    height;


                const float bendStrength =
                    bendAmount *
                    normalizedHeight *
                    normalizedHeight;


                vertex.position.x +=
                    bendX * bendStrength;

                vertex.position.z +=
                    bendZ * bendStrength;


                // Apply blade rotation / lean.
                vertex.position =
                    glm::vec3(
                        rotationMatrix *
                        glm::vec4(
                            vertex.position,
                            1.0f
                        )
                    );


                // Move blade into the clump.
                vertex.position.x += x;
                vertex.position.z += z;
            }


            // -------------------------------------------------
            // Append this blade into the final grass mesh
            // -------------------------------------------------

            const std::size_t vertexOffset =
                grassClumpMesh.GetVertexCount();


            for (std::size_t vertexIndex = 0;
                vertexIndex <
                bladeMesh.GetVertexCount();
                ++vertexIndex)
            {
                grassClumpMesh.AddVertex(
                    bladeMesh
                    .GetVertex(vertexIndex)
                    .position
                );
            }


            for (std::size_t faceIndex = 0;
                faceIndex <
                bladeMesh.GetFaceCount();
                ++faceIndex)
            {
                const EditFace& sourceFace =
                    bladeMesh.GetFace(faceIndex);


                std::vector<std::size_t>
                    newVertices;

                newVertices.reserve(
                    sourceFace.vertices.size()
                );


                for (std::size_t sourceIndex :
                sourceFace.vertices)
                {
                    newVertices.push_back(
                        sourceIndex +
                        vertexOffset
                    );
                }


                const std::size_t newFaceIndex =
                    grassClumpMesh.AddFace(
                        newVertices
                    );


                EditFace& newFace =
                    grassClumpMesh.GetFace(
                        newFaceIndex
                    );


                newFace.materialIndex =
                    sourceFace.materialIndex;

                newFace.uvs =
                    sourceFace.uvs;
            }
        }

        grassClumpMesh.RebuildEdges();

        m_engine->AddEditableGrassClump(
            grassClumpMesh,
            faceCenter
        );

        Entity* grass = m_engine->GetSelectedEntity();

        if (grass)
        {
            grass->SetName("Grass " + std::to_string(grass->GetID()));
        }

        break;
    }

    case EcoSystemAction::AddTrees:
    {
        // =================================================
        // TREE TRUNK
        // =================================================

        const float trunkHeight =
            m_ecosystemPanel->GetTreeTrunkHeight();

        const float trunkRadius =
            m_ecosystemPanel->GetTreeTrunkRadius();


        const bool created =
            m_engine->AddEditableCylinder(
                glm::vec3(
                    0.0f,
                    trunkHeight * 0.5f,
                    0.0f
                ),
                12,     // sectors
                8,      // stacks
                trunkRadius,
                trunkHeight
            );
       

        


        if (!created)
        {
            BOX_LOG_ERROR(
                "Tree Generator: Failed to create trunk"
            );

            break;
        }


        // AddEditableCylinder selects the newly-created
        // cylinder, so this is our trunk.
        Entity* tree = m_engine->GetSelectedEntity();

        if (tree)
        {
            tree->SetName("Trunk");

            m_generatedTreeTrunkID = tree->GetID();
        }

        if (!tree)
        {
            BOX_LOG_ERROR(
                "Tree Generator: Could not find trunk entity"
            );

            break;
        }


        // =================================================
        // FIRST BRANCH RING
        //
        // 12 sectors
        // 8 stacks
        //
        // Second band down from the top:
        //
        // stack 6 * 12 = face 72
        //
        // Three faces spaced 120 degrees apart:
        //
        // 72, 76, 80
        // =================================================

        const std::size_t branchFaces[3] =
        {
            80,
            76,
            72
        };


        AngleExtrudeSettings branchSettings;

        branchSettings.distance =
            m_ecosystemPanel->GetTreeBranchLength();

        branchSettings.angleDegrees =
            m_ecosystemPanel->GetTreeBranchAngle();


        branchSettings.segments = 6;

        branchSettings.rotationAxis =
            AngleExtrudeRotationAxis:: Bitangent;

        branchSettings.direction =
            AngleExtrudeDirection::Positive;


        AngleExtrude angleExtrude;


        // =================================================
        // CREATE THREE BRANCHES
        // =================================================

        for (const std::size_t faceIndex :
        branchFaces)
        {
            if (!angleExtrude.Use(
                tree->GetEditableMesh(),
                faceIndex,
                branchSettings))
            {
                BOX_LOG_ERROR(
                    "Tree Generator: Angle Extrude failed on face "
                    << faceIndex
                );
            }
        }


        // =================================================
        // REBUILD TREE FOR RENDERING
        // =================================================

        if (!tree->RebuildFromEditableMesh())
        {
            BOX_LOG_ERROR(
                "Tree Generator: Failed to rebuild tree"
            );

            break;
        }


        BOX_LOG_INFO(
            "Generated tree trunk with 3 branches"
        );

        // =================================================
        // ONE LARGE LEAF MASS
          // =================================================

        const float leafRadius =
            m_ecosystemPanel->GetTreeLeafSize() * 1.95f;

        const int leafSubdivisions = 2;

        const float leafRoughness = 0.20f;

        const float leafFlattening = 0.45f;

        const std::uint32_t leafSeed =
            static_cast<std::uint32_t>(
                m_ecosystemPanel->GetTreeSeed());

        // Position the leaf mass slightly above the top
        // of the trunk so it covers the 3 branches.
        m_engine->AddEditableRock(
            glm::vec3(
                0.0f,
                trunkHeight + leafRadius * 0.35f,
                0.0f
            ),
            leafRadius,
            leafSubdivisions,
            leafRoughness,
            leafSeed,
            leafFlattening
        );
        
        Entity* leaves =
            m_engine->GetSelectedEntity();

        if (leaves)
        {
            leaves->SetName("Leaves");

            m_generatedTreeLeavesID = leaves->GetID();
        }

        break;
    }

    case EcoSystemAction::JoinTree:
    {
        if (m_generatedTreeTrunkID == -1 ||
            m_generatedTreeLeavesID == -1)
        {
            BOX_LOG_WARNING(
                "Join Tree: No generated tree available"
            );

            break;
        }


        Entity* trunk = m_engine->GetEntityByID(
                m_generatedTreeTrunkID
            );

        Entity* leaves =
            m_engine->GetEntityByID(
                m_generatedTreeLeavesID
            );


        if (!trunk || !leaves)
        {
            BOX_LOG_WARNING(
                "Join Tree: Trunk or Leaves no longer exists"
            );

            break;
        }


        Entity* joinedTree =
            m_engine->JoinEntities(
                trunk,
                leaves
            );


        if (!joinedTree)
        {
            BOX_LOG_ERROR("Join Tree failed");

            break;
        }


        //joinedTree->SetName("Tree");
        joinedTree->SetName("Tree " + std::to_string(m_treeIndex));

        ++m_treeIndex;


        BOX_LOG_INFO(
            "Tree joined successfully"
        );

        break;
    }

	case EcoSystemAction::AddSky:
	{
        Helpers helpers;

        const std::string skyFolder = helpers.GetAssetPath("assets/textures/skybox/NewSky/");

        m_engine->LoadSkyBox(skyFolder);

		break;
	}

	

    case EcoSystemAction::Addterrain:
    {
        m_engine->CreateTerrain();

        break;
    }

    case EcoSystemAction::None:
    default:
        break;
    }
}

// =====================================================
// HANDLE PANEL MAKER ACTIONS
// =====================================================

void App::HandlePanelMakerAction(
    PanelMakerAction action)
{
    if (!m_engine || !m_panelMakerPanel)
    {
        return;
    }

    switch (action)
    {
        // ---------------------------------------------
        // ADD PROCEDURAL PIPE
        // ---------------------------------------------

    case PanelMakerAction::AddPipe:
    {
        if (!m_engine->AddEditablePipe(
            glm::vec3(0.0f),
            m_panelMakerPanel->GetPipeSettings()
        ))
        {
            BOX_LOG_ERROR(
                "Panel Maker failed to generate pipe"
            );
        }
        else
        {
            BOX_LOG_INFO(
                "Panel Maker generated pipe"
            );
        }

        break;
    }

    // =================================================
// REGENERATE SELECTED PIPE
// =================================================

    case PanelMakerAction::RegeneratePipe:
    {
        Entity* pipe =
            m_engine->GetSelectedEntity();

        if (!pipe)
        {
            break;
        }

        if (pipe->GetPrimitiveType() !=
            EntityPrimitiveType::Pipe)
        {
            break;
        }

        if (!pipe->RegeneratePipe(
            m_panelMakerPanel->GetPipeSettings()))
        {
            BOX_LOG_ERROR(
                "Failed to regenerate selected pipe"
            );

            break;
        }

        BOX_LOG_INFO(
            "Successfully regenerated pipe: "
            << pipe->GetName()
        );

        break;
    }

    case PanelMakerAction::None:

    default:

        break;
    }
}





void App::HandleInput()
{
    if (!m_input ||
        !m_window ||
        !m_engine)
    {
        return;
    }
    
	// keyboard input handling for camera movement and application exit
    if (m_input->IsKeyPressed(GLFW_KEY_ESCAPE))
    {
        /*glfwSetWindowShouldClose(
            m_window->GetWindow(),
            GLFW_TRUE
        );*/
    }

    Camera& camera =
        m_engine->GetCamera();

    const bool middleMouseDown =
        m_input->IsMouseButtonDown(
            GLFW_MOUSE_BUTTON_MIDDLE
        );

    const bool shiftDown =
        m_input->IsKeyDown(
            GLFW_KEY_LEFT_SHIFT
        ) ||
        m_input->IsKeyDown(
            GLFW_KEY_RIGHT_SHIFT
        );

    const float mouseDeltaX =
        static_cast<float>(
            m_input->GetMouseDeltaX()
            );

    const float mouseDeltaY =
        static_cast<float>(
            m_input->GetMouseDeltaY()
            );

    if (middleMouseDown)
    {
        if (shiftDown)
        {
            camera.ProcessPan(
                mouseDeltaX,
                mouseDeltaY
            );
        }
        else
        {
            camera.ProcessOrbit(
                mouseDeltaX,
                -mouseDeltaY
            );
        }
    }

    const float scroll = static_cast<float>(m_input->GetScrollY());

    
    if (scroll != 0.0f)
    {
        camera.ProcessOrbitZoom(scroll);
    }
	// use this to center the camera on the origin and reset the orbit distance to 10.0f
    if (m_input->IsKeyPressed(GLFW_KEY_HOME))
    {
        camera.FocusOn(
            glm::vec3(0.0f),
            10.0f
        );
    }
   
}
// rebuild the material slots for the imported entity from the imported data
void App::RebuildImportedMaterialSlots(BoxEngine& engine, Entity& entity, const MBXImportData& importedData)
{
    entity.ClearMaterialSlots();

    for (const MBXMaterialData& importedMaterial :
        importedData.materials)
    {
        Material material;

        material.SetName(
            importedMaterial.name
        );

        material.SetBaseColor(
            importedMaterial.baseColor
        );

        material.SetMetallic(
            importedMaterial.metallic
        );

        material.SetRoughness(
            importedMaterial.roughness
        );

        material.SetAlpha(
            importedMaterial.alpha
        );

        material.SetEmissionColor(
            importedMaterial.emissionColor
        );

        material.SetEmissionStrength(
            importedMaterial.emissionStrength
        );


        // -----------------------------------------
        // Load optional base-colour texture.
        // -----------------------------------------

        if (importedMaterial.useBaseColorTexture &&
            !importedMaterial
            .baseColorTexturePath
            .empty())
        {
            const std::string texturePath =
                importedMaterial
                .baseColorTexturePath
                .string();

            const GLuint textureID =
                engine.LoadTexture(
                    texturePath
                );

            if (textureID != 0)
            {
                material.SetBaseColorTexture(
                    textureID,
                    texturePath
                );

                material.SetUseBaseColorTexture(
                    true
                );
            }
            else
            {
                BOX_LOG_WARNING(
                    "MBX material texture failed: "
                    << texturePath
                );
            }
        }


        entity.AddMaterialSlot(
            material
        );
    }
}

// shutdown the window and ImGui context and go to bed.
void App::Shutdown()
{
    if (m_imgObjectExplorer)
    {
        m_imgObjectExplorer->Shutdown();
        m_imgObjectExplorer.reset();
    }

    if (m_engine)
    {
        m_engine->Shutdown();
        m_engine.reset();
    }

    if (m_editorIcons)
    {
        m_editorIcons->Shutdown();
        m_editorIcons.reset();
    }

    if (!m_isRunning && !m_window && !m_imgui)
        return;

    m_isRunning = false;

    if (m_imgMenu)
    {
        m_imgMenu.reset();
    }
	// Shutdown the Scene help panel
    if (m_helpPanel)
    {
    m_helpPanel.reset();
    }
    
    // Shutdown the Panel Maker panel

     if (m_panelMakerPanel)
     {
         m_panelMakerPanel.reset();
     }

    // Shutdown the UV panel
    if (m_uvPanel)
    {
        m_uvPanel.reset();
    }

    // Shutdown the Render panel
    if (m_renderPanel)
    {
        m_renderPanel.reset();
    }

    // ImGui requires a valid GLFW window and OpenGL context during shutdown.
    if (m_imgui)
    {
        m_imgui->ImGuiShutdown();
        m_imgui.reset();
    }

    if (m_window)
    {
        m_window->Shutdown();
        m_window.reset();
    }

    BOX_LOG_INFO("App shutdown complete");

}


