#if !defined(AFX_DLGNVMANAL_H__65427D6B_4927_4E1B_AAD2_7D25492562C6__INCLUDED_)
#define AFX_DLGNVMANAL_H__65427D6B_4927_4E1B_AAD2_7D25492562C6__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgNVMAnal.h : header file
//

#include "nvmanal.h"

/////////////////////////////////////////////////////////////////////////////
// CDlgNVMAnal dialog

class CDlgNVMAnal : public CDialog
{
// Construction
public:
	CDlgNVMAnal(CWnd* pParent = NULL);   // standard constructor

    void        LoadNVM (void);
    BOOL        WaitString (UINT32 *pos, char *cmpStr, UINT32 timeout);
    void        FindNvmDbFiles (void);
    void        Write (void);
    
    CNVMAnal    m_nvmAnal;
    BOOL        m_bRunThread;
    BOOL        m_bHexMode;
    int         m_selItemNo;
    int         m_selSubItem;

// Dialog Data
	//{{AFX_DATA(CDlgNVMAnal)
	enum { IDD = IDD_DLG_NVM_ANAL };
	CComboBox	m_cboDb;
	CListCtrl	m_lstNVM;
	CComboBox	m_cboBank;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgNVMAnal)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgNVMAnal)
	virtual BOOL OnInitDialog();
	afx_msg void OnBtnRead();
	afx_msg void OnBtnClear();
	afx_msg void OnChkHex();
	afx_msg void OnDestroy();
	afx_msg void OnClose();
	afx_msg void OnSelchangeCboDb();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnLvnItemchangedListNvmList(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnBnClickedBtnWrite();
	afx_msg void OnClickListNvmList(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnDblclkListNvmList(NMHDR *pNMHDR, LRESULT *pResult);
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg void OnKillfocusEditWriteString();
    afx_msg void OnBnClickedBtnFlush();
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGNVMANAL_H__65427D6B_4927_4E1B_AAD2_7D25492562C6__INCLUDED_)
