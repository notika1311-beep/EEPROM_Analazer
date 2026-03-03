#if !defined(AFX_DLGTRIGGER_H__14CB0F57_28C8_43CB_9084_36FDEE17ABD4__INCLUDED_)
#define AFX_DLGTRIGGER_H__14CB0F57_28C8_43CB_9084_36FDEE17ABD4__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgTrigger.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgTrigger dialog

class CDlgTrigger : public CDialog
{
public:
	BOOL	m_bActive;
    BOOL    m_bSoundAlarm;
	BOOL	m_bMdpFilter;
	BOOL	m_bFdpFilter;
    BOOL    m_bMatchWord;
    BOOL    m_bStopLogging;
    BOOL    m_bModemAssert;
    char    m_trigStrList[16][128];
    UINT32  m_trigStrCnt;

	void ParseFilterString (void);
    void TriggerDeavtivate (void);

// Construction
public:
	CDlgTrigger(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CDlgTrigger)
	enum { IDD = IDD_DLG_TRIGGER };
	CString	m_trigString;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgTrigger)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
//protected:
	public:
	// Generated message map functions
	//{{AFX_MSG(CDlgTrigger)
	afx_msg void OnChkTriggerActive();
	afx_msg void OnChkTriggerMdp();
#if defined(INC_LIST_FDP) // [LV]FDP
	afx_msg void OnChkTriggerFdp();
#endif
	virtual BOOL OnInitDialog();
	afx_msg void OnChkMatchWholeWord();
	afx_msg void OnChkMatchStopLogging();
	afx_msg void OnChkModemAssert();
	afx_msg void OnDestroy();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGTRIGGER_H__14CB0F57_28C8_43CB_9084_36FDEE17ABD4__INCLUDED_)
