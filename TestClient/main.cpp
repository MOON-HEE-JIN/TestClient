#include <afxwin.h>

#include <process.h>
#include <chrono>
#include <cstdio>
#include <string>
#include <cstdlib>

#include "CWinAPIThread.h"
#include "CMFCThread.h"
#include "NetWork/CBaseSelectNet.h"
#include "CWinAPIThread.h"
#include "AoiTestRecorder.h"
#include "CClient.h"
#include "CUtill/CUtill.h"
#include <timeapi.h>
#pragma comment(lib, "winmm.lib")
CWinApp theApp;
HANDLE g_hStopEvent;
#define FIXED_DELTA 0.01667f  
#define MAX_FRAME_LOOP_COUNT 5
unsigned __stdcall LogicThread(void*)
{
    timeBeginPeriod(1);
    double lasttime = CUtil::GetQPCNowTime();
	double accumulatedtime = 0.0f;
    while (true)
    {
        //1000 Frames 1초당 1000 처리
        DWORD ret = WaitForSingleObject(g_hStopEvent, 1);

        // 종료 이벤트
        if (ret == WAIT_OBJECT_0)
            break;

        // 지연 시간 누적
        double nowtime = CUtil::GetQPCNowTime();
        double frame = nowtime - lasttime;
        lasttime = nowtime;

        accumulatedtime += frame;

        int nLoop = 0;
        while (accumulatedtime >= FIXED_DELTA && nLoop < MAX_FRAME_LOOP_COUNT)
        {
            g_SelectNet.GetMainSocket()->Update(0);
            accumulatedtime -= FIXED_DELTA;
            nLoop++;
        }

        // 너무 많은 frame 이 쌓인다면 쌓인 frame 처리하느라 더 지연 최대 frame 만큼만 돌리기
        if (nLoop == MAX_FRAME_LOOP_COUNT)
        {
            accumulatedtime = 0.0f;
        }
    }
    timeEndPeriod(1);
    return 0;
}


int wmain(int argc, wchar_t* argv[])
{
    /*
    * 생성 된 Thread 목록
	* WinAPIThread : WinAPI로 렌더링을 담당하는 Thread
    * MFCThread : MFC 기반의 UI 처리를 담당하는 Thread
    * LogicThread : 게임 로직 처리를 담당하는 Thread
    * NetworkThread : 네트워크 처리를 담당하는 Thread
    */
    
    bool autoAoiTest = false;
    int autoClientIndex = -1;
    double autoStartDelaySeconds = 0.0;
    if (argc >= 4 && _wcsicmp(argv[1], L"--aoi-auto") == 0)
    {
        autoAoiTest = true;
        autoClientIndex = _wtoi(argv[2]);
        autoStartDelaySeconds = static_cast<double>(_wtoi(argv[3])) / 1000.0;
    }

    HINSTANCE hInst = ::GetModuleHandle(nullptr);

    if (!AfxWinInit(hInst, nullptr, ::GetCommandLine(), SW_SHOW))
        return 1;

    CAoiTestRecorder::Get().Initialize(autoClientIndex);
    SetWinApiAutoTestMode(autoAoiTest);

    unsigned int winApiThreadId = 0;

    CClient client;

    if (autoAoiTest)
    {
        CString id, password;
        if (!id.GetEnvironmentVariable(L"LOGIN_ACCOUNT") || id.IsEmpty() ||
            !password.GetEnvironmentVariable(L"LOGIN_PASSWORD") || password.IsEmpty())
        {
            std::fprintf(stderr, "--aoi-auto requires LOGIN_ACCOUNT and LOGIN_PASSWORD.\n");
            return 1;
        }
        if (!client.Login(std::string(CW2A(id, CP_UTF8)), std::string(CW2A(password, CP_UTF8))))
        {
            std::fprintf(stderr, "Failed to login to the login server.\n");
            return 1;
        }
    }
    else
    {
        const INT_PTR result = ShowLoginDialog(client);
        if (result != IDOK)
            return result == IDCANCEL ? 0 : 1;
    }
    std::fprintf(stderr, "LoginServer unique ID = %lld\n", client.GetUniqueID());

    g_SelectNet.StartServer(&g_SelectNet, &client);

    HANDLE hWinApiThread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, CWinAPIThread, nullptr, 0, &winApiThreadId));
    
    CWinThread* pMfcThread = autoAoiTest ? nullptr : StartMFCThread();

    if (!hWinApiThread || (!autoAoiTest && !pMfcThread))
    {
        if (hWinApiThread)
            CloseHandle(hWinApiThread);

        if (pMfcThread)
            delete pMfcThread;

        return 1;
    }

    CAoiTestRecorder::Get().SetLocalPosition(client.GetPos());
    if (autoAoiTest)
        client.EnableAutoAoiTest(autoClientIndex, autoStartDelaySeconds);
    int ret = client.Connect("127.0.0.1", 7799);
	if (ret != 0)
	{
		std::fprintf(stderr, "Failed to connect to the game server. Error code: %d\n", ret);
		//exit(1);
	}
    ret = client.ChatConnect("127.0.0.1", 4499);
	if (ret != 0)
	{
		std::fprintf(stderr, "Failed to connect to the chat server. Error code: %d\n", ret);
		//exit(1);
	}
	
    g_hStopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
	HANDLE hLogicThread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, LogicThread, nullptr, 0, nullptr));

    {
		// Worker Thread 가 시작되기 전에 로그인 패킷을 보내기 위해 잠시 대기
		Sleep(777);

        //Auth
        st_CTS_ChatAuth creq;
        creq.ID.comment = client.GetAccountId();
        creq.ID.length = creq.ID.comment.length();
        creq.Password.comment = client.GetAccountPassword();
        creq.Password.length = creq.Password.comment.length();
        creq.token = client.GetUniqueID();

        client.ChatSendPacket(creq);
    }

    if (autoAoiTest)
    {
        WaitForSingleObject(hWinApiThread, INFINITE);
    }
    else
    {
        HANDLE handles[2] =
        {
            hWinApiThread,
            pMfcThread->m_hThread
        };
        WaitForMultipleObjects(2, handles, TRUE, INFINITE);
    }
	g_SelectNet.ServerShutDown();
	g_SelectNet.WaitStopServer();
	SetEvent(g_hStopEvent);
    WaitForSingleObject(hLogicThread, INFINITE);

    CloseHandle(hLogicThread);
    CloseHandle(g_hStopEvent);
    CloseHandle(hWinApiThread);

    if (pMfcThread != nullptr)
        delete pMfcThread;

    CAoiTestRecorder::Get().Finalize();

    return 0;
}
