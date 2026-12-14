#ifndef MANGO_NETTESTSTATE_H
#define MANGO_NETTESTSTATE_H

#include "State/State.h"
#include "Network/NetTypes.h"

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
};

#endif //MANGO_NETTESTSTATE_H