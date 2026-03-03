#if !defined(AFX_DLGTERM_H__8201651C_8F64_4E45_8B38_F88559309497__INCLUDED_)
#define AFX_DLGTERM_H__8201651C_8F64_4E45_8B38_F88559309497__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgTerm.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgTerm dialog

#include "listctrlex.h"
#include <vector>

using namespace std;

#define TRM_MSG_SIZE            128
#define BIN_MODE_CODE           0xFF
#define BIN_MODE_CODE_OFFSET    0x00
#define BIN_MODE_SIZE_OFFSET    0x01
#define BIN_MODE_TIME_OFFSET    0x02
#define BIN_MODE_DATA_OFFSET    (BIN_MODE_TIME_OFFSET+9)
#define TRM_MSG_BIN_BUF_SIZE    (TRM_MSG_SIZE-BIN_MODE_DATA_OFFSET-1)

typedef struct
{
    char    str[TRM_MSG_SIZE];    
    UINT32  time;
}
TRM_MSG_INFO;

class CDlgTerm : public CDialog
{
// Construction
public:
	CDlgTerm(CWnd* pParent = NULL);   // standard constructor

public:
    vector<TRM_MSG_INFO>    m_termMsgList;
    CString                 m_preTermInput;
    BOOL                    m_bHex;
    BOOL                    m_bBinMode;
    BOOL                    m_bCr, m_bLf; /* for new line */
    
    void AddTermMsg (char *msg);
    void KeyInProc (void);
    void Copy (void);
    void OnSizing (void);
    void SendString (char *str, int len);
    
// Dialog Data
	//{{AFX_DATA(CDlgTerm)
	enum { IDD = IDD_DLG_TERMINAL };
	CComboBox	m_cboBaudRate;
	CListCtrlEx	m_lstTerm;
	CString	m_termInput;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgTerm)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgTerm)
	virtual BOOL OnInitDialog();
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnGetdispinfoListTerm(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDestroy();
	afx_msg void OnClose();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnClickListTerm(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSelchangeCboBaudrate();
	afx_msg void OnBtnClear();
	afx_msg void OnChkHex();
	afx_msg void OnChkBinMode();
	afx_msg void OnChkCr();
	afx_msg void OnChkLf();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnLvnItemchangedListTerm(NMHDR *pNMHDR, LRESULT *pResult);
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGTERM_H__8201651C_8F64_4E45_8B38_F88559309497__INCLUDED_)
