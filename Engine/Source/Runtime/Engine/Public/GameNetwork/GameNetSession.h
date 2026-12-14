#ifndef MANGO_GAMENETSESSION_H
#define MANGO_GAMENETSESSION_H

#include <array>
#include <cstdint>
#include <chrono>
#include <limits>
#include "Network/NetworkFwd.h"
#include "Network/NetTypes.h"
#include "GameNetwork/GameNetworkFwd.h"
#include "State/StateFwd.h"

namespace tomato
{
	/**
	 * @brief Bridge between ClientNetwork and the game simulation for one match.
	 *
	 * 하나의 매치 동안 ClientNetwork와 게임 시뮬레이션 사이를 잇는다.
	 * - 로컬 입력 송신, 원격 입력 수신
	 * - 플레이어별 입력 확정/예측, confirmed tick, 롤백할 틱 계산
	 * TODO:
	 * - 연결이 끊긴 플레이어의 제거 틱 관리
	 */
	class GameNetSession
	{
	public:
		GameNetSession(State* state);

		/**
		 * 새로운 매치 시작 전 각 원격 플레이어의 상태를 초기화
		 * @param startTick 매치에서 시뮬레이션 시작할 틱
		 */
		void BeginMatch(int64_t startTick);
		void OnMatchEnded();

		/**
		 * 상대의 ack를 갱신하고, 원격 입력을 State의 입력 타임라인에 기록한다.
		 * 예측과 실제 원격 입력이 다르면 롤백 틱을 갱신한다.
		 */
		void OnInputReceived(const InputCommand& inputCmd);
		/**
		 * 시뮬레이션 전, 아직 받지 못한 원격 플레이어 입력을 예측하여 State의 입력 타임라인에 기록한다.
		 * @param tick 시뮬레이션 할 틱
		 * @remark tick 이전에 받은 가장 최근 실제 입력의 down 만을 유지한다.
		 */
		void PredictRemoteInputs(int64_t tick);

		/**
		 * 각 피어마다 아직 ack 받지 못한 틱부터 tick까지의 로컬 입력, 해당 피어 입력에 대한 ack를 보낸다.
		 * 매 프레임 (스톨 중에도) 호출한다.
		 * @param tick 가장 최근 시뮬레이션 된 틱
		 */
		void SendLocalInput(int64_t tick);

		void SetState(State* newState) { state_ = newState; }
		void SetNetwork(ClientNetwork* network) { network_ = network; }

        void ResetRollbackTick(int64_t t) { rollbackTick_ = t; }
		/**
		 * @return 이번 프레임에 롤백할 틱 (처음 예측이 틀린 틱이 반환되며, 없는 경우 현재 틱이 반환됨)
		 */
		int64_t GetRollbackTick() const { return rollbackTick_; }

		/**
		 * @return 모든 원격 플레이어의 입력을 빠짐없이 받은 가장 마지막 틱
		 * @remark 이 틱 이하로는 롤백이 일어나지 않는다. 원격 플레이어가 없으면 INT64_MAX을 반환한다.
		 */
		int64_t GetConfirmedTick() const;
        /**
         * @param playerId 원격 플레이어 ID
         * @return 원격 플레이어 한 명의 입력을 빠짐없이 받은 가장 마지막 틱
         * @remark 매치 시작 전이면 -1을 반환
         */
		int64_t GetConfirmedTick(PlayerId playerId) const;

		/**
		 * @param tick 로컬 시뮬레이션을 잠깐 멈춰야 할 지 확인할 틱
		 * @return tick을 시뮬레이션하면 롤백 범위가 MAX_ROLLBACK_TICKS를 넘게 되는 경우 true
		 */
		bool ShouldStall(int64_t tick) const;

		void DebugPrintInputStatus(int64_t currT) const;	// for packet-loss test

		bool IsPeerInputActive(PlayerId id);
		/**
		 * @param tick 플레이어의 존재를 확인할 시점
		 * @return 해당 플레이어가 존재하지 않으면 false, 그 외 모든 경우 true
		 */
		bool IsPlayerActiveAt(PlayerId id, int64_t tick) const;

        /**
         * 이탈한 원격 플레이어를 removeTick부터 제거
         * @param id 이탈한 원격 플레이어 ID
         * @param removeTick 원격 플레이어를 제거할 시점 (모든 클라이언트가 같은 값을 써야 하므로 서버로부터 받음)
         * @remark removeTick 이후 id의 입력은 실제 입력 유무와 상관없이 적용되지 않는다.
         */
        void RemovePlayer(PlayerId id, int64_t removeTick);
		/**
		 * 제거 틱이 지난 플레이어의 캐릭터 엔티티에서 ActiveTag를 제거
		 * @param tick 시뮬레이션할 틱
		 */
		void DeactivateRemovedPlayers(int64_t tick);

	private:
        static constexpr int64_t NOT_REMOVED = std::numeric_limits<int64_t>::max();

		/// 원격 플레이어 한 명에 대한 입력 수신 상태
		struct PeerInputStatus
		{
			bool active{false};

			/// 연속 수신 마지막 틱
			int64_t confirmedTick{-1};
			/// confirmedTick의 실제 입력
			ActionSnapshot confirmedInput;

			/// 상대가 내 입력을 빠짐없이 받은 가장 마지막 틱
			int64_t ackedTick{-1};

            /// 플레이어가 제거되는 시점의 틱
            int64_t removeTick{NOT_REMOVED};

			/// 수신 여부 확인용 (received[t] == t 이면 t틱의 입력 수신 완료)
			Timeline<int64_t> received;
		};

		static bool IsReceived(const PeerInputStatus& peer, const int64_t tick)
		{
			return peer.received[tick] == tick;
		}

		/// 원격 입력 하나를 기록하고, 예측과 다르면 롤백 틱 갱신
		void StoreRemoteInput(PlayerId id, const ActionSnapshot& input);

		/// PeerInputStatus의 received를 참고하여 confirmedTick과 confirmedInput을 업데이트
		void AdvanceConfirmedTick(PlayerId id);

		/// tick 이전에 받았던 가장 최근의 실제 원격 입력을 반환 (예측 기준으로 사용하기 위함)
		ActionSnapshot FindLatestReceivedInput(PlayerId id, int64_t tick) const;

		std::array<PeerInputStatus, MAX_MATCH_PLAYERS> peers_;

		State* state_{ nullptr };
		ClientNetwork* network_{ nullptr };

		int64_t rollbackTick_{0};

		int64_t lastSentTick_{-1};
		std::chrono::steady_clock::time_point lastSendTime_;
	};
}
#endif //MANGO_GAMENETSESSION_H
