#if !defined(AFX_DLGELFSYMBOL_H__3D8588FB_F35F_49B5_9B99_4642E18FED06__INCLUDED_)
#define AFX_DLGELFSYMBOL_H__3D8588FB_F35F_49B5_9B99_4642E18FED06__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgElfSymbol.h : header file
//
#include "ReadElf.h"
#include "ReadCoff.h"

/////////////////////////////////////////////////////////////////////////////
// CDlgElfSymbol dialog

class CDlgElfSymbol : public CDialog
{
// Construction
public:
	CDlgElfSymbol(CWnd* pParent = NULL);   // standard constructor
    char *FindFunction (char *str, UINT32 *addr, BOOL bViewWin);
    void Copy (void);
    
    CReadElf    m_readElf;
    CReadCoff   m_readCoff;
    int         m_fileType;
    int         m_type;
    UINT32      m_selIdx;

// Dialog Data
	//{{AFX_DATA(CDlgElfSymbol)
	enum { IDD = IDD_DLG_ELF_SYMBOL };
	CComboBox	m_cboSymType;
	CListCtrl	m_lstSym;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgElfSymbol)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);	
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
//protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgElfSymbol)
	virtual BOOL OnInitDialog();
	afx_msg void OnGetdispinfoListSymbol(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSelchangeCboSymType();
	afx_msg void OnChangeEditFindString();
	afx_msg void OnBtnLoad();
	afx_msg void OnBtnDump();
#if defined(INC_MEM_DUMP) // [LV]DUMP
	afx_msg void OnBtnMonitor();
#endif
	afx_msg void OnClickListSymbol(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDblclkListSymbol(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnColumnclickListSymbol(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDestroy();
	afx_msg void OnClose();
	afx_msg void OnBtnSize();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGELFSYMBOL_H__3D8588FB_F35F_49B5_9B99_4642E18FED06__INCLUDED_)
