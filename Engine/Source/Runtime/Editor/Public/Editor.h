#ifndef MANGO_EDITOR_H
#define MANGO_EDITOR_H

#include <vector>
#include <memory>
#include <glm/fwd.hpp>
#include <entt/fwd.hpp>

#include "EditorPanel.h"
#include "MainMenuBar.h"

#include "Services/ServiceFwd.h"
#include "State/StateFwd.h"
#include "Input/InputEventsFwd.h"

namespace tomato
{
	class Editor
	{
	public:
        static bool OnKeyEvent(const KeyEvent&);

        void InitImGui(GLFWwindow* wnd, Engine* engine);

		void ShutdownImGui();
        void BeginFrame();
        void Draw(Tick, State*, RunMode&);

		void EndFrame();

		void PickObject(entt::registry& reg, glm::vec2 mousePos);

    private:
		void LoadResources();
		void ResetEditorContext(State*);

		bool TrySelectUI(entt::registry& reg, glm::vec2 mousePos);

	private:
		std::vector<std::unique_ptr<EditorPanel>> panels;
		MainMenuBar mainMenu_;

		EditorContext eCtx;
		//entt::entity selectedEntity;
	};
}

#endif // !MANGO_EDITOR_H
