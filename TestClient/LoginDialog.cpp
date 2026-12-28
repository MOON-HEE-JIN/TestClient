#include <afxwin.h>
#include <thread>
#include <system_error>
#include "CMFCThread.h"
#include "CClient.h"
#include "LoginResource.h"

namespace
{
    constexpr UINT WM_LOGIN_RESULT = WM_APP + 3;

    class CLoginDialog final : public CDialog
    {
    public:
        explicit CLoginDialog(CClient& client) : CDialog(IDD_LOGIN), m_client(client) {}

    protected:
        void OnOK() override
        {
            if (m_worker.joinable())
                return;

            CString id, password;
            GetDlgItemText(IDC_ACCOUNT, id);
            GetDlgItemText(IDC_PASSWORD, password);
            if (id.IsEmpty() || password.IsEmpty())
            {
                SetDlgItemText(IDC_LOGIN_STATUS, L"Enter your ID and password.");
                GetDlgItem(id.IsEmpty() ? IDC_ACCOUNT : IDC_PASSWORD)->SetFocus();
                return;
            }

            SetFocus();
            SetBusy(true);
            SetDlgItemText(IDC_LOGIN_STATUS, L"Signing in...");
            try
            {
                m_worker = std::jthread([client = &m_client, hwnd = GetSafeHwnd(),
                    account = std::string(CW2A(id, CP_UTF8)),
                    secret = std::string(CW2A(password, CP_UTF8))](std::stop_token stop)
                {
                    bool success = false;
                    try
                    {
                        success = client->Login(account, secret, stop);
                    }
                    catch (const std::exception&) {}
                    ::PostMessage(hwnd, WM_LOGIN_RESULT, success, 0);
                });
            }
            catch (const std::system_error&)
            {
                SetBusy(false);
                SetDlgItemText(IDC_LOGIN_STATUS, L"Could not start login. Try again.");
                GetDlgItem(IDC_ACCOUNT)->SetFocus();
            }
        }

        void OnCancel() override
        {
            if (m_worker.joinable())
            {
                m_worker.request_stop();
                SetDlgItemText(IDC_LOGIN_STATUS, L"Cancelling...");
                return;
            }
            CDialog::OnCancel();
        }

        afx_msg LRESULT OnLoginResult(WPARAM success, LPARAM)
        {
            m_worker.join();
            if (m_worker.get_stop_token().stop_requested())
                EndDialog(IDCANCEL);
            else if (success)
                EndDialog(IDOK);
            else
            {
                SetBusy(false);
                SetDlgItemText(IDC_LOGIN_STATUS, L"Login failed. Check your account or server.");
                SetDlgItemText(IDC_PASSWORD, L"");
                GetDlgItem(IDC_PASSWORD)->SetFocus();
            }
            return 0;
        }

        DECLARE_MESSAGE_MAP()

    private:
        void SetBusy(bool busy)
        {
            GetDlgItem(IDC_ACCOUNT)->EnableWindow(!busy);
            GetDlgItem(IDC_PASSWORD)->EnableWindow(!busy);
            GetDlgItem(IDOK)->EnableWindow(!busy);
        }

        CClient& m_client;
        std::jthread m_worker;
    };

    BEGIN_MESSAGE_MAP(CLoginDialog, CDialog)
        ON_MESSAGE(WM_LOGIN_RESULT, &CLoginDialog::OnLoginResult)
    END_MESSAGE_MAP()
}

INT_PTR ShowLoginDialog(CClient& client)
{
    return CLoginDialog(client).DoModal();
}
