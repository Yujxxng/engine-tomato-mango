#include "HierarchyPanel.h"

#include "Services/Window.h"

#include "Prefab/Prefab.h"
#include "Prefab/UIPrefab.h"
#include "ECS/Entity/Entity.h"

#include "Resource/AssetRegistry.h"
#include "Resource/PathManager.h"

#include "GLFW/glfw3.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <entt/entt.hpp>
#include "State/State.h"

#include "Serialization/ComponentRegistry.h"

#include "ECS/Components/Nametag.h"
#include "ECS/Components/Visibility.h"
#include "ECS/Components/Hierarchy.h"
#include "ECS/Components/Camera.h"
#include "ECS/Components/Particle.h"
#include "ECS/Components/EditorTag.h"
#include "ECS/Components/PendingDestroy.h"
#include "Particle/ParticleEmitterPool.h"

#include "ECS/Entity/Hierarchy.h"
#include <iostream>
namespace tomato
{
	HierarchyPanel::HierarchyPanel(float width, float height, float x, float y) : EditorPanel(width, height, x, y)
	{
		open_ = true;
		LoadResources();
	}

	void HierarchyPanel::LoadResources()
	{
		icon_visibility[0] =
			AssetRegistry<Texture>::GetInstance().
			Get(GetAssetID(PathManager::RuntimeIcon("visibility_off.png").string().c_str()))->GetHandle();

		icon_visibility[1] =
			AssetRegistry<Texture>::GetInstance().
			Get(GetAssetID(PathManager::RuntimeIcon("visibility_on.png").string().c_str()))->GetHandle();
	}

	void HierarchyPanel::Draw(EditorContext& editorCtx)
	{
		//if (!open_) return;
		
		ImGui::SetNextWindowPos(ImVec2(posX_, ImGui::GetFrameHeight()), ImGuiCond_Once, ImVec2(1.f, 0.f));
		ImGui::SetNextWindowSize(ImVec2(width_, height_), ImGuiCond_Once);

		std::string sceneName =
			editorCtx.currentScenePath.empty() == true ?
			"New Scene" : editorCtx.currentScenePath.stem().string();

		if (ImGui::Begin("Hierarchy", 0, ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoBringToFrontOnFocus))
		{
			SetPos({ImGui::GetWindowPos().x, ImGui::GetWindowPos().y});
			MenuBar(editorCtx);

			if (editorCtx.sceneDirty)
				sceneName += " *";

			if (ImGui::CollapsingHeader(sceneName.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
			{
				auto view = editorCtx.currentState->GetRegistry().view<ActiveTag, RootEntityTag, NametagComponent>(entt::exclude<EditorHiddenTag>);

				for (auto [e, tag] : view.each())
				{
					/*if (editorCtx.currentState->GetRegistry().all_of<EditorHiddenTag>(e))
						continue;*/
					DrawEntity(editorCtx, e);
				}

				ImGui::InvisibleButton("HierarchyBackground", ImGui::GetContentRegionAvail());
				DragDropTargetBackground(editorCtx);
			}
		}
		ImGui::End();
	}

	void HierarchyPanel::DrawEntity(EditorContext& editorCtx, entt::entity e)
	{
		auto& r = editorCtx.currentState->GetRegistry();

		// if (auto* runtime = r.try_get<ParticleRuntimeComponent>(e);
		// 	runtime != nullptr && !runtime->active) return;

		auto* hierarchy = r.try_get<HierarchyComponent>(e);

		bool opened = DrawRow(editorCtx, e);

		if (!opened)
			return;

		if(hierarchy)
		{
			for (auto child : hierarchy->children)
				DrawEntity(editorCtx, child);
		}

		ImGui::TreePop();
	}

	bool HierarchyPanel::DrawRow(EditorContext& editorCtx, entt::entity e)
	{
		auto& r = editorCtx.currentState->GetRegistry();

		auto& tag = r.get<NametagComponent>(e);
		VisibleButton(editorCtx, e, tag.name);
		ImGui::SameLine();
		
		ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_OpenOnArrow; // | ImGuiTreeNodeFlags_DrawLinesToNodes | ImGuiTreeNodeFlags_DrawLinesFull;
		
		auto* hierarchy = r.try_get<HierarchyComponent>(e);
		if (!hierarchy || hierarchy->children.empty())
			flags |= ImGuiTreeNodeFlags_Leaf;

		if (editorCtx.selectedEntity == e)
			flags |= ImGuiTreeNodeFlags_Selected;

		ImGui::PushID((int)entt::to_integral(e));
		bool is_open = ImGui::TreeNodeEx("Entity Node", flags, tag.name.c_str());

		DragDropSource(editorCtx, e);
		DragDropTarget(editorCtx, e);

		if (ImGui::IsItemClicked())
			editorCtx.selectedEntity = e;

		if (ImGui::BeginPopupContextItem())
		{
			if (editorCtx.selectedEntity != e)
				editorCtx.selectedEntity = e;

			ShowMoreButton(editorCtx);

			ImGui::EndPopup();
		}
		ImGui::PopID();

		return is_open;
	}

	void HierarchyPanel::DragDropSource(EditorContext& editorCtx, entt::entity e)
	{
		if (ImGui::BeginDragDropSource())
		{
			entt::entity entity = e;
			ImGui::SetDragDropPayload("HIERARCHY_ENTITY", &entity, sizeof(entity));

			auto& tag = editorCtx.currentState->GetRegistry().get<NametagComponent>(e);
			ImGui::Text(tag.name.c_str());

			ImGui::EndDragDropSource();
		}
	}

	void HierarchyPanel::DragDropTarget(EditorContext& editorCtx, entt::entity e)
	{
		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("HIERARCHY_ENTITY"))
			{
				IM_ASSERT(payload->DataSize == sizeof(entt::id_type));
				auto dragged = *(const entt::entity*)payload->Data;

				SetHierarchy(editorCtx.currentState->GetRegistry(), e, dragged);
				editorCtx.sceneDirty = true;
			}

			ImGui::EndDragDropTarget();
		}
	}

