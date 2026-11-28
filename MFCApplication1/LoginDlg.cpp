#include "pch.h"
#include "framework.h"
#include "MFCApplication1.h"
#include "LoginDlg.h"
#include "afxdialogex.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
    std::string ToStd(const CString& str)
    {
        const std::wstring wide(str.GetString());
        if (wide.empty()) return {};

        const int size = ::WideCharToMultiByte(CP_UTF8, 0,
            wide.data(), static_cast<int>(wide.size()),
            nullptr, 0, nullptr, nullptr);
        std::string result(static_cast<size_t>(size), '\0');
        ::WideCharToMultiByte(CP_UTF8, 0,
            wide.data(), static_cast<int>(wide.size()),
            result.data(), size, nullptr, nullptr);
        return result;
    }

    CString ToCString(const std::string& str)
    {
        if (str.empty()) return CString();

        const int size = ::MultiByteToWideChar(CP_UTF8, 0,
            str.c_str(), static_cast<int>(str.size()),
            nullptr, 0);
        std::wstring wide(static_cast<size_t>(size), L'\0');
        ::MultiByteToWideChar(CP_UTF8, 0,
            str.c_str(), static_cast<int>(str.size()),
            wide.data(), size);
        return CString(wide.c_str());
    }
}

CLoginDlg::CLoginDlg(const std::string& dbPath, CWnd* pParent)
    : CDialog(IDD_LOGIN_DIALOG, pParent)
    , m_strLogin(_T(""))
    , m_strPassword(_T(""))
    , m_strHint(_T(""))
    , m_strUserName(_T(""))
    , m_dbPath(dbPath)
{
}

void CLoginDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Text(pDX, IDC_EDIT_LOGIN_USER, m_strLogin);
    DDX_Text(pDX, IDC_EDIT_LOGIN_PASS, m_strPassword);
    DDX_Text(pDX, IDC_STATIC_LOGIN_HINT, m_strHint);
}

BEGIN_MESSAGE_MAP(CLoginDlg, CDialog)
END_MESSAGE_MAP()

BOOL CLoginDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    if (m_dbPath.empty())
        m_strHint = _T("БД CAESARCIPHERDB.FDB не найдена.");
    else
    {
        std::string error;
        if (!m_db.Connect(m_dbPath, error))
            m_strHint = ToCString("БД не подключена: " + error);
        else
            m_strHint = _T("Введите логин и пароль. БД подключена.");
    }

    UpdateData(FALSE);
    return TRUE;
}

void CLoginDlg::OnOK()
{
    UpdateData(TRUE);

    if (m_strLogin.IsEmpty() || m_strPassword.IsEmpty())
    {
        m_strHint = _T("Заполните логин и пароль.");
        UpdateData(FALSE);
        return;
    }

    if (!m_db.IsConnected())
    {
        std::string error;
        if (!m_db.Connect(m_dbPath, error))
        {
            m_strHint = ToCString("БД не подключена: " + error);
            UpdateData(FALSE);
            return;
        }
    }

    int userId = 0;
    std::string error;
    if (!m_db.Authenticate(ToStd(m_strLogin), ToStd(m_strPassword),
                           userId, error) || userId <= 0)
    {
        m_strHint = _T("Неверный логин или пароль.");
        UpdateData(FALSE);
        return;
    }

    m_nUserId = userId;
    m_strUserName = m_strLogin;
    CDialog::OnOK();
}
