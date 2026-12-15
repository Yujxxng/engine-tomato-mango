#ifndef MANGO_NETTESTSTATE_H
#define MANGO_NETTESTSTATE_H

#include "State/State.h"
#include "Network/NetTypes.h"
#include "Collision/CollisionEventFwd.h"

class NetTestState : public tomato::State
{
public:
    explicit NetTestState(tomato::Engine& engine);
    ~NetTestState() override;

    void Init() override;
    void Update() override;
    void Exit() override;

    void CreateDefaultEntities() override;

private:
    entt::entity CreatePlayerCharacter(tomato::PlayerId id);
    void SpawnTestItems();

    void OnTriggerEnter(const tomato::TriggerEnterEvent& event);
};

#endif //MANGO_NETTESTSTATE_H