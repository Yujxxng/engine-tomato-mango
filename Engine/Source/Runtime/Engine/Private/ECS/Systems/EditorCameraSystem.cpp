#define GLM_ENABLE_EXPERIMENTAL
#include <iostream>
#include <glm/glm.hpp>
#include <glm/vec2.hpp>
#include <glm/gtx/string_cast.hpp>
#include "ECS/Components/Transform.h"
#include "ECS/Systems/EditorCameraSystem.h"
#include "ECS/SystemFramework/SystemUpdateContexts.h"
#include "ECS/SystemFramework/ChangeRunModeEvent.h"
#include "Simulation/SimulationConfig.h"
#include "State/State.h"
#include "Input/KeyStateMap.h"
#include "Services/Window.h"
#include "Event/EventDispatcher.h"

namespace tomato
{
    EditorCameraSystem::EditorCameraSystem()
    {
        EventDispatcher::Frame().Connect<ChangeRunModeEvent, &EditorCameraSystem::OnChangeRunMode>(*this);
    }

    void EditorCameraSystem::Update(SimContext& simCtx)
    {
        auto& registry = simCtx.state->GetRegistry();
        auto& renderCtx = registry.ctx().get<RenderContext>();
        renderCtx.mainCam = renderCtx.editorCam;

        auto& keyStateMap = KeyStateMap::GetInstance();

        if (mode_ == None)
        {
            // Reset editor camera transform
            if (resetTrf_)
            {
                resetTrf_ = false;

                camPos = INIT_POS;
                camRad = INIT_RAD;

                auto& trf = registry.get<TransformComponent>(renderCtx.editorCam);
                trf.SetPosition(camPos);
                trf.SetQuaternion(glm::quat(camRad));
            }

            // Start free look
            if (keyStateMap.IsKeyDown(Key::RightMouseButton))
                mode_ = FreeLook;

            // Start pan
            if (keyStateMap.IsKeyDown(Key::MiddleMouseButton))
                mode_ = Pan;

            if (mode_ != None)
            {
                preCursorPos.x = keyStateMap.GetKeyValue(Key::MouseX);
                preCursorPos.y = keyStateMap.GetKeyValue(Key::MouseY);

                simCtx.state->GetWindow().SetCursorDisable(true);
            }
        }

        switch (mode_)
        {
            case FreeLook:
                UpdateFreeLook(simCtx);
                break;

            case Pan:
                UpdatePan(simCtx);
                break;
        }
    }

    void EditorCameraSystem::OnChangeRunMode(const ChangeRunModeEvent &e)
    {
        if (e.newMode == RunMode::Editor)
            resetTrf_ = true;
    }

    void EditorCameraSystem::UpdateFreeLook(SimContext& simCtx)
    {
        auto& registry = simCtx.state->GetRegistry();
        auto& renderCtx = registry.ctx().get<RenderContext>();

        auto& keyStateMap = KeyStateMap::GetInstance();

        //// Finish free looking
        if (keyStateMap.IsKeyUp(Key::RightMouseButton))
        {
            mode_ = None;

            simCtx.state->GetWindow().SetCursorDisable(false);
            return;
        }

        //// Update camera position and rotation
        auto& trf = registry.get<TransformComponent>(renderCtx.editorCam);

        // Rotate camera
        glm::vec2 currCursorPos{keyStateMap.GetKeyValue(Key::MouseX), keyStateMap.GetKeyValue(Key::MouseY)};
        glm::vec2 deltaCursorPos = currCursorPos - preCursorPos;
        preCursorPos = currCursorPos;

        const float yawDelta = glm::atan(deltaCursorPos.x, MOUSE_LOOK_SENSITIVITY_DIST);
        const float pitchDelta = glm::atan(deltaCursorPos.y, MOUSE_LOOK_SENSITIVITY_DIST);

        camRad.y -= yawDelta;
        camRad.x -= pitchDelta;
        camRad.x = glm::clamp(camRad.x, glm::radians(-89.f), glm::radians(89.f));

        trf.SetQuaternion(
                glm::angleAxis(camRad.y, glm::vec3(0, 1, 0)) *
                glm::angleAxis(camRad.x, glm::vec3(1, 0, 0)));

        // Move camera
        int back = 0, right = 0;
        if (keyStateMap.IsKeyDown(Key::W))
            --back;
        if (keyStateMap.IsKeyDown(Key::S))
            ++back;
        if (keyStateMap.IsKeyDown(Key::A))
            --right;
        if (keyStateMap.IsKeyDown(Key::D))
            ++right;

        glm::vec3 dir{right, 0, back};
        const float len = glm::length(dir);
        if (len > 1)
            dir /= len;
        dir *= CAMERA_MOVE_SPEED * FIXED_DELTA_TIME;

        const auto quat = glm::quat(camRad);
        const glm::vec3 r = quat * glm::vec3(1, 0, 0);
        const glm::vec3 b = quat * glm::vec3(0, 0, 1);

        camPos += (dir.x * r + dir.z * b);
        trf.SetPosition(camPos);
    }

    void EditorCameraSystem::UpdatePan(SimContext& simCtx)
    {
        auto& registry = simCtx.state->GetRegistry();
        auto& renderCtx = registry.ctx().get<RenderContext>();

        auto& keyStateMap = KeyStateMap::GetInstance();

        //// Finish pan
        if (keyStateMap.IsKeyUp(Key::MiddleMouseButton))
        {
            mode_ = None;

            simCtx.state->GetWindow().SetCursorDisable(false);
            return;
        }

        //// Update camera position
        auto& trf = registry.get<TransformComponent>(renderCtx.editorCam);

        // Move along camera's up and right vectors
        glm::vec2 currCursorPos{keyStateMap.GetKeyValue(Key::MouseX), keyStateMap.GetKeyValue(Key::MouseY)};
        glm::vec2 deltaCursorPos = currCursorPos - preCursorPos;
        preCursorPos = currCursorPos;

        glm::vec3 cursorDir{deltaCursorPos.x, -deltaCursorPos.y, 0};
        const float cursorDirLen = glm::length(cursorDir);
        if (cursorDirLen > 1)
            cursorDir /= cursorDirLen;

        // Move along camera's front(-back) and right vectors
        glm::vec3 keyBoardDir{0};
        if (keyStateMap.IsKeyDown(Key::W))
            --keyBoardDir.z;
        if (keyStateMap.IsKeyDown(Key::S))
            ++keyBoardDir.z;
        if (keyStateMap.IsKeyDown(Key::A))
            --keyBoardDir.x;
        if (keyStateMap.IsKeyDown(Key::D))
            ++keyBoardDir.x;
        const float keyBoardDirLen = glm::length(keyBoardDir);
        if (keyBoardDirLen > 1)
            keyBoardDir /= keyBoardDirLen;

        glm::vec3 dir = cursorDir * 0.5f + keyBoardDir * 0.5f;
        dir *= CAMERA_MOVE_SPEED * FIXED_DELTA_TIME;

        const auto quat = glm::quat(camRad);
        const glm::vec3 r = quat * glm::vec3(1, 0, 0);
        const glm::vec3 u = quat * glm::vec3(0, 1, 0);
        const glm::vec3 b = quat * glm::vec3(0, 0, 1);

        camPos += (dir.x * r + dir.y * u + dir.z * b);
        trf.SetPosition(camPos);
    }
}
