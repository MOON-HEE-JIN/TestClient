#pragma once

#include <afxwin.h>
#include <string>

class CClient;
INT_PTR ShowLoginDialog(CClient& client);
CWinThread* StartMFCThread();

void PostCheatCommand(const CString& cmd);
bool PostChatCommand(const CString& message);
void PostChatMessage(const std::string& msg);
