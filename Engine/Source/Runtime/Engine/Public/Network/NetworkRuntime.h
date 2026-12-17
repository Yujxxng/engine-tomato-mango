#ifndef MANGO_NETWORKRUNTIME_H
#define MANGO_NETWORKRUNTIME_H

#include <memory>
#include <optional>

#include "Simulation/Tick/TickFwd.h"
#include "Network/WinsockInitializer.h"
#include "Network/NetTypes.h"
#include "Network/ClientRole.h"
#include "Server/ServerRole.h"

namespace tomato
{
	class NetworkRuntime
	{
	public:
		void RequestClient(bool enable) { pendingClient_ = enable; } // 요청 저장
		void EnableClient(State* currentState);
		void DisableClient() { client_.reset(); }

		void RequestServer(bool enable) { pendingServer_ = enable; }
		void EnableServer();
		void DisableServer() { server_.reset(); }

		void ApplyPending(State* currentState);

		void Start()	{ if(client_) client_->Start(); }
		void Stop()		{ if(client_) client_->Stop(); }
		bool PollIncoming(TickClock& tc)
		{
			return client_ && client_->PollIncoming(tc);
		}

		PlayerId GetMyPlayerID();
		void ProcessOutgoingMessages(Tick tick);
		void OnStateChanged(State* state, SimContext& simCtx);
		bool ShouldRollback(Tick currT, Tick& outLateT);
		void CaptureSnapshot(SimContext& ctx);
		void RollBack(SimContext& ctx);

		void SetMode(NetMode mode) { netMode_ = mode; }
		NetMode GetMode() const { return netMode_; }

		bool HasServer() const { return server_ ? true : false; }
		bool HasClient() const { return client_ != nullptr; }
		ClientRole& Client() { return *client_; }
	private:
		WinsockInitializer winsockInit_;

		NetMode netMode_{ NetMode::NM_Alone };
		std::optional<bool> pendingClient_;
		std::optional<bool> pendingServer_;

		std::unique_ptr<ServerRole> server_{ nullptr };
		std::unique_ptr<ClientRole> client_{ nullptr };
	};
}

#endif // !MANGO_NETWORKRUNTIME_H
