#if !defined(AFX_DLGMEMDUMP_H__F1140693_E577_4A77_986D_AF241D587657__INCLUDED_)
#define AFX_DLGMEMDUMP_H__F1140693_E577_4A77_986D_AF241D587657__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgMemDump.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgMemDump dialog

class CDlgMemDump : public CDialog
{
// Construction
public:
	CDlgMemDump(CWnd* pParent = NULL);   // standard constructor
    void SetAddress (UINT32 *addr, UINT32 size, BOOL ena);

// Dialog Data
	//{{AFX_DATA(CDlgMemDump)
	enum { IDD = IDD_DLG_MEM_DUMP };
	CComboBox	m_cboBits;
	long	m_period;
	long	m_dumpSize;
	CString	m_startAddr;
	CString	m_writeAddr;
	CString	m_writeData;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgMemDump)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgMemDump)
	virtual BOOL OnInitDialog();
	afx_msg void OnBtnDumpDo();
	afx_msg void OnBtnCgetDo();
	afx_msg void OnBtnWriteDo();
	afx_msg void OnDestroy();
	afx_msg void OnBtnLoad();
	afx_msg void OnBtnSave();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGMEMDUMP_H__F1140693_E577_4A77_986D_AF241D587657__INCLUDED_)
