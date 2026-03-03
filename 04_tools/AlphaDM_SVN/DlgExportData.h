#if !defined(AFX_DLGEXPORTDATA_H__7D73E89E_510C_4A02_B8AA_4D58A5836902__INCLUDED_)
#define AFX_DLGEXPORTDATA_H__7D73E89E_510C_4A02_B8AA_4D58A5836902__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgExportData.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgExportData dialog

class CDlgExportData : public CDialog
{
// Construction
public:
	CDlgExportData(CWnd* pParent = NULL);   // standard constructor

    BOOL    m_bMdpSel;

    void SetControlEnableForMDP (BOOL ena);    

// Dialog Data
	//{{AFX_DATA(CDlgExportData)
	enum { IDD = IDD_DLG_EXPORT_DATA };
	CProgressCtrl	m_progress;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgExportData)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgExportData)
	afx_msg void OnBtnSaveText();
	afx_msg void OnBtnToExcel();
	virtual BOOL OnInitDialog();
	afx_msg void OnDestroy();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGEXPORTDATA_H__7D73E89E_510C_4A02_B8AA_4D58A5836902__INCLUDED_)
