#if !defined(AFX_DLGLOGIN_H__INCLUDED_)
#define AFX_DLGLOGIN_H__INCLUDED_

#pragma once

class CDlgLogin : public CDialog
{
    DECLARE_DYNAMIC(CDlgLogin)

public:
    CDlgLogin(CWnd* pParent = nullptr);
    virtual ~CDlgLogin();

    enum { IDD = IDD_DLG_LOGIN };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

    DECLARE_MESSAGE_MAP()

protected:
    CString m_username;
    CString m_password;
    BOOL m_showpass;
    TCHAR m_passchar;

public:
    virtual BOOL OnInitDialog();
    afx_msg void OnBnClickedOk();
    afx_msg void OnBnClickedCancel();
    afx_msg void OnClickedCheckShowpass();
    void ShowUsernameAndPassword();
    void ShowPasswordOnly();
    void SendPassword();
    void ClearData();
};

#endif // !defined(AFX_DLGLOGIN_H__INCLUDED_)
