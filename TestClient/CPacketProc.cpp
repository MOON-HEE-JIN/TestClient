#include "CPacketProc.h"
#include "Stub/GameClient.PacketEnumDef.g.h"
#include "AoiTestRecorder.h"
#include "CWinAPIThread.h"
#include "GameDefines.h"

namespace
{
	void EnqueueEntity(int id, float x, float z)
	{
		CPacket render;
		render << id << x << z;
		g_renderQueue.Enqueue(PROC_MSG(ERENDER_SET_ENTITY, render));
	}
}

int CPacketProc::DO_GAME_LOOPBACK(CClient* pTarget, CPacket& pReqPacket)
{
	return 0;
}

int CPacketProc::DO_ERROR_PACKET(CClient* pTarget, CPacket& pReqPacket)
{
	return 0;
}

int CPacketProc::DO_ERROR_RESULT(CClient* pTarget, int ret, int type)
{
	return 0;
}

int CPacketProc::DO_GAME_CHANGEZONE(CClient* pTarget, CPacket& pReqPacket)
{
	st_STC_ChangeZone res;
	pReqPacket >> res;

	if (res.ret == 0)
	{
		if (res.channel == 0 && res.zone == 0)
		{
			printf("Connect LoginZone\n");
			if (pTarget->GetFirstLoginZone())
				pTarget->SetEnterLoginZone();
		}
		else
		{
			printf("Channel : %d, Zone : %d\n", res.channel, res.zone);
			printf("Move Game Zone\n");
		}
		pTarget->NotifyZoneEntered(res.channel, res.zone, res.spawn);
		
		CPacket clear;
		g_renderQueue.Enqueue(PROC_MSG(ERENDER_CLEAR_ENTITIES, clear));

		CPacket render;
		render << res.spawn.X << res.spawn.Z;
		g_renderQueue.Enqueue(PROC_MSG(ERENDER_LOCAL_PLAYER_POS, render));
	}

	return 0;
}

int CPacketProc::DO_LOGIN_CONNECTINFO(CClient* pTarget, CPacket& pReqPacket)
{
	st_STC_ConnectInfo res;
	pReqPacket >> res;

	printf("나의 ID : %d\n", res.info.ID);

	pTarget->SetID(res.info.ID);
    st_CTS_Temp001 req{};
    pTarget->SendPacket(req);
	CAoiTestRecorder::Get().SetLocalPlayerID(res.info.ID);

	CPacket render;
	render << res.info.ID;
	g_renderQueue.Enqueue(PROC_MSG(ERENDER_SET_LOCAL_PLAYER_ID, render));
	return 0;
}


int CPacketProc::DO_GAME_MOVESTART(CClient* pTarget, CPacket& pReqPacket)
{
	st_STC_MoveStart res;
	pReqPacket >> res;
	CAoiTestRecorder::Get().RecordLocalMoveStartResponse(res.ret, res.pos);
	printf("서버 이동 시작 패킷 수신 %d\n", res.ret);
	return 0;
}

int CPacketProc::DO_GAME_MOVESTOP(CClient* pTarget, CPacket& pReqPacket)
{
	st_STC_MoveStop res;
	pReqPacket >> res;
	CAoiTestRecorder::Get().RecordMoveStopResponse(res.ID, res.ret, res.pos);

	if (res.ret != 0)
	{
		printf("서버 이동 중지 실패 ret : %d 서버 좌표 (%.2f, %.2f)\n", res.ret, res.pos.X, res.pos.Z);
	}
	else
	{
		printf("서버 이동 중지 ID : %d Pos : (%.2f, %.2f, %.2f)\n", res.ID, res.pos.X, res.pos.Y, res.pos.Z);
	}
	
	CPacket logic;
	int logictype = 0;
	if (res.ID == pTarget->GetID())
	{
		logic << (int)ELOGIC_MSG::ELOGIC_MOVE_STOP;
		logictype = 1;
	}
	else
	{
		logic << (int)ELOGIC_MSG::ELOGIC_MOVE_STOP_OTHER_PLAYER;
		logictype = 2;

	}
	logic << res.ID << res.pos;
	pTarget->PushLogicPacket(PROC_MSG(logictype, logic));
	
	EnqueueEntity(res.ID, res.pos.X, res.pos.Z);

	return 0;
}

