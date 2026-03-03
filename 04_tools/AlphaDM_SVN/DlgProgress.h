#if !defined(AFX_DLGPROGRESS_H__CB3F1BF5_25E3_47F0_B9F0_FAAEC50B3F45__INCLUDED_)
#define AFX_DLGPROGRESS_H__CB3F1BF5_25E3_47F0_B9F0_FAAEC50B3F45__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgProgress.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgProgress dialog


class CDlgProgress : public CDialog
{
// Construction
public:
	CDlgProgress(CWnd* pParent = NULL);   // standard constructor

    void SetInfoString (CString str)
    {
        extern void DPRINT (char *fmt,...);
        GetDlgItem(IDC_LB_INFO)->SetWindowText (str);
    }

// Dialog Data
	//{{AFX_DATA(CDlgProgress)
	enum { IDD = IDD_DLG_PROGRESS };
	CProgressCtrl	m_progress;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgProgress)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgProgress)
	afx_msg void OnDestroy();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGPROGRESS_H__CB3F1BF5_25E3_47F0_B9F0_FAAEC50B3F45__INCLUDED_)
