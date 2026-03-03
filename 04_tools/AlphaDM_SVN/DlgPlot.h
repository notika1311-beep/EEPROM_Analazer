#if !defined(AFX_DLGPLOT_H__6C938E15_36E6_4F0E_9E00_1211AAC188D4__INCLUDED_)
#define AFX_DLGPLOT_H__6C938E15_36E6_4F0E_9E00_1211AAC188D4__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgPlot.h : header file
//

#include "LinePlot.h"

/////////////////////////////////////////////////////////////////////////////
// CDlgPlot dialog

class CDlgPlot : public CDialog
{
// Construction
public:
	CDlgPlot(CWnd* pParent = NULL);   // standard constructor
    void        Sizing (void);
    void        AddPlotForFDP (void);
    void        AddPlotForInterpreter (char *windowName, char *plotName, double *x, double *y, UINT32 total);
    void        EnablePlotVisibleControl (void);
    void        SetNameAndCheck (int idx, CString name);
    
    CLinePlot   m_LinePlot;
    CWinThread  *m_pThread;
    BOOL        m_bThreadRun;
    BOOL        m_bUseP1AsX;
    UINT32      m_colorIdx;

// Dialog Data
	//{{AFX_DATA(CDlgPlot)
	enum { IDD = IDD_DLG_PLOT };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgPlot)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgPlot)
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnClose();
	afx_msg void OnRdoZoom();
	afx_msg void OnRdoPan();
	afx_msg void OnBtnAddPlot();
	afx_msg void OnBtnClearPlot();
	afx_msg void OnBtnXZoomIn();
	afx_msg void OnBtnXZoomOut();
	afx_msg void OnBtnYZoomIn();
	afx_msg void OnBtnYZoomOut();
	afx_msg void OnBtnAutoscale();
	afx_msg void OnChkUsePara1ForX();
	afx_msg void OnChkPlot1();
	afx_msg void OnChkPlot2();
	afx_msg void OnChkPlot3();
	afx_msg void OnChkPlot4();
	afx_msg void OnChkPlot5();
	afx_msg void OnChkPlot6();
	afx_msg void OnChkPlot7();
	afx_msg void OnChkPlot8();
	afx_msg void OnChkPlot9();
	afx_msg void OnChkPlot10();
	afx_msg void OnChkPlot11();
	afx_msg void OnChkPlot12();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGPLOT_H__6C938E15_36E6_4F0E_9E00_1211AAC188D4__INCLUDED_)