int CPacketProc::DO_GAME_CHANGEINGZONE(CClient* pTarget, CPacket& pReqPacket)
{
	st_STC_ChangeingZone res;
	pReqPacket >> res;

	int ret = res.ret;
	int type = res.type;
	
	printf("ret : %d, type : %d\n", ret, type);
	return 0;
}

int CPacketProc::DO_GAME_TELEPORT(CClient* pTarget, CPacket& pReqPacket)
{
	st_STC_Teleport res;

	pReqPacket >> res;

	printf("[Teleport] ret : %d\n", res.ret);

	if (res.ret == 0)
	{
		printf("Teleport 완료 이동 좌표 : (%.2f, %.2f)\n", res.pos.X, res.pos.Z);

		CPacket logic;
		logic << (int)ELOGIC_MSG::ELOGIC_TELEPORT << res.pos.X << res.pos.Z;
		pTarget->PushLogicPacket(PROC_MSG(1, logic));

		CPacket render;
		render << res.pos.X << res.pos.Z;
		g_renderQueue.Enqueue(PROC_MSG(ERENDER_LOCAL_PLAYER_POS, render));

		CPacket clear;
		g_renderQueue.Enqueue(PROC_MSG(ERENDER_CLEAR_ENTITIES, clear));
		pTarget->NotifyTeleportCompleted();
	}

	return 0;
}

int CPacketProc::DO_GAME_AOI_IN_PLAYER(CClient* pTarget, CPacket& pReqPacket)
{
	st_STC_AoiInPlayer res;

	pReqPacket >> res;
	CAoiTestRecorder::Get().RecordAoiIn(res.info, false);
	
	if (pTarget->GetID() == res.info.ID)
	{
		printf("자신의 ID 를 받음\n");
		return 0;
	}

	CPacket logic;
	logic << (int)ELOGIC_MSG::ELOGIC_CREATE_OTHER_PLAYER;
	logic << res.info;
	
	pTarget->PushLogicPacket({ 2 , logic });
	
	EnqueueEntity(res.info.ID, res.info.pos.X, res.info.pos.Z);
	
	return 0;
}

int CPacketProc::DO_GAME_AOI_IN_PLAYERS(CClient* pTarget, CPacket& pReqPacket)
{
	st_STC_AoiInPlayers res;
	pReqPacket >> res;
	
	for (int i = 0; i < res.Loop1; ++i)
	{
		CAoiTestRecorder::Get().RecordAoiIn(res.info[i], true);
		if (pTarget->GetID() == res.info[i].ID)
		{
			printf("자신의 ID 를 받음\n");
			continue;
		}

		CPacket logic;
		logic << (int)ELOGIC_MSG::ELOGIC_CREATE_OTHER_PLAYER;
		logic << res.info[i];

		pTarget->PushLogicPacket({ 2 , logic });

		EnqueueEntity(res.info[i].ID, res.info[i].pos.X, res.info[i].pos.Z);

		printf("AOI 범위 안 ID : %d, Pos : (%.2f, %.2f)\n", res.info[i].ID, res.info[i].pos.X, res.info[i].pos.Z);
	}
	return 0;
}

int CPacketProc::DO_GAME_AOI_OUT_PLAYER(CClient* pTarget, CPacket& pReqPacket)
{
	st_STC_AoiOutPlayer res;
	pReqPacket >> res;
	CAoiTestRecorder::Get().RecordAoiOut(res.ID, false);
	
	CPacket logic;
	logic << (int)ELOGIC_MSG::ELOGIC_REMOVE_OTHER_PLAYER;
	logic << res.ID;

	pTarget->PushLogicPacket({ 2 , logic });

	CPacket render;
	render << res.ID;
	g_renderQueue.Enqueue(PROC_MSG(ERENDER_REMOVE_ENTITY, render));
	printf("AOI 범위 밖 ID : %d\n", res.ID);
	return 0;
}

