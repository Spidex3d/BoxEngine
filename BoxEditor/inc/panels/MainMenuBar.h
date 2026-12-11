#pragma once
//#include <glad/glad.h>

// this is for the main menu bar, which is a dedicated panel in the ImGui layer.
// It handles menu actions like New, Open, Save, and Exit.
enum class MenuAction
{
	None,
	Exit,
	NewScene,
	OpenScene,
	SaveScene,
	SaveSceneAs,
	Exportmbx,
	Importmbx,
	ExportOBJ,
	ImportOBJ,

	RenderScene,

	AddCube,
	AddPlane,
	AddSphere,
	AddPyramid,

	UseExtrudeModifier,

	Help,
	About,

	Ecosystem,
	Panels,

	UV

};

// dedicated panel classes once they grow.
class MainMenuBar
{
public:
	
	 MenuAction DrawMainMenu(); 
	

private:
	// Add any private members or methods if needed

};
