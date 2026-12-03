#include "GameClient.PacketEnumDef.g.h"
#include "GameClient.GameServerToClientStub.g.h"

namespace Rpc::GameClient
{

template<typename Object, typename Packet>
void GameServerToClientStub<Object,Packet>::InitRegisterFuncPointer()
{
	m_mapGAMEProc[GAME::LOOPBACK] = std::bind(&GameServerToClientStub::DO_GAME_LOOPBACK, this, std::placeholders::_1, std::placeholders::_2);
	m_mapGAMEProc[GAME::CHANGEZONE] = std::bind(&GameServerToClientStub::DO_GAME_CHANGEZONE, this, std::placeholders::_1, std::placeholders::_2);
	m_mapGAMEProc[GAME::AOI_IN_PLAYER] = std::bind(&GameServerToClientStub::DO_GAME_AOI_IN_PLAYER, this, std::placeholders::_1, std::placeholders::_2);
	m_mapGAMEProc[GAME::AOI_IN_PLAYERS] = std::bind(&GameServerToClientStub::DO_GAME_AOI_IN_PLAYERS, this, std::placeholders::_1, std::placeholders::_2);
	m_mapGAMEProc[GAME::AOI_OUT_PLAYER] = std::bind(&GameServerToClientStub::DO_GAME_AOI_OUT_PLAYER, this, std::placeholders::_1, std::placeholders::_2);
	m_mapGAMEProc[GAME::AOI_OUT_PLAYERS] = std::bind(&GameServerToClientStub::DO_GAME_AOI_OUT_PLAYERS, this, std::placeholders::_1, std::placeholders::_2);
	m_mapGAMEProc[GAME::MOVESTART] = std::bind(&GameServerToClientStub::DO_GAME_MOVESTART, this, std::placeholders::_1, std::placeholders::_2);
	m_mapGAMEProc[GAME::MOVESTOP] = std::bind(&GameServerToClientStub::DO_GAME_MOVESTOP, this, std::placeholders::_1, std::placeholders::_2);
	m_mapGAMEProc[GAME::CHANGEINGZONE] = std::bind(&GameServerToClientStub::DO_GAME_CHANGEINGZONE, this, std::placeholders::_1, std::placeholders::_2);
	m_mapGAMEProc[GAME::TELEPORT] = std::bind(&GameServerToClientStub::DO_GAME_TELEPORT, this, std::placeholders::_1, std::placeholders::_2);
	m_mapGAMEProc[GAME::OTHERMOVESTART] = std::bind(&GameServerToClientStub::DO_GAME_OTHERMOVESTART, this, std::placeholders::_1, std::placeholders::_2);
	m_mapGAMEProc[GAME::AOI_IN_PLAYERS_MOVE] = std::bind(&GameServerToClientStub::DO_GAME_AOI_IN_PLAYERS_MOVE, this, std::placeholders::_1, std::placeholders::_2);
	m_mapLOGINProc[LOGIN::AUTHCODE] = std::bind(&GameServerToClientStub::DO_LOGIN_AUTHCODE, this, std::placeholders::_1, std::placeholders::_2);
	m_mapLOGINProc[LOGIN::CONNECTINFO] = std::bind(&GameServerToClientStub::DO_LOGIN_CONNECTINFO, this, std::placeholders::_1, std::placeholders::_2);
	m_mapLOGINProc[LOGIN::TEMP_001] = std::bind(&GameServerToClientStub::DO_LOGIN_TEMP_001, this, std::placeholders::_1, std::placeholders::_2);
	m_mapLOGINProc[LOGIN::TEMP_002] = std::bind(&GameServerToClientStub::DO_LOGIN_TEMP_002, this, std::placeholders::_1, std::placeholders::_2);
	m_mapLOGINProc[LOGIN::COMPLETE_LOGIN] = std::bind(&GameServerToClientStub::DO_LOGIN_COMPLETE_LOGIN, this, std::placeholders::_1, std::placeholders::_2);
	m_mapLOGINProc[LOGIN::SPAWN_ZONE] = std::bind(&GameServerToClientStub::DO_LOGIN_SPAWN_ZONE, this, std::placeholders::_1, std::placeholders::_2);
}
template<typename Object, typename Packet>
void GameServerToClientStub<Object,Packet>::DO_GAME_Proc(int type, Object* pTarget, Packet& cPacket)
{
	int ret = 0;
	if(m_mapGAMEProc.find(type) == m_mapGAMEProc.end())
	{
		ret = DO_ERROR_PACKET(pTarget, cPacket);
		return;
	}
	ret = m_mapGAMEProc[type](pTarget, cPacket);
	if(ret != 0)		DO_ERROR_RESULT(pTarget, ret, type);
}
template<typename Object, typename Packet>
void GameServerToClientStub<Object,Packet>::DO_LOGIN_Proc(int type, Object* pTarget, Packet& cPacket)
{
	int ret = 0;
	if(m_mapLOGINProc.find(type) == m_mapLOGINProc.end())
	{
		ret = DO_ERROR_PACKET(pTarget, cPacket);
		return;
	}
	ret = m_mapLOGINProc[type](pTarget, cPacket);
	if(ret != 0)		DO_ERROR_RESULT(pTarget, ret, type);
}
template<typename Object, typename Packet>
void GameServerToClientStub<Object,Packet>::DO_OBSERVER_Proc(int type, Object* pTarget, Packet& cPacket)
{
	int ret = 0;
	if(m_mapOBSERVERProc.find(type) == m_mapOBSERVERProc.end())
	{
		ret = DO_ERROR_PACKET(pTarget, cPacket);
		return;
	}
	ret = m_mapOBSERVERProc[type](pTarget, cPacket);
	if(ret != 0)		DO_ERROR_RESULT(pTarget, ret, type);
}

} // namespace Rpc::GameClient
