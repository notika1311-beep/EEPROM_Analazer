#if !defined(AFX_DLGGOTO_H__INCLUDED_)
#define AFX_DLGGOTO_H__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif

// CDlgGoto dialog

enum {
    GOTO_LINE,
    GOTO_TIME,
};

class CDlgGoto : public CDialog
{
    DECLARE_DYNAMIC(CDlgGoto)

public:
    CDlgGoto(CWnd* pParent = nullptr);
    virtual ~CDlgGoto();

    int     m_gotoType;
    CString m_gotoStr;
    enum { IDD = IDD_DLG_GOTO };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

    DECLARE_MESSAGE_MAP()
public:
    afx_msg void OnClickedBtnGotoStart();
    afx_msg void OnClickedRdoGotoLine();
    afx_msg void OnClickedRdoGotoTime();
    virtual BOOL OnInitDialog();
    virtual void OnCancel();
    afx_msg void OnDestroy();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
};

#endif // AFX_DLGGOTO_H__INCLUDED_
