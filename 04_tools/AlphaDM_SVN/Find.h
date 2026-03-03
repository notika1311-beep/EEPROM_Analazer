#if !defined(AFX_FIND_H__6513E93B_BE26_41A2_B6CF_82FC1D5EF822__INCLUDED_)
#define AFX_FIND_H__6513E93B_BE26_41A2_B6CF_82FC1D5EF822__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// Find.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CFind dialog

class CFind : public CDialog
{
// Construction
public:
	CFind(CWnd* pParent = NULL);   // standard constructor
    void CaptionChange (BOOL bCancel);
    
	BOOL	m_dir;

// Dialog Data
	//{{AFX_DATA(CFind)
	enum { IDD = IDD_DLG_FIND };
	CString	m_findStr;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CFind)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CFind)
	afx_msg void OnBtnFindNext();
	virtual BOOL OnInitDialog();
	afx_msg void OnRdoUp();
	afx_msg void OnRdoDown();
	virtual void OnCancel();
	afx_msg void OnDestroy();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_FIND_H__6513E93B_BE26_41A2_B6CF_82FC1D5EF822__INCLUDED_)
