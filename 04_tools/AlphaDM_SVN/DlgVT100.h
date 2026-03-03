#if !defined(AFX_DLGVT100_H__C2938FB0_1E07_4F07_8D6C_74BFB2CE385E__INCLUDED_)
#define AFX_DLGVT100_H__C2938FB0_1E07_4F07_8D6C_74BFB2CE385E__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgVT100.h : header file
//

#define VT100_MAXX      1023
#define VT100_MAXY      512
#define VT100_DEF_MAXX  80
#define VT100_DEF_MAXY  25

/////////////////////////////////////////////////////////////////////////////
// CDlgVT100 dialog

class CDlgVT100 : public CDialog
{
// Construction
public:
	CDlgVT100(CWnd* pParent = NULL);   // standard constructor
    virtual ~CDlgVT100();

    char (*m_vt100Buff)[VT100_MAXX+1]; //char    m_vt100Buff[VT100_MAXY][VT100_MAXX+1];  /* x size는 NULL 포함해야서 +1 */
    UINT32  m_cx, m_cy;
    UINT32  m_pcx, m_pcy;    
    UINT32  m_fcolor, m_bcolor;
    UINT32  m_maxx, m_maxy;

    void VT100ScreenClear (void);
	void ParseVT100 (char *str, int size);
    void Scroll (void);
    void SetVT100Size (UINT32 maxx, UINT32 maxy);
    void GetVT100Size (UINT32 *maxx, UINT32 *maxy);
    void ReSize (void);
    
// Dialog Data
	//{{AFX_DATA(CDlgVT100)
	enum { IDD = IDD_DLG_VT100 };
	CListCtrl	m_lstDisp;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgVT100)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgVT100)
	virtual BOOL OnInitDialog();
	afx_msg void OnGetdispinfoListDisp(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnBtnClear();
	afx_msg void OnClose();
	afx_msg void OnDestroy();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnTimer(UINT_PTR nIDEvent);
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGVT100_H__C2938FB0_1E07_4F07_8D6C_74BFB2CE385E__INCLUDED_)
