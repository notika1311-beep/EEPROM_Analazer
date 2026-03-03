#if !defined(AFX_DLGGRAPH_H__8EABB4F5_858E_4555_AA04_0968949E4DBD__INCLUDED_)
#define AFX_DLGGRAPH_H__8EABB4F5_858E_4555_AA04_0968949E4DBD__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgGraph.h : header file
//

#include "2DPushGraph.h"

typedef struct
{
    char    fdpSymbol[16];
    float   ymin, ymax;
    float   mul[4], div[4];
    UINT32  interval;
    UINT32  bUseParam[4];
    UINT32  bUseAutoScale;
    UINT32  buseLpf;
    UINT32  bShowGrid;
    float   lpf_k[4];
}
GRAPH_SET_INFO;

/////////////////////////////////////////////////////////////////////////////
// CDlgGraph dialog

class CDlgGraph : public CDialog
{
// Construction
public:
	CDlgGraph(CWnd* pParent = NULL);   // standard constructor

    C2DPushGraph    m_graph;
    BOOL            m_bRealtime;
    BOOL            m_bParam[4];
    BOOL            m_bGrid;
    BOOL            m_bDoPostProc;
    BOOL            m_bDlgClosing;
    BOOL            m_bDoPostProcPause;
    BOOL            m_bAutoscale;
    UINT32          m_xInterval;
    UINT32          m_fdpSBlen;
    UINT32          m_curTimeStamp;
    float           m_yMin, m_yMax;
    float           m_preMin, m_preMax;
    float           m_mul[4], m_div[4];
    CWinThread      *m_hThread;
    BOOL            m_bLpfOn;
    float           m_lpf_k[4];
    float           m_lpf_pre[4];
    BOOL            m_bAutoload;

    void GetArrayFromString (char *in, float *out);
    void GetYAxisValue(void);
    void ChangeYAxis (void);
    BOOL CheckAndDraw (FDP_MSG_INFO *pFdpInfo);
    BOOL UpdateParam (void);
    void GraphResize (BOOL bForce);
    void SetControlEnable (BOOL bEna);
    void LoadGraphInfo (GRAPH_SET_INFO *pGrpInfo);

// Dialog Data
	//{{AFX_DATA(CDlgGraph)
	enum { IDD = IDD_DLG_GRAPH };
	CSliderCtrl	m_sldPostSpeed;
	CString	m_fdpSymbol;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgGraph)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
public:

	// Generated message map functions
	//{{AFX_MSG(CDlgGraph)
	virtual BOOL OnInitDialog();
	afx_msg void OnChkRealtime();
	afx_msg void OnDestroy();
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnBtnClear();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnChkGrid();
	afx_msg void OnChkParam1();
	afx_msg void OnChkParam2();
	afx_msg void OnChkParam3();
	afx_msg void OnChkParam4();
	afx_msg void OnChkPostProc();
	afx_msg void OnChkPostProcPause();
	afx_msg void OnChkAutoscale();
	afx_msg void OnClose();
	afx_msg void OnChkLpfOn();
	afx_msg void OnBtnLoad();
	afx_msg void OnBtnSave();
    afx_msg void OnChangeEditFdpSymbol();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGGRAPH_H__8EABB4F5_858E_4555_AA04_0968949E4DBD__INCLUDED_)
