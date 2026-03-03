#if !defined(AFX_DLGSAVELINE_H__7586EF1D_4562_43EC_BD2A_97AF29A54041__INCLUDED_)
#define AFX_DLGSAVELINE_H__7586EF1D_4562_43EC_BD2A_97AF29A54041__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgSaveLine.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgSaveLine dialog

class CDlgSaveLine : public CDialog
{
// Construction
public:
	CDlgSaveLine(CWnd* pParent = NULL);   // standard constructor

    BOOL    m_bSaveWithLine;

// Dialog Data
	//{{AFX_DATA(CDlgSaveLine)
	enum { IDD = IDD_DLG_SAVE_LINE };
	UINT	m_maxFileSize;
	UINT	m_lineFromFdp;
	UINT	m_lineFromMdp;
	UINT	m_lineToFdp;
	UINT	m_lineToMdp;
	UINT	m_lineFromPsp;
	UINT	m_lineToPsp;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgSaveLine)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgSaveLine)
	virtual BOOL OnInitDialog();
	afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
	afx_msg void OnBtnSave();
	afx_msg void OnDestroy();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGSAVELINE_H__7586EF1D_4562_43EC_BD2A_97AF29A54041__INCLUDED_)
