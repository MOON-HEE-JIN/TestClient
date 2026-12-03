#pragma once

#include "Stub/GameClient.GameServerToClientStub.g.h"
#include "Stub/GameClient.GameServerToClientStub.g.cpp"

#include "CClient.h"
#include "CUtill/CPacket.h"
#include "Stub/GameClient.PacketEnumDef.g.h"

using namespace Rpc::GameClient;

class CClient;

class CPacketProc : public GameServerToClientStub<CClient, CPacket>
{
public:
	CPacketProc() {};
	~CPacketProc() {};
private:
	// Stub을(를) 통해 상속됨
	int DO_GAME_LOOPBACK(CClient* pTarget, CPacket& pReqPacket);
	
	int DO_ERROR_PACKET(CClient* pTarget, CPacket& pReqPacket);
	int DO_ERROR_RESULT(CClient* pTarget, int ret, int type);

	// Stub을(를) 통해 상속됨
	int DO_GAME_CHANGEZONE(CClient* pTarget, CPacket& pReqPacket) override;
	// Stub을(를) 통해 상속됨
	int DO_LOGIN_CONNECTINFO(CClient* pTarget, CPacket& pReqPacket) override;

	// Stub을(를) 통해 상속됨
	int DO_GAME_MOVESTART(CClient* pTarget, CPacket& pReqPacket) override;
	int DO_GAME_MOVESTOP(CClient* pTarget, CPacket& pReqPacket) override;

	// Stub을(를) 통해 상속됨
	int DO_GAME_CHANGEINGZONE(CClient* pTarget, CPacket& pReqPacket) override;

	// Stub을(를) 통해 상속됨
	int DO_GAME_TELEPORT(CClient* pTarget, CPacket& pReqPacket) override;

	// Stub을(를) 통해 상속됨
	int DO_GAME_AOI_IN_PLAYER(CClient* pTarget, CPacket& pReqPacket) override;
	int DO_GAME_AOI_IN_PLAYERS(CClient* pTarget, CPacket& pReqPacket) override;
	int DO_GAME_AOI_OUT_PLAYER(CClient* pTarget, CPacket& pReqPacket) override;
	int DO_GAME_AOI_OUT_PLAYERS(CClient* pTarget, CPacket& pReqPacket) override;

	// Stub을(를) 통해 상속됨
	int DO_GAME_OTHERMOVESTART(CClient* pTarget, CPacket& pReqPacket) override;

	// Stub을(를) 통해 상속됨
	int DO_GAME_AOI_IN_PLAYERS_MOVE(CClient* pTarget, CPacket& pReqPacket) override;

	// GameServerToClientStub을(를) 통해 상속됨
	int DO_LOGIN_TEMP_001(CClient* pTarget, CPacket& pReqPacket) override;
    int DO_LOGIN_TEMP_002(CClient* pTarget, CPacket& pReqPacket) override;
    int DO_LOGIN_COMPLETE_LOGIN(CClient* pTarget, CPacket& pReqPacket) override;
    int DO_LOGIN_SPAWN_ZONE(CClient* pTarget, CPacket& pReqPacket) override;
    int DO_LOGIN_AUTHCODE(CClient* pTarget, CPacket& pReqPacket) override;
};