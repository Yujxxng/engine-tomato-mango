#ifndef MANGO_NETWORKAPI_H
#define MANGO_NETWORKAPI_H

#include <string>
#include <vector>
#include "Network/NetworkRuntime.h"

namespace tomato
{
	// 게임 코드가 쓰는 네트워크 함수 모음, NetworkRuntime을 참조
	class NetworkAPI
	{
	public:
		explicit NetworkAPI(NetworkRuntime& rt) : rt_(rt) {}

		// 매치 제어
		void RequestMatch();	// 서버 접속 + 매치 요청
		void CancelMatch();		// 대기열/매칭 중 취소
		void LeaveMatch();		// 게임 중 나가기
		void EndGame();			// 게임 정상 종료

		// 상태 조회
		bool IsClient() const;
		bool IsGameStartReady() const;
		bool IsPlaying() const;
		PlayerId GetMyPlayerID() const;
		ClientNetworkState GetState() const;
		uint16_t GetLocalUdpPort() const;
		std::vector<PeerInfo> GetPeers() const;

	private:
		ClientNetwork* Net() const; //Client 없으면 nullptr

		NetworkRuntime& rt_;
	};
}

#endif //MANGO_NETWORKAPI_H
