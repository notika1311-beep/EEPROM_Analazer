#if !defined(AFX_DLGFILTER_H__A8C7F855_B48A_4E5F_ADA9_2634DBD2BF99__INCLUDED_)
#define AFX_DLGFILTER_H__A8C7F855_B48A_4E5F_ADA9_2634DBD2BF99__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgFilter.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgFilter dialog
#define MAX_FILTER_LINE_LIST    30
#define FILTER_LINE_SIZE        256

#define MAX_FILTER_STR_LIST     30
#define FILTER_STR_SIZE         64

class CDlgFilter : public CDialog
{
public:
	BOOL	m_bActive;
	BOOL	m_bTempActive;
	BOOL	m_bMdpFilter;
	BOOL	m_bFdpFilter;
    BOOL    m_bMatchWord;    
    BOOL    m_bAndMode;
    BOOL    m_bIndexMemory;
    char    m_fltStrList[2][MAX_FILTER_STR_LIST][FILTER_STR_SIZE];
    UINT32  m_fltStrCnt[2];
    char    m_filterLineList[2][MAX_FILTER_LINE_LIST][FILTER_LINE_SIZE];
    UINT32 m_filterLineListCnt[2];

    volatile BOOL m_bRunThread;

// Construction
public:
	CDlgFilter(CWnd* pParent = NULL);   // standard constructor

    CWinThread  *m_hFilterThread;

    void ParseFilterString (void);
    void ControlEnable (BOOL bEnable);
    void InsertFilterLineString (UINT32 idx, char *fitStr);
    void UpdateFilterCombo (UINT32 idx);
	void ActiveConvert(void);
// Dialog Data
	//{{AFX_DATA(CDlgFilter)
	enum { IDD = IDD_DLG_FILTER };
	CComboBox	m_cboFilterString2;
	CComboBox	m_cboFilterString;
	CProgressCtrl	m_filterProgress;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgFilter)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
//protected:
public:

	// Generated message map functions
	//{{AFX_MSG(CDlgFilter)
	afx_msg void OnChkFilterActive();
	virtual BOOL OnInitDialog();
	afx_msg void OnChkFilterMdp();
#if defined(INC_LIST_FDP) // [LV]FDP
	afx_msg void OnChkFilterFdp();
#endif
	afx_msg void OnBtnNowFilter();
	afx_msg void OnChkMatchWord();
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnDestroy();
	afx_msg void OnChkFilterAndMode();
	afx_msg void OnChkFilterIndexMemory();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
	afx_msg void OnClose();
	afx_msg void OnIdclose();
	afx_msg void OnUpdateIdclose(CCmdUI *pCmdUI);
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGFILTER_H__A8C7F855_B48A_4E5F_ADA9_2634DBD2BF99__INCLUDED_)
