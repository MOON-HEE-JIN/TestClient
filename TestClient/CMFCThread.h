#pragma once

#include <afxwin.h>
#include <string>

CWinThread* StartMFCThread();

void PostCheatCommand(const CString& cmd);
void PostChatMessage(const std::string& msg);
