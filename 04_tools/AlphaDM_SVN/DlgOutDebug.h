#if !defined(AFX_DLGOUTDEBUG_H__2036D47C_7C8D_451E_84DF_706D53D4B487__INCLUDED_)
#define AFX_DLGOUTDEBUG_H__2036D47C_7C8D_451E_84DF_706D53D4B487__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgOutDebug.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgOutDebug dialog

class CDlgOutDebug : public CDialog
{
// Construction
public:
	CDlgOutDebug(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CDlgOutDebug)
	enum { IDD = IDD_DLG_OUTPUTDEBUGSTRING };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgOutDebug)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgOutDebug)
	afx_msg void OnChkMdp();
#if defined(INC_LIST_FDP) // [LV]FDP
	afx_msg void OnChkFdp();
#endif
#if defined(INC_TERMINAL) // [LV]TERMINAL
	afx_msg void OnChkTerm();
#endif
	virtual BOOL OnInitDialog();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGOUTDEBUG_H__2036D47C_7C8D_451E_84DF_706D53D4B487__INCLUDED_)
