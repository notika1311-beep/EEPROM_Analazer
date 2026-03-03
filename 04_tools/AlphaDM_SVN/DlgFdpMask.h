#if !defined(AFX_DLGFDPMASK_H__C121906F_4547_4E14_9F93_6A467E686C65__INCLUDED_)
#define AFX_DLGFDPMASK_H__C121906F_4547_4E14_9F93_6A467E686C65__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgFdpMask.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgFdpMask dialog

class CDlgFdpMask : public CDialog
{
// Construction
public:
	CDlgFdpMask(CWnd* pParent = NULL);   // standard constructor

	void SetMask (UINT32 mask);
    void FindUdMaskFiles (void);
    void LoadUDM (void);

// Dialog Data
	//{{AFX_DATA(CDlgFdpMask)
	enum { IDD = IDD_DLG_FDP_MASK };
	CComboBox	m_cboUdMaskFile;
	CComboBox	m_cboDebugLevel;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgFdpMask)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgFdpMask)
	virtual BOOL OnInitDialog();
	afx_msg void OnBtnAllSet();
	afx_msg void OnBtnAllClear();
	afx_msg void OnBtnOk();
	afx_msg void OnChkRxAll();
	afx_msg void OnChkTxAll();
	afx_msg void OnChkRxLte();
	afx_msg void OnChkTxLte();
	afx_msg void OnDestroy();
	afx_msg void OnChkUserDefMask();
	afx_msg void OnSelchangeCboUdMask();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGFDPMASK_H__C121906F_4547_4E14_9F93_6A467E686C65__INCLUDED_)
