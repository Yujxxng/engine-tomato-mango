#ifndef MANGO_MATCH_TYPES_H
#define MANGO_MATCH_TYPES_H

#include <typeinfo>
#include <vector>
#include <unordered_map>

#include "Simulation/Tick/TickFwd.h"
#include "Network/TCPSocket.h"
#include "Network/PacketTypes.h"

namespace tomato
{
	namespace MatchConstants
	{
		constexpr uint8_t		MAX_MATCH_PLAYER = 3;
		constexpr float			MATCH_WAIT_TIME = 20.0f;
		constexpr float			CONNECT_TIMEOUT_SEC = 10.0f;
		constexpr float			TICK_SYNC_TIMEOUT_SEC = 3.0f;
		constexpr ServerTimeMs	START_SERVER_TIME = 10000;
	}

	enum class MatchRequestAction : uint8_t
	{
		NONE,
		Enqueue,
		Cancel,
		Success,
		Failed,

		GameEnd,
		Leave,
		Disconnect,

		TickReport,

		COUNT
	};

	struct MatchRequestCommand
	{
		SessionId sessionId;
		tomato::SocketAddress address;
		std::string name;
		MatchId matchId;
		MatchRequestAction action;

		// TickReport 용
		PlayerId targetPlayerId{ 0 }; 
		Tick tick{ -1 };
	};

	struct SendRequestCommand
	{
		SessionId sessionId;
		uint16_t size;
		std::vector<uint8_t> data;

		explicit SendRequestCommand(SessionId id, uint16_t size)
			: sessionId(id), size(size), data(size) {
		}
	};
	using SendCommandPtr = std::unique_ptr<SendRequestCommand>;

	struct MatchRequest
	{
		SessionId sessionId;
		tomato::SocketAddress address;
		std::string name;
		RequestId requestId;
		ServerTimeMs enqueueTime;
		int retryCount;
	};

	enum class MatchState;
	struct MatchContext
	{
		MatchId matchId;
		MatchState state;
		uint8_t playerNum;
		std::vector<MatchRequest> players;
	};

	enum class MatchUpdateResult
	{
		None,
		ReadyToStart,
		Failed,

		COUNT
	};

	/* Idle은 값만 존재하고 실제로 맵에 저장하지 않음 (Idle 상태 == 맵에 존재 X) */
	enum class ClientMatchState : uint8_t { Idle, Queued, Matching, InGame, COUNT };
	enum class MatchPlayerState : uint8_t { InGame, Finished, Left, Disconnected, COUNT };

	struct ClientMatchInfo
	{
		ClientMatchState state;
		MatchId matchId;
	};

	struct TickSyncRound
	{
		// 누가 어떤 tick을 보고했는지
		// 첫 report만 인정하기 위해 try_emplace 사용
		std::unordered_map<SessionId, Tick> reports;
		float elapsed{ 0.f };	// 타임아웃 확인
	};

	struct ActiveMatch
	{
		MatchId matchId;
		std::vector<SessionId> players; // 인덱스 = playerId
		std::vector<MatchPlayerState> playerStates;
		std::unordered_map<PlayerId, TickSyncRound> tickRounds;	// key = 끊긴 playerId
	};
}

#endif // !MANGO_MATCH_TYPES_H
