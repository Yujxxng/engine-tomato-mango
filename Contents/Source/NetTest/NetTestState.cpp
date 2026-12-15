#include "NetTest/NetTestState.h"
#include "NetTest/TestItemPool.h"
#include "Engine/Engine.h"
#include "ECS/Components/Components.h"
#include "ECS/Entity/Hierarchy.h"
#include "Collision/CollisionEvent.h"
#include "Event/EventDispatcher.h"
#include "Prefab/Prefab.h"
#include "Utils/RegistryEntry.h"
REGISTER_STATE(NetTestState)

using namespace tomato;

namespace
{
    struct PlayerSpawnSetting
    {
        glm::vec3 position;
        glm::vec4 color;
    };

    constexpr PlayerSpawnSetting PLAYER_SPAWN_SETTINGS[] =
    {
        { glm::vec3( 1.5f, -1.f,  1.5f), glm::vec4(0.f,  1.f,  1.f,  1.f) },
        { glm::vec3(-1.5f, -1.f,  1.5f), glm::vec4(0.f,  0.5f, 0.2f, 1.f) },
        { glm::vec3( 1.5f, -1.f, -1.5f), glm::vec4(1.f,  0.6f, 0.f,  1.f) },
        { glm::vec3(-1.5f, -1.f, -1.5f), glm::vec4(0.8f, 0.3f, 0.9f, 1.f) }
    };

    void EmplaceHierarchyNoSaveTag(entt::registry& reg, const entt::entity root)
    {
        reg.emplace_or_replace<NoSaveTag>(root);

        if (const auto* hierarchy = reg.try_get<HierarchyComponent>(root))
        {
            for (const entt::entity child : hierarchy->children)
                EmplaceHierarchyNoSaveTag(reg, child);
        }
    }
}

NetTestState::NetTestState(Engine& engine) : State(engine) {}
NetTestState::~NetTestState() = default;

void NetTestState::Init()
{
    //// 캐릭터 생성
    std::vector<PlayerId> ids;
    for (const auto& peer : engine_.Network().GetPeers())
        ids.push_back(peer.id);
    std::ranges::sort(ids);

    if (ids.empty())
        ids.push_back(0); // 네트워크 매치가 아니면 로컬 플레이어 캐릭터만 생성

    for (const PlayerId id : ids)
    {
        const entt::entity character = CreatePlayerCharacter(id);
        EmplaceHierarchyNoSaveTag(registry_, character);
    }

    //// 아이템 풀
    TestItemPool::EmplaceInContext(registry_);
    engine_.SetRollbackComponent<TestItemPool>();
    
    SpawnTestItems();

    //// 충돌 이벤트 연결
    EventDispatcher::GetInstance().Connect<TriggerEnterEvent, &NetTestState::OnTriggerEnter>(*this);
}

void NetTestState::Update() {}

void NetTestState::Exit()
{
    EventDispatcher::GetInstance().Disconnect<TriggerEnterEvent, &NetTestState::OnTriggerEnter>(*this);
}

void NetTestState::CreateDefaultEntities()
{
    //// Ground
    const entt::entity gnd = Prefab::CreateGround(registry_);
    auto& trfGnd = registry_.get<TransformComponent>(gnd);
    trfGnd.SetPosition(0, -3, 0);
    trfGnd.SetScale(20, 0.1, 20);
    registry_.get<RenderComponent>(gnd).color = {0.719f, 0.839f, 0.573f, 1.f};
}

entt::entity NetTestState::CreatePlayerCharacter(const PlayerId id)
{
    if (id >= std::size(PLAYER_SPAWN_SETTINGS))
    {
        TMT_WARN << "No spawn setting for player " << static_cast<int>(id);
        return entt::null;
    }

    const PlayerSpawnSetting& spawnSet = PLAYER_SPAWN_SETTINGS[id];

    const entt::entity player = Prefab::CreateCharacter(registry_, true, "Player " + std::to_string(id));
    registry_.get<TransformComponent>(player).SetPosition(spawnSet.position);
    registry_.get<RenderComponent>(player).color = spawnSet.color;

    registry_.get<PlayerControlledComponent>(player).playerIdx = id;

    EmplaceHierarchyNoSaveTag(registry_, player);

    return player;
}

void NetTestState::SpawnTestItems()
{
    constexpr float FIRST_OFFSET = 1.5f;
    constexpr float SPACING = 1.f;

    auto& pool = registry_.ctx().get<TestItemPool>();
    for (const PlayerSpawnSetting& spawn : PLAYER_SPAWN_SETTINGS)
    {
        const float dirX = spawn.position.x >= 0 ? 1.f : -1.f;
        for (int i = 0; i < 3; ++i)
        {
            const float x = spawn.position.x + dirX * (FIRST_OFFSET + SPACING * i);
            pool.Acquire(registry_, glm::vec3(x, -2.45f, spawn.position.z));
        }
    }
}

void NetTestState::OnTriggerEnter(const TriggerEnterEvent& event)
{
    entt::entity item = entt::null;
    entt::entity other = entt::null;

    if (registry_.all_of<TestItemTag>(event.a))
    {
        item = event.a;
        other = event.b;
    }
    else if (registry_.all_of<TestItemTag>(event.b))
    {
        item = event.b;
        other = event.a;
    }
    else
        return;

    if (!registry_.all_of<CharacterTag>(GetRootEntity(registry_, other)))
        return;

    if (!registry_.all_of<ActiveTag>(item))
        return; // 중복 반납 막음

    registry_.ctx().get<TestItemPool>().Release(registry_, item);
    std::cout << "[NetTest] Item released (entity: " << entt::to_integral(item) << ")\n";
}