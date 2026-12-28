#include "CMFCThread.h"
#include <vector>

#include "AoiTestRecorder.h"

#include "Stub/GameClient.StructDef.g.h"
#include "Stub/ChatClient.StructDef.g.h"

#include "./NetWork/CBaseSelectNet.h"
#include "CClient.h"
#include <queue>

namespace
{
    constexpr int kWindowWidth = 500;
    constexpr int kWindowHeight = 500;

    constexpr UINT ID_LOG_EDIT = 1001;
    constexpr UINT ID_INPUT_EDIT = 1002;
    constexpr UINT WM_APP_CHAT = WM_APP + 2;

    HWND g_hMFCWindow = nullptr;
    std::mutex g_chatMutex;
    std::queue<std::string> g_chatQueue;

    class CCheatWindow final : public CFrameWnd
    {
    public:
        BOOL CreateCheatWindow()
        {
            return Create(
                nullptr,
                _T("CMFC Cheat Console"),
                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                CRect(450, 100, 450 + kWindowWidth, 100 + kWindowHeight)
            );
        }

    protected:
        afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct)
        {
            if (CFrameWnd::OnCreate(lpCreateStruct) == -1)
                return -1;

            CRect rc;
            GetClientRect(&rc);

            const int splitY = (rc.Height() * 9) / 10;

            m_log.Create(
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
                CRect(0, 0, rc.Width(), splitY),
                this,
                ID_LOG_EDIT
            );

            m_input.Create(
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                CRect(0, splitY, rc.Width(), rc.Height()),
                this,
                ID_INPUT_EDIT
            );

            m_log.SetWindowText(_T("[INFO] Type a message or /command.\r\n"));

            PostMessage(WM_APP + 1);

            std::lock_guard<std::mutex> lock(g_chatMutex);
            g_hMFCWindow = GetSafeHwnd();
            return 0;
        }

        afx_msg void OnSize(UINT nType, int cx, int cy)
        {
            CFrameWnd::OnSize(nType, cx, cy);

            if (!::IsWindow(m_log.GetSafeHwnd()) || !::IsWindow(m_input.GetSafeHwnd()))
                return;

            const int splitY = (cy * 9) / 10;

            m_log.MoveWindow(0, 0, cx, splitY);
            m_input.MoveWindow(0, splitY, cx, cy - splitY);
        }

        afx_msg void OnDestroy()
        {
            CFrameWnd::OnDestroy();
            PostQuitMessage(0);
        }

        afx_msg LRESULT OnSetInitialFocus(WPARAM, LPARAM)
        {
            if (::IsWindow(m_input.GetSafeHwnd()))
                m_input.SetFocus();

            return 0;
        }

        afx_msg LRESULT OnChatMessage(WPARAM, LPARAM)
        {
            std::queue<std::string> messages;

            {
                std::lock_guard<std::mutex> lock(g_chatMutex);
                messages.swap(g_chatQueue);
            }

            while (!messages.empty())
            {
                const auto& msg = messages.front();

                CA2W converted(msg.c_str(), CP_UTF8);

                CString text;
                text.Format(_T("[CHAT] %s\r\n"), (LPCWSTR)converted);

                AppendLog(text);
                messages.pop();
            }

            return 0;
        }

        void OnEnSetFocusCommand()
        {
            g_isTextInputFocused.exchange(true);
        }

        void OnEnKillFocusCommand()
        {
            g_isTextInputFocused.exchange(false);
		}

        BOOL PreTranslateMessage(MSG* pMsg) override
        {
            if (::GetFocus() == m_input.GetSafeHwnd())
            {
                if (pMsg->message == WM_KEYDOWN &&
                    pMsg->wParam == VK_RETURN)
                {
                    CString input;
                    m_input.GetWindowText(input);
                    input.Trim();

                    if (input.IsEmpty())
                        return TRUE;

                    if (input[0] == _T('/'))
                    {
                        AppendLog(_T("[CHEAT] ") + input + _T("\r\n"));
                        PostCheatCommand(input.Mid(1));
                    }
                    else if (!PostChatCommand(input))
                    {
                        AppendLog(_T("[INFO] Chat message is too long.\r\n"));
                        return TRUE;
                    }

                    m_input.SetWindowText(_T(""));
                    return TRUE;
                }

            }
            else
            {
                if (pMsg->message == WM_KEYDOWN &&
                    pMsg->wParam == VK_F1)
                {
					wprintf(L"F1 pressed, setting focus to input\r\n");

                    return TRUE;
				}
            }
            return CFrameWnd::PreTranslateMessage(pMsg);
        }

        DECLARE_MESSAGE_MAP()

    private:
        void AppendLog(const CString& text)
        {
            const int length = m_log.GetWindowTextLength();
            m_log.SetSel(length, length);
            m_log.ReplaceSel(text);
        }

