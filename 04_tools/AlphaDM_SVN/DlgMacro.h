#if !defined(AFX_DLGMACRO_H__202C1FD1_F0FB_4D0E_BADA_584AAC75AB1A__INCLUDED_)
#define AFX_DLGMACRO_H__202C1FD1_F0FB_4D0E_BADA_584AAC75AB1A__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgMacro.h : header file
//
#include <vector>
#include "ListCtrlEx.h"
using namespace std;

/////////////////////////////////////////////////////////////////////////////
// CDlgMacro dialog

typedef struct
{
    char    desc[128];
    char    macro[2048];
    UINT32  repeatNo;
    UINT32  interval;
    UINT32  nextItemNo;
    char    rxString[256];
}
MACRO;

class CDlgMacro : public CDialog
{
// Construction
public:
	CDlgMacro(CWnd* pParent = NULL);   // standard constructor
	void LoadMacro (char *file);
    void SaveMacro (char *file);
    void OnSizing (void);
    void UpdateControl (int i);
    void StopThread (void);
    void ItemUpdate (void);
    void ItemDelete (void);
    void Run (void);
    void EnableControl (BOOL bThreadRun);

    vector<MACRO>   m_macroList;
    BOOL            m_bChanged;
    BOOL            m_bTermOut;
    BOOL            m_bThreadRun;
    CWinThread      *m_hThread;
    MACRO           m_curMacro;
    BOOL            m_curMacroColor;
    UINT32          m_curMacroNo;
    CString         m_macroFile;
    
// Dialog Data
	//{{AFX_DATA(CDlgMacro)
	enum { IDD = IDD_DLG_MAGRO };
	CListCtrlEx	m_lstMacro;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgMacro)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgMacro)
	afx_msg void OnGetdispinfoListMacro(NMHDR* pNMHDR, LRESULT* pResult);
	virtual BOOL OnInitDialog();
	afx_msg void OnDestroy();
	afx_msg void OnDblclkListMacro(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnClickListMacro(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnBtnModify();
	afx_msg void OnBtnAdd();
	afx_msg void OnBtnRemove();
	afx_msg void OnSize(UINT nType, int cx, int cy);
#if defined(INC_TERMINAL) // [LV]TERMINAL
	afx_msg void OnChkTerminalout();
#endif
	afx_msg void OnChkDmOut();
	afx_msg void OnClose();
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnBtnStop();
	afx_msg void OnBtnUp();
	afx_msg void OnBtnDown();
	afx_msg void OnKeydownListMacro(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnBtnRun();
	afx_msg void OnBtnLoad();
	afx_msg void OnBtnSave();
	afx_msg void OnBtnClear();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGMACRO_H__202C1FD1_F0FB_4D0E_BADA_584AAC75AB1A__INCLUDED_)
