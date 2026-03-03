#if !defined(AFX_DLGWAITOK_H__7DD562B2_8F16_424E_BF2B_87BD981580DE__INCLUDED_)
#define AFX_DLGWAITOK_H__7DD562B2_8F16_424E_BF2B_87BD981580DE__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgWaitOk.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgWaitOk dialog

class CDlgWaitOk : public CDialog
{
// Construction
public:
	CDlgWaitOk(CWnd* pParent = NULL);   // standard constructor
    void PlayAlarm (void);
    
// Dialog Data
	//{{AFX_DATA(CDlgWaitOk)
	enum { IDD = IDD_DLG_WAIT_OK };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgWaitOk)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgWaitOk)
	afx_msg void OnTimer(UINT nIDEvent);
	virtual void OnOK();
	afx_msg void OnClose();
	afx_msg void OnDestroy();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGWAITOK_H__7DD562B2_8F16_424E_BF2B_87BD981580DE__INCLUDED_)
