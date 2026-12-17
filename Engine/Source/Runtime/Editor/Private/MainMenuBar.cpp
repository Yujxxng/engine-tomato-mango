#include "MainMenuBar.h"

#include <iostream>
#include <string>
#include <entt/entt.hpp>

#include "Engine/Engine.h"

#include "GLFW/glfw3.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <implot/implot.h>
#include <implot/implot_internal.h>

#include "EditorPanel.h"
#include "State/State.h"
#include "State/StateRegistry.h"
#include "State/StateEvent.h"

#include "Serialization/ComponentSerializer.h"

#include "Utils/Bitmask/BitmaskOperators.h"
#include "Utils/FileDialog.h"
#include "Resource/PathManager.h"

#include "Event/EventDispatcher.h"
#include "ECS/SystemFramework/ChangeRunModeEvent.h"
#include "EditorEvents.h"

#include "Profiler/Profiler.h"
#include "Profiler/ExecutionTime.h"

namespace tomato
{
	void MainMenuBar::Draw(EditorContext& eCtx, RunMode& mode)
	{
		ProcessShortcuts(eCtx);
		if (ImGui::BeginMainMenuBar())
		{
			MenuFile(eCtx);
			MenuView(eCtx);
			MenuTools(eCtx);
			MenuProject(eCtx);

			EditModeButton(eCtx, mode);

			ImGui::EndMainMenuBar();
		}

		if (openNotSavedPopup)
		{
			ImGui::OpenPopup("Not Saved");
			openNotSavedPopup = false;
		}
		OpenPopupModal(eCtx);

		if (openProjectSettings)
		{
			ImGui::OpenPopup("Project Settings");
			openProjectSettings = false;
		}
		OpenProjectSettings(eCtx);

		if (showCPUProfiler)
			ShowCPUProfilerWindow(eCtx);
	}

	void MainMenuBar::MenuFile(EditorContext& eCtx)
	{
		if(ImGui::BeginMenu("File"))
		{
			if (ImGui::MenuItem("New Scene", "Ctrl+N"))
				NewScene(eCtx);

			if (ImGui::MenuItem("Open Scene", "Ctrl+O"))
				OpenScene(eCtx);

			ImGui::Separator();

			if (ImGui::MenuItem("Save", "Ctrl+S"))
				Save(eCtx);

			if (ImGui::MenuItem("Save As..."))
				SaveAs(eCtx);
			
			ImGui::EndMenu();
		}
	}

	void MainMenuBar::MenuView(EditorContext&)
	{
		if (ImGui::BeginMenu("View"))
		{
			if (ImGui::MenuItem("NetworkHUD", NULL, &showNetworkHUD))
				EventDispatcher::Frame().Enqueue(Event::OnShowNetworkHUD{ showNetworkHUD });
				
			ImGui::EndMenu();
		}
	}

	void MainMenuBar::MenuTools(EditorContext&)
	{
		if (ImGui::BeginMenu("Tools"))
		{
			if (ImGui::MenuItem("CPU Profiler", NULL, &showCPUProfiler))
			{
				auto& profiler = Profiler::GetInstance();
				profiler.SetActive(showCPUProfiler);

				if (showCPUProfiler)
					profiler.Start();
				else
					profiler.End();
			}

			ImGui::EndMenu();
		}
	}

	void MainMenuBar::MenuProject(EditorContext& eCtx)
	{
		if (ImGui::BeginMenu("Project"))
		{
			if (ImGui::MenuItem("Project Settings"))
				openProjectSettings = true;

			ImGui::EndMenu();
		}
	}

