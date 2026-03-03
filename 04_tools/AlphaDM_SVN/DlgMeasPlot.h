#if !defined(AFX_DLGMEASPLOT_H__INCLUDED_)
#define AFX_DLGMEASPLOT_H__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

// DlgMeasPlot.h : header file
//

#if defined(PSASN1) //ASN.1 For PS
#if !defined(PSLIGHT)

#include "LinePlot.h"

/////////////////////////////////////////////////////////////////////////////
// CDlgMeasPlot dialog

enum {
    DISPLAY_FIRST_12 = 1,
    DISPLAY_LAST_12
};

class CDlgMeasPlot : public CDialog
{
// Construction
public:
    CDlgMeasPlot(CWnd* pParent = NULL);   // standard constructor
    void        Sizing (void);
    void        AddPlotForFDP (void);
    void        AddPlotForInterpreter (char *windowName, char *plotName, double *x, double *y, UINT32 total);
    void        EnablePlotVisibleControl (void);
    void        SetNameAndCheck (int idx, CString name);
    
    CLinePlot   m_LinePlot;
    CWinThread  *m_pThread;
    BOOL        m_bThreadRun;
    UINT32      m_YParamIdx;
    UINT32      m_displayOrder;
    UINT32      m_colorIdx;

// Dialog Data
	//{{AFX_DATA(CDlgMeasPlot)
	enum { IDD = IDD_DLG_MEAS_PLOT };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgMeasPlot)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgMeasPlot)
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
	afx_msg void OnRdoParam2();
	afx_msg void OnRdoParam3();
	afx_msg void OnRdoParam4();
	afx_msg void OnRdoFirst12();
	afx_msg void OnRdoLast12();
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

#endif // !defined(PSLIGHT)
#endif // defined(PSASN1)

#endif // !defined(AFX_DLGMEASPLOT_H__INCLUDED_)
