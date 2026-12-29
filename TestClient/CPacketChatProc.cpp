#include "CPacketChatProc.h"

#include "CClient.h"
#include "CUtill//CPacket.h"

#include "Stub/ChatClient.StructDef.g.h"
#include "CMFCThread.h"

template<typename T>
void DeserializeChatPayload(T& value, CPacket& packet)
{
    int ret = Rpc::ChatClient::UnSerialization(packet.GetReadBuffPtr(), value);
}

int CPacketChatProc::DO_CHAT_GROUP(CClient* pTarget, CPacket& pReqPacket)
{
    return 0;
}

int CPacketChatProc::DO_CHAT_NORMAL(CClient* pTarget, CPacket& pReqPacket)
{
    st_STC_NORMAL res;
    DeserializeChatPayload(res, pReqPacket);

    PostChatMessage(res.msg.comment);
    
    return 0;
}

int CPacketChatProc::DO_CHAT_WHISPER(CClient* pTarget, CPacket& pReqPacket)
{
    return 0;
}

int CPacketChatProc::DO_ERROR_PACKET(CClient* pTarget, CPacket& pReqPacket)
{
    return 0;
}

int CPacketChatProc::DO_ERROR_RESULT(CClient* pTarget, int ret, int type)
{
    return 0;
}

int CPacketChatProc::DO_CHAT_CHATAUTH(CClient* pTarget, CPacket& pReqPacket)
{
    st_STC_ChatAuth res;
    pReqPacket >> res;

    if (res.ret != 0)
        printf("Chat Auth Error\n");

    return 0;
}
