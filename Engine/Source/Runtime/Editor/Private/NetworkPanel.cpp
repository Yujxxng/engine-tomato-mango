#include "NetworkPanel.h"

#include "Services/Window.h"
#include "GLFW/glfw3.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "Event/EventDispatcher.h"
#include "Network/NetworkEvents.h"
#include <iostream>
namespace tomato
{
	NetworkPanel::NetworkPanel(float width, float height, float x, float y) : EditorPanel(width, height, x, y)
	{
		EventDispatcher::GetInstance().Connect<Event::OnShowNetworkHUD, &NetworkPanel::OnSetOpen>(*this);
		open_ = false;
	}

	void NetworkPanel::Draw(EditorContext& eCtx)
	{
		ImGui::SetNextWindowPos(ImVec2(posX_, ImGui::GetFrameHeight()), ImGuiCond_Once, ImVec2(0.f, 0.f));
		ImGui::SetNextWindowSize(ImVec2(width_, height_), ImGuiCond_Once);
		if (ImGui::Begin("Network", &open_, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove))
		{
			if (!client && !server)
				DrawNetworkModeButton(eCtx);
			else if (client && server)
				DrawHostModeButton(eCtx);
			else if (client && !server)
				DrawClientModeButton(eCtx);
			else if (!client && server)
				DrawServerModeButton(eCtx);
		}
		ImGui::End();
	}

	void NetworkPanel::OnSetOpen(const Event::OnShowNetworkHUD& event)
	{
		open_ = event.open;
		std::cout << open_ << '\n';
	}

	void NetworkPanel::DrawNetworkModeButton(EditorContext& eCtx)
	{
		if (ImGui::Button("LAN Host (Server + Client)", ImVec2(200, 20)))
		{
			client = true;
			server = true;
			EventDispatcher::GetInstance().Enqueue(Event::NetworkModeRequest{ client, server }); // { client, server }
		}
		if (ImGui::Button("LAN Client", ImVec2(80, 20)))
		{
			client = true;
			EventDispatcher::GetInstance().Enqueue(Event::NetworkModeRequest{ client, false });
		}
		ImGui::SameLine();
		ImGui::SetNextItemWidth(112);
		static char buf[128] = "localhost";
		ImGui::InputText("##localhost", buf, IM_COUNTOF(buf));
		ImGui::TextColored(ImVec4(0.f, 0.f, 0.f, 1.f), "%s", buf);
		if (ImGui::Button("LAN Match Server Only", ImVec2(200, 20)))
		{
			server = true;
			EventDispatcher::GetInstance().Enqueue(Event::NetworkModeRequest{ false, server });
		}
	}
	void NetworkPanel::DrawClientModeButton(EditorContext& eCtx)
	{
		// @TODO : show address
		ImGui::Text("Client: address ="); ImGui::SameLine();
		ImGui::Text("localhost port ="); ImGui::SameLine();
		ImGui::Text("7777");

		if (ImGui::Button("Stop Client", ImVec2(200, 20)))
		{
			client = false;
			EventDispatcher::GetInstance().Enqueue(Event::NetworkModeRequest{ client, false });
		}
	}
	void NetworkPanel::DrawServerModeButton(EditorContext& eCtx)
	{
		ImGui::Text("Server: address ="); ImGui::SameLine();
		ImGui::Text("localhost port ="); ImGui::SameLine();
		ImGui::Text("7777");
		if (ImGui::Button("Stop Server", ImVec2(200, 20)))
		{
			server = false;
			EventDispatcher::GetInstance().Enqueue(Event::NetworkModeRequest{ false, server });
		}
	}
	void NetworkPanel::DrawHostModeButton(EditorContext& eCtx)
	{
		ImGui::Text("Server: port = ");
		ImGui::SameLine();
		ImGui::Text("PortNumber");

		ImGui::Text("Client: ");
		if (ImGui::Button("Stop", ImVec2(200, 20)))
		{
			client = false;
			server = false;
			EventDispatcher::GetInstance().Enqueue(Event::NetworkModeRequest{ client, server });
		}
	}
}
