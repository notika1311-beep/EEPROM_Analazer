#if !defined(AFX_DLGATCOMMAND_H__INCLUDED_)
#define AFX_DLGATCOMMAND_H__INCLUDED_

#pragma once

#if defined(PSASN1) // ASN.1 For PS

#define MAX_AT_COMMAND_BOX      5
#define MAX_AT_COMMAND_NUM      20

class CDlgAtCommand : public CDialog
{
    DECLARE_DYNAMIC(CDlgAtCommand)

public:
    CDlgAtCommand(CWnd* pParent = nullptr);
    virtual ~CDlgAtCommand();

    enum { IDD = IDD_DLG_AT_COMMAND };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

    DECLARE_MESSAGE_MAP()

public:
    CComboBox m_cboAtCommandBox1;
    CComboBox m_cboAtCommandBox2;
    CComboBox m_cboAtCommandBox3;
    CComboBox m_cboAtCommandBox4;
    CComboBox m_cboAtCommandBox5;
    CStringList m_lstAtCommandList1;
    CStringList m_lstAtCommandList2;
    CStringList m_lstAtCommandList3;
    CStringList m_lstAtCommandList4;
    CStringList m_lstAtCommandList5;

protected:
    void SendAtCommand(LPCTSTR strCmd);
    void AppendAtCommand(UINT n, LPCTSTR strCmd);

public:
    virtual BOOL OnInitDialog();
    afx_msg void OnDestroy();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg void OnBnClickedAtcmdSend(UINT nID);
    afx_msg void OnBnClickedAtcmdClear(UINT nID);

};

#endif // defined(PSASN1)

#endif // !defined(AFX_DLGATCOMMAND_H__INCLUDED_)