int CPacketProc::DO_GAME_AOI_OUT_PLAYERS(CClient* pTarget, CPacket& pReqPacket)
{
	st_STC_AoiOutPlayers res;
	pReqPacket >> res;

	for (int i = 0; i < res.Loop1; ++i)
	{
		CAoiTestRecorder::Get().RecordAoiOut(res.info[i].ID, true);
		if (pTarget->GetID() == res.info[i].ID)
		{
			printf("자신의 ID 를 받음\n");
			continue;
		}

		CPacket logic;
		logic << (int)ELOGIC_MSG::ELOGIC_REMOVE_OTHER_PLAYER;
		logic << res.info[i].ID;

		pTarget->PushLogicPacket({ 2 , logic });

		CPacket render;
		render << res.info[i].ID;
		g_renderQueue.Enqueue(PROC_MSG(ERENDER_REMOVE_ENTITY, render));
		printf("AOI 범위 밖 ID : %d\n", res.info[i].ID);
	}
	return 0;
}

int CPacketProc::DO_GAME_OTHERMOVESTART(CClient* pTarget, CPacket& pReqPacket)
{
	st_STC_OtherMoveStart res;
	pReqPacket >> res;
	CAoiTestRecorder::Get().RecordOtherMoveStart(res.ID, res.pos, res.dir);

	if (pTarget->GetID() == res.ID)
	{
		printf("이동 시작 잘못된 아이디 나의 아이디 를 받음\n");
		return 0;
	}

	CPacket logic;
	logic << (int)ELOGIC_MSG::ELOGIC_MOVE_START_OTHER_PLAYER;
	logic << res.ID << res.pos << res.dir;

	pTarget->PushLogicPacket({ 2, logic });

	return 0;
}

int CPacketProc::DO_GAME_AOI_IN_PLAYERS_MOVE(CClient* pTarget, CPacket& pReqPacket)
{
	st_STC_AoiInPlayerMoves res;
	pReqPacket >> res;
	for (int i = 0; i < res.Loop1; ++i)
	{
		CAoiTestRecorder::Get().RecordOtherMoveStart(res.move[i].ID, res.move[i].pos, res.move[i].dir);
		if (pTarget->GetID() == res.move[i].ID)
		{
			printf("이동 시작 잘못된 아이디 나의 아이디 를 받음\n");
			continue;
		}
		CPacket logic;
		logic << (int)ELOGIC_MSG::ELOGIC_MOVE_START_OTHER_PLAYER;
		logic << res.move[i].ID << res.move[i].pos << res.move[i].dir;
		pTarget->PushLogicPacket({ 2, logic });
	}
	return 0;
}

int CPacketProc::DO_LOGIN_AUTHCODE(CClient* pTarget, CPacket& pReqPacket)
{
	return 0;
}

int CPacketProc::DO_LOGIN_TEMP_001(CClient* pTarget, CPacket&)
{
    st_CTS_Temp002 req{};
    pTarget->SendPacket(req);
    return 0;
}

int CPacketProc::DO_LOGIN_TEMP_002(CClient*, CPacket&)
{
    return 0;
}

int CPacketProc::DO_LOGIN_COMPLETE_LOGIN(CClient* pTarget, CPacket&)
{
    st_CTS_SpawnZone req{};
    req.channel = 0;
    req.zone = 1;
    pTarget->SendPacket(req);
    return 0;
}

int CPacketProc::DO_LOGIN_SPAWN_ZONE(CClient*, CPacket& packet)
{
	st_STC_SpawnZone res;
	packet >> res;
	printf("SpawnZone Complete\n");
    return 0;
}
