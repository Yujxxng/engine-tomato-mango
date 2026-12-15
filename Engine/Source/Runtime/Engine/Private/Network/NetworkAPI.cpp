#include "Network/NetworkAPI.h"
#include <iostream>

namespace tomato
{
	ClientNetwork* NetworkAPI::Net() const
	{
		return rt_.HasClient() ? &rt_.Client().Network() : nullptr;
	}

	void NetworkAPI::RequestMatch()
	{
		auto* net = Net();
		if (!net) return;

		if (!net->ConnectToServer())
		{
			std::cout << "Can not Connect Server. Please check if the server is active.\n";
			return;
		}

		net->RequestMatch();
	}

	void NetworkAPI::CancelMatch()
	{
		auto* net = Net();
		if (!net) return;

		switch (net->GetNetState())
		{
		case ClientNetworkState::NSS_Idle:	// 대기열
		case ClientNetworkState::NSS_Hello:	// 매칭중
		case ClientNetworkState::NSS_Lobby:
			net->SendTCPPacket(TCPPacketType::MATCH_CANCEL);
			break;
		default: break;						// 게임 중이면 LeaveMatch
		}
	}

	void NetworkAPI::LeaveMatch()
	{
		if (auto* n = Net())
			n->LeaveMatch();
	}

	void NetworkAPI::EndGame()
	{
		if (auto* n = Net())
			n->EndGame();
	}

	bool NetworkAPI::IsClient() const
	{
		return rt_.HasClient();
	}

	bool NetworkAPI::IsGameStartReady() const
	{
		auto* n = Net();
		return n && n->IsStartTimeReached();
	}

	bool NetworkAPI::IsPlaying() const
	{
		auto* n = Net();
		return n && n->IsPlaying();
	}

	PlayerId NetworkAPI::GetMyPlayerID() const
	{
		auto* n = Net();
		return n ? n->GetMyPlayerID() : 0;
	}

	ClientNetworkState NetworkAPI::GetState() const
	{
		auto* n = Net();
		return n ? n->GetNetState() : ClientNetworkState::NSS_Uninitialized;
	}

	uint16_t NetworkAPI::GetLocalUdpPort() const
	{
		auto* n = Net();
		return n ? n->GetLocalUdpPort() : 0;
	}

	std::vector<PeerInfo> NetworkAPI::GetPeers() const
	{
		auto* n = Net();
		return n ? n->GetPeerInfos() : std::vector<PeerInfo>{};
	}
}