	void MainMenuBar::EditModeButton(EditorContext& eCtx, RunMode& mode)
	{
        RunMode preMode = mode;

		float buttonX = ImGui::GetContentRegionAvail().x;
		ImGui::SetCursorPosX(buttonX / 2.f);

		static const char* playModeBtn = "▶";
		//Editor mode Start Button
		if (ImGui::Button(playModeBtn))
		{
			if (HasFlag(mode, RunMode::Game))
			{
				playModeBtn = "▶";
				mode = RunMode::Editor;
			}
			else
			{
				if (eCtx.sceneDirty)
					Save(eCtx);

				playModeBtn = "||";
				mode = RunMode::Game;
			}
		}
		//Editor mode Pause Button
		ImGui::BeginDisabled(HasFlag(mode, RunMode::Editor));
		if (ImGui::Button("■"))
		{
			playModeBtn = "▶";
			ReLoadScene(eCtx);
			mode = RunMode::Editor;
		}
		ImGui::EndDisabled();

        if (preMode != mode)
            EventDispatcher::Frame().Enqueue(ChangeRunModeEvent{mode});
	}

	void MainMenuBar::NewScene(EditorContext& eCtx)
	{
		// If current scene is not saved yet
		if (eCtx.sceneDirty)
		{
			pendingAction_ = PendingAction::NewScene;
			openNotSavedPopup = true;
		}

		else
		{
			eCtx.engine_->GetSerializer().NewState(*eCtx.engine_, eCtx.currentState);
			//Serialization::NewStateScene(eCtx.currentState);
			eCtx.sceneDirty = false;
			eCtx.currentScenePath = "";
			eCtx.currentSceneRuntimePath = "";
		}
	}

	void MainMenuBar::OpenScene(EditorContext& eCtx)
	{
		// If current scene is not saved yet, open popup
		if (eCtx.sceneDirty)
		{
			pendingAction_ = PendingAction::OpenScene;
			openNotSavedPopup = true;
		}
		else // From project root to runtime root
		{
			auto path = FileDialog::OpenFile("Open Scene", "Scene Files (*.scene)\0*.scene*\0\0", PathManager::ProjectResource() / "Scenes");
			if (!path.has_value())
				return;

			auto runtimePath = PathManager::ToRuntime(path.value());
			if (!runtimePath.empty())
			{
				FileUtils::CopyAsset(path.value(), runtimePath, std::filesystem::copy_options::overwrite_existing);
				EventDispatcher::Frame().Enqueue(Event::ChangeStateRequest{runtimePath});

				eCtx.currentScenePath = path.value();
				eCtx.currentSceneRuntimePath = runtimePath;
				eCtx.sceneDirty = false;

				std::cout << "Load Scene: " << eCtx.currentScenePath << '\n';
			}
		}
	}

	void MainMenuBar::Save(EditorContext& eCtx)
	{
		// if scene file is not exist, SaveAs
		if (eCtx.currentScenePath.empty())
			SaveAs(eCtx);

		else
		{
			eCtx.engine_->GetSerializer().SaveState(eCtx.currentState, eCtx.currentScenePath.string().c_str());
			/*Serialization::SaveScene(eCtx.currentState,
				eCtx.currentScenePath.string().c_str());*/
			FileUtils::CopyAsset(eCtx.currentScenePath, eCtx.currentSceneRuntimePath, std::filesystem::copy_options::overwrite_existing);
		}

		eCtx.sceneDirty = false;
	}

	void MainMenuBar::SaveAs(EditorContext& eCtx)
	{
		// 지정한 경로가 없으면 중간 디렉터리까지 생성하고, 이미 존재하면 아무 작업도 하지 않음
		std::error_code ec;
		const auto saveDir = PathManager::ProjectResource() / "Scenes";
		std::filesystem::create_directories(saveDir, ec);

		if (ec)
		{
			TMT_ERR << "Failed to create scene directory: " << ec.message();
			return;
		}

		auto path = FileDialog::SaveFile(
			"Save Scene",
			"scene",
			"Scene Files (*.scene)\0*.scene\0""All Files (*.*)\0*.*\0",
			PathManager::ProjectResource() / "Scenes");

		if (path)
		{
			auto runtimePath = PathManager::ToRuntime(path.value());

			eCtx.engine_->GetSerializer().SaveState(eCtx.currentState, path.value().string().c_str());
			/*Serialization::SaveScene(eCtx.currentState,
				path.value().string().c_str());*/
			FileUtils::CopyAsset(path.value(), runtimePath, std::filesystem::copy_options::overwrite_existing);

			eCtx.currentScenePath = path.value();
			eCtx.currentSceneRuntimePath = runtimePath;
			eCtx.sceneDirty = false;
		}
	}