        CEdit m_log;
        CEdit m_input;
    };

    BEGIN_MESSAGE_MAP(CCheatWindow, CFrameWnd)
        ON_WM_CREATE()
        ON_WM_SIZE()
        ON_WM_DESTROY()
        ON_MESSAGE(WM_APP + 1, &CCheatWindow::OnSetInitialFocus)
        ON_MESSAGE(WM_APP_CHAT, &CCheatWindow::OnChatMessage)
        ON_EN_SETFOCUS(ID_INPUT_EDIT, &CCheatWindow::OnEnSetFocusCommand)
		ON_EN_KILLFOCUS(ID_INPUT_EDIT, &CCheatWindow::OnEnKillFocusCommand)
    END_MESSAGE_MAP()


    class CCheatThread final : public CWinThread
    {
        DECLARE_DYNCREATE(CCheatThread)

    public:
        BOOL InitInstance() override
        {
            CCheatWindow* pWnd = new CCheatWindow();

            if (!pWnd->CreateCheatWindow())
            {
                delete pWnd;
                return FALSE;
            }

            m_pMainWnd = pWnd;

            pWnd->ShowWindow(SW_SHOW);
            pWnd->UpdateWindow();

            return TRUE;
        }
    };

    IMPLEMENT_DYNCREATE(CCheatThread, CWinThread)
}

CWinThread* StartMFCThread()
{
    CWinThread* pThread = AfxBeginThread(
        RUNTIME_CLASS(CCheatThread),
        THREAD_PRIORITY_NORMAL,
        0,
        CREATE_SUSPENDED
    );

    if (!pThread)
        return nullptr;

    pThread->m_bAutoDelete = FALSE;
    pThread->ResumeThread();

    return pThread;
}

void PostCheatCommand(const CString& cmd)
{
    std::vector<CString> tokens;
    int offset = 0;
    while (offset >= 0)
    {
        CString token = cmd.Tokenize(_T(" \t"), offset);
        if (!token.IsEmpty())
            tokens.push_back(token);
    }

    if (tokens.empty())
		return;

    const CString& command = tokens[0];
    if (command.CompareNoCase(_T("godmode")) == 0)
    {
		CT2A convert(command);
		const char* cmdStr = convert.m_psz;
    }
    else if (command.CompareNoCase(_T("teleport")) == 0)
    {
		if (tokens.size() < 3)
            return;
		int x = 0, y = 0;
		x = _ttoi(tokens[1]);
		y = _ttoi(tokens[2]);

        st_CTS_Teleport req;
        req.pos = {static_cast<float>(x), 0.0f, static_cast<float>(y)};

		CAoiTestRecorder::Get().BeginLocalTeleport(req.pos);
		g_SelectNet.GetMainSocket()->SendPacket(req);
    }
    else if (command.CompareNoCase(_T("enterzone")) == 0)
    {
        st_CTS_ChangeZone req;

        if (tokens.size() < 3)
            return;

		int channel = _ttoi(tokens[1]);
        int zoneid = _ttoi(tokens[2]);
        req.channel = channel;
		req.zone = zoneid;

		g_SelectNet.GetMainSocket()->SendPacket(req);
    }
    else if (command.CompareNoCase(_T("lock")) == 0)
    {
        g_SelectNet.GetMainSocket()->LockKey();
    }
    else if (command.CompareNoCase(_T("unlock")) == 0)
    {
        g_SelectNet.GetMainSocket()->UnLockKey();
    }
    else if (command.CompareNoCase(_T("aoitest")) == 0)
    {
        if (tokens.size() >= 2 && tokens[1].CompareNoCase(_T("save")) == 0)
        {
            CAoiTestRecorder::Get().SaveSnapshot();
        }
        else
        {
            const std::wstring path = CAoiTestRecorder::Get().GetReportPath();
            wprintf(L"[AOI TEST] Usage: /aoitest save\n");
            wprintf(L"[AOI TEST] Result file: %ls\n", path.c_str());
        }
    }
}

bool PostChatCommand(const CString& message)
{
    CW2A utf8(message.GetString(), CP_UTF8);
    Rpc::ChatClient::st_CTS_NORMAL request{};
    request.msg.comment = utf8;

    CPacket packet;
    const size_t length = request.msg.comment.size();
    if (sizeof(st_Header) + sizeof(request.msg.length) + length > packet.GetBufferSize())
        return false;

    request.msg.length = static_cast<__int16>(length);
    packet << request;
    g_SelectNet.GetMainSocket()->ChatSendPacket(&packet);
    return true;
}

void PostChatMessage(const std::string& msg)
{
    std::lock_guard<std::mutex> lock(g_chatMutex);

    if (g_hMFCWindow == nullptr)
        return;

    g_chatQueue.push(msg);

    ::PostMessage(g_hMFCWindow, WM_APP_CHAT, 0, 0);
}
