#pragma once

#include "DatabaseManager.h"

#include <string>

// Окно авторизации: проверяет логин и SHA-256-хэш пароля через DatabaseManager.
class CLoginDlg : public CDialog
{
public:
    CLoginDlg(const std::string& dbPath, CWnd* pParent = nullptr);

    enum { IDD = IDD_LOGIN_DIALOG };

    int UserId() const { return m_nUserId; }
    CString UserName() const { return m_strUserName; }
    std::string DbPath() const { return m_dbPath; }

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual void OnOK();

    DECLARE_MESSAGE_MAP()

private:
    CString m_strLogin;
    CString m_strPassword;
    CString m_strHint;
    CString m_strUserName;
    std::string m_dbPath;
    int m_nUserId{ 0 };
    DatabaseManager m_db;
};