	void MainMenuBar::ReLoadScene(EditorContext& eCtx)
	{
		auto& path = eCtx.currentScenePath;
		if (!path.empty())
		{
			EventDispatcher::Frame().Enqueue(Event::ChangeStateRequest{ path });
			//eCtx.engine_->GetSerializer().LoadState(*eCtx.engine_, path.string().c_str());
			/*Serialization::LoadStateScene(
				eCtx.currentState,
				path.string().c_str()
			);*/
		}
	}

	void MainMenuBar::OpenProjectSettings(EditorContext& eCtx)
	{
		ImVec2 center = ImGui::GetMainViewport()->GetCenter();
		ImGui::SetNextWindowSize(ImVec2(500, 500));
		ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

		if (ImGui::BeginPopupModal("Project Settings", NULL, ImGuiWindowFlags_NoResize))
		{
			if (ImGui::TreeNodeEx("Collision Layer Matrix", ImGuiTreeNodeFlags_DefaultOpen))
			{
				DrawLayerMatrix(eCtx);
				ImGui::TreePop();
			}

			ImGui::SetCursorPos(ImVec2(ImGui::GetWindowSize().x - 50.f, ImGui::GetWindowSize().y - 30.f));
			if (ImGui::Button("Close"))
				ImGui::CloseCurrentPopup();

			ImGui::EndPopup();
		}
	}