	void HierarchyPanel::DragDropTargetBackground(EditorContext& editorCtx)
	{
		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("HIERARCHY_ENTITY"))
			{
				IM_ASSERT(payload->DataSize == sizeof(entt::id_type));
				auto dragged = *(const entt::entity*)payload->Data;

				SetHierarchy(editorCtx.currentState->GetRegistry(), entt::null, dragged);
				editorCtx.sceneDirty = true;
			}

			ImGui::EndDragDropTarget();
		}
	}

	void HierarchyPanel::CreateAndSetHierarchyEntity(EditorContext& editorCtx, entt::entity e, bool hierarchy)
	{
		if (hierarchy)
			SetHierarchy(editorCtx.currentState->GetRegistry(), editorCtx.selectedEntity, e);

		editorCtx.sceneDirty = true;
	}

	void HierarchyPanel::MenuBar(EditorContext& editorCtx)
	{
		if (ImGui::BeginMenuBar())
		{
			if (ImGui::BeginMenu("Add"))
			{
				AddItems(editorCtx, false);

				ImGui::EndMenu();
			}
			ImGui::EndMenuBar();
		}
	}

	void HierarchyPanel::AddItems(EditorContext& editorCtx, bool isPopup)
	{
		entt::registry& reg = editorCtx.currentState->GetRegistry();
		auto selected = editorCtx.selectedEntity;

		if (ImGui::MenuItem("Create Empty"))
			 CreateAndSetHierarchyEntity(editorCtx, selected = Prefab::CreateBaseEntity(reg), isPopup);
		

		if (ImGui::BeginMenu("Game Object"))
		{
			if (ImGui::MenuItem("Camera"))
			{
				auto view = reg.view<MainCameraTag>();
				CreateAndSetHierarchyEntity(
					editorCtx,
					selected = Prefab::CreateCamera(reg, true, view.empty() ? true : false),
					isPopup);
			}

			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("UI"))
		{
			if (ImGui::MenuItem("Canvas"))
				CreateAndSetHierarchyEntity(editorCtx, selected = UIPrefab::CreateCanvas(reg), isPopup);

			if (ImGui::MenuItem("Button"))
				CreateAndSetHierarchyEntity(editorCtx, selected = UIPrefab::CreateButton(reg), isPopup);				

			if (ImGui::MenuItem("Text"))
				CreateAndSetHierarchyEntity(editorCtx, selected = UIPrefab::CreateText(reg), isPopup);

			if (ImGui::MenuItem("Image"))
				CreateAndSetHierarchyEntity(editorCtx, selected = UIPrefab::CreateImage(reg), isPopup);

			ImGui::EndMenu();
		}

		if (ImGui::MenuItem("Particle"))
		{
			//@TODO : Change default particle asset
			auto& particlePool = editorCtx.currentState->GetRegistry().ctx().get<ParticleEmitterPool>();
			auto newParticle = particlePool.Acquire(reg, glm::vec3(0));
			if (newParticle != entt::null)
				selected = newParticle;
		}

		editorCtx.selectedEntity = selected;
	}

	void HierarchyPanel::VisibleButton(EditorContext& editorCtx, entt::entity e, std::string& str)
	{
		auto& reg = editorCtx.currentState->GetRegistry();

		std::string label = "visible" + str;

		auto* visibility = reg.try_get<VisibilityComponent>(e);
		if (ImGui::ImageButton(label.c_str(), icon_visibility[visibility->visible && visibility->inheritedVisible], ImVec2(15.f, 15.f)))
		{
			ToggleVisible(reg, e);
			editorCtx.sceneDirty = true;
		}
	}

	void HierarchyPanel::ToggleVisible(entt::registry& reg, entt::entity e)
	{
		auto& visibility = reg.get<VisibilityComponent>(e);
		visibility.visible = !visibility.visible;

		UpdateInheritedVisibility(reg, e);
	}

	void HierarchyPanel::UpdateInheritedVisibility(entt::registry& reg, entt::entity e)
	{
		auto& visibility = reg.get<VisibilityComponent>(e);
		
		bool currentVisible = visibility.visible && visibility.inheritedVisible;

		auto* hierarchy = reg.try_get<HierarchyComponent>(e);
		if (!hierarchy) return;

		for (auto& child : hierarchy->children)
		{
			auto& cVisibility = reg.get<VisibilityComponent>(child);
			cVisibility.inheritedVisible = currentVisible;

			UpdateInheritedVisibility(reg, child);
		}
	}

	void SetVisible(entt::registry& reg, entt::entity e, bool parentVisibility)
	{
		auto* visibility = reg.try_get<VisibilityComponent>(e);
		if (visibility)
		{
			visibility->visible = !visibility->visible;
			visibility->inheritedVisible = parentVisibility;

			auto* hierarchy = reg.try_get<HierarchyComponent>(e);
			if (hierarchy)
			{
				for (auto& child : hierarchy->children)
					SetVisible(reg, child, visibility->inheritedVisible);
			}
		}
	}

	void HierarchyPanel::ShowMoreButton(EditorContext& editorCtx)
	{
		int t_entitynum = (int)editorCtx.selectedEntity;

		auto& reg = editorCtx.currentState->GetRegistry();
		if (ImGui::MenuItem("Delete"))
		{
//			DestroyHierarchySubtree(reg, editorCtx.selectedEntity);
            reg.emplace<PendingDestroyComponent>(editorCtx.selectedEntity, editorCtx.tick);
			editorCtx.selectedEntity = entt::null;
			editorCtx.sceneDirty = true;
		}

		ImGui::Separator();

		AddItems(editorCtx, true);
	}
}
