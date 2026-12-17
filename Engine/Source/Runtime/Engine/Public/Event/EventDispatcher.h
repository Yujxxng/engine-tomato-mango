#ifndef MANGO_EVENTDISPATCHER_H
#define MANGO_EVENTDISPATCHER_H

#include <memory>
#include <entt/entt.hpp>

namespace tomato {
    class EventDispatcher {
        EventDispatcher() {
            dispatcher_ = std::make_unique<entt::dispatcher>();
        }

    public:
        ~EventDispatcher() = default;

        // 틱 단위: 시뮬레이션, FixedUpdate / Resimulate에서 Update
        static EventDispatcher& Simulation()
        {
            static EventDispatcher instance;
            return instance;
        }

        // 프레임 단위: UI, Editor, 엔진 등, 메인 루프에서 프레임당 1회 Update
        static EventDispatcher& Frame()
        {
            static EventDispatcher instance;
            return instance;
        }

        template<typename E>
        void Connect()
        {
            dispatcher_->sink<E>();
        }

        template<typename E, auto Candidate>
        void Connect()
        {
            dispatcher_->sink<E>().template connect<Candidate>();
        }

        template<typename E, auto Candidate, typename T>
        void Connect(T& instance)
        {
            dispatcher_->sink<E>().template connect<Candidate>(instance);
        }

        template<typename E>
        void Enqueue(const E& e)
        {
            dispatcher_->enqueue(e);
        }

        template<typename E>
        void Trigger(const E& e)
        {
            dispatcher_->trigger(e);
        }

        template<typename E>
        void Update() {
            dispatcher_->update<E>();
        }

        void Update()
        {
            dispatcher_->update();
        }

        template<typename E, auto Candidate>
        void Disconnect()
        {
            dispatcher_->sink<E>().template disconnect<Candidate>();
        }

        template<typename E, auto Candidate, typename T>
        void Disconnect(T& instance)
        {
            dispatcher_->sink<E>().template disconnect<Candidate>(instance);
        }

        void ClearEvents()
        {
            dispatcher_->clear();
        }

        void Clear()
        {
            dispatcher_ = std::make_unique<entt::dispatcher>();
        }

    private:
        std::unique_ptr<entt::dispatcher> dispatcher_;
    };
}

#endif //MANGO_EVENTDISPATCHER_H