	void MainMenuBar::DrawLayerMatrix(EditorContext& eCtx)
	{
		//Layer Matrix
		auto& matrix = eCtx.currentState->GetCollisionLayerMatrix();

		const int layerSize = static_cast<int>(CollisionLayer::COUNT);
		ImGuiTableColumnFlags column_flags = ImGuiTableColumnFlags_AngledHeader | ImGuiTableColumnFlags_WidthFixed;
		if (ImGui::BeginTable("Layer Collision Matrix", layerSize + 1))
		{
			ImGui::TableSetupColumn("CollisionLayer", ImGuiTableColumnFlags_NoHide | ImGuiTableColumnFlags_NoReorder | ImGuiTableColumnFlags_WidthFixed);

			for (int i = 0; i < layerSize; ++i)
				ImGui::TableSetupColumn(CollisionLayerMetas[i].name, column_flags | ImGuiTableColumnFlags_NoHeaderWidth);

			ImGui::TableAngledHeadersRow();

			for (int i = 0; i < layerSize; ++i)
			{
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);

				ImGui::AlignTextToFramePadding();
				ImGui::Text(CollisionLayerMetas[i].name);

				for (int j = layerSize - 1; j >= i; --j)
				{
					ImGui::TableSetColumnIndex(j + 1);

					const auto layerA = CollisionLayerMetas[i].layer;
					const auto layerB = CollisionLayerMetas[j].layer;

					bool canCollide = matrix.CanCollide(layerA, layerB);

					ImGui::PushID(i * layerSize + j);

					if (ImGui::Checkbox("##Collsion", &canCollide))
						matrix.SetCollisionLayer(layerA, layerB, canCollide);

					ImGui::PopID();
				}
				ImGui::NewLine();
			}
			ImGui::EndTable();
		}
	}

	void MainMenuBar::OpenPopupModal(EditorContext& eCtx)
	{
		ImVec2 center = ImGui::GetMainViewport()->GetCenter();
		ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

		if (ImGui::BeginPopupModal("Not Saved", NULL, ImGuiWindowFlags_AlwaysAutoResize))
		{
			ImGui::Text("Do you want to save your changes?\n%s",
				eCtx.currentScenePath.empty() == true ? "" : eCtx.currentScenePath.string().c_str());
			ImGui::Separator();

			ImGui::SetItemDefaultFocus();
			if (ImGui::Button("Save", ImVec2(120, 0)))
				ExecutePendingAction(eCtx, true);

			ImGui::SameLine();
			if (ImGui::Button("Don't Save", ImVec2(120, 0)))
				ExecutePendingAction(eCtx, false);
			
			ImGui::SameLine();
			if (ImGui::Button("Cancel", ImVec2(120, 0)))
				ImGui::CloseCurrentPopup();

			ImGui::EndPopup();
		}
	}

	void MainMenuBar::ExecutePendingAction(EditorContext& eCtx, bool saved)
	{
		if (saved)
			Save(eCtx);

		ImGui::CloseCurrentPopup();
		eCtx.sceneDirty = false;
		eCtx.currentScenePath = "";
		eCtx.currentSceneRuntimePath = "";

		switch (pendingAction_)
		{

			case PendingAction::NewScene:
				
				pendingAction_ = PendingAction::None;
				NewScene(eCtx);
				break;

			case PendingAction::OpenScene:

				pendingAction_ = PendingAction::None;
				OpenScene(eCtx);
				break;
		}
	}

	void MainMenuBar::ProcessShortcuts(EditorContext& eCtx)
	{
		ImGuiInputFlags shortcutFlags = ImGuiInputFlags_RouteGlobal | ImGuiInputFlags_RouteOverFocused;

		if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_N, shortcutFlags))
			NewScene(eCtx);
		
		if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_O, shortcutFlags))
			OpenScene(eCtx);

		if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, shortcutFlags))
			Save(eCtx);
	}

	void MainMenuBar::ShowCPUProfilerWindow(EditorContext&)
	{
		auto& profiler = Profiler::GetInstance();
		profiler.Update();

		size_t currFrame = profiler.GetFrameCnt();
		size_t offset = currFrame - PROFILER_SAMPLE_COUNT;
		if (currFrame < PROFILER_SAMPLE_COUNT)
			offset = 0;

		// Create ImGui window
		ImGui::SetNextWindowPos(ImVec2(0.f, ImGui::GetFrameHeight()), ImGuiCond_Once, ImVec2(0.f, 0.f));
		ImGui::SetNextWindowSize(ImVec2(600.f, 150.f), ImGuiCond_Once);

		// Draw CPU profiler graph on the window
		if (ImGui::Begin("CPU Profiler", 0, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar))
		{
			auto& registry = profiler.GetRegistry();

			if (ImPlot::BeginPlot("##CPU Profiler Graph", ImVec2(-1, 115), ImPlotFlags_Crosshairs))
			{
				ImPlot::SetupAxes(nullptr, "us", ImPlotAxisFlags_NoTickLabels);

				ImPlot::SetupAxisLimitsConstraints(ImAxis_Y1, 0, INFINITY);
				ImPlot::SetupAxisLimits(ImAxis_Y1, 0, 20000, ImPlotCond_Once);
				ImPlot::SetupAxisLimits(ImAxis_X1, 0, PROFILER_SAMPLE_COUNT, ImPlotCond_Always);

				auto view = registry.view<ExecutionTimeHistoryComponent>();
				for (auto [e, exeHistory] : view.each())
				{
					ImPlotSpec spec;
					spec.Offset = offset;

					const auto* data = exeHistory.data.GetRawArray().data();

					if (registry.all_of<TotalFrameTag>(e))
					{
						spec.FillAlpha = 0.35f;
						ImPlot::PlotShaded(exeHistory.name.data(), data, PROFILER_SAMPLE_COUNT, INFINITY, 1, 0, spec);
					}
					ImPlot::PlotLine(exeHistory.name.data(), data, PROFILER_SAMPLE_COUNT, 1, 0, spec);
				}

				ImPlot::EndPlot();
			}
		}
		ImGui::End();
	}
}
