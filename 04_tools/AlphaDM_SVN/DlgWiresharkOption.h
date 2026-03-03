#if !defined(AFX_DLGWIRESHARKOPTION_H__0724701F_A9DF_4B3E_B977_8C11C4E89C95__INCLUDED_)
#define AFX_DLGWIRESHARKOPTION_H__0724701F_A9DF_4B3E_B977_8C11C4E89C95__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgWiresharkOption.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgWiresharkOption dialog

typedef struct
{
    UINT32 lineCount;
    UINT32 dataCnt;
    UINT32 curCnt;
    BOOL   bStart;
    UINT8  buff[8192];
}
BUILD_CNTX;

class CDlgWiresharkOption : public CDialog
{
// Construction
public:
	CDlgWiresharkOption(CWnd* pParent = NULL);   // standard constructor

    BOOL        m_bRealtime;
    CString     m_filename;
    HANDLE      m_hPipe;
    CWinThread  *m_hThread;
    UINT32      m_preTime, m_curTime; 
    UINT32      m_preTimeStamp, m_curTimeStamp;
    BOOL        m_bBaseTimeSet;
    
    void CreateWiresharkPipe (void);
    void ExitRealtimePcapThread (void);
    BOOL PipeWrite (void *data, UINT32 size);
    BOOL BuildPacket (BUILD_CNTX *pCntx, UINT32 i);
    static UINT SavePcapThread (LPVOID param);
    static UINT RealtimePcapThread (LPVOID param);

// Dialog Data
	//{{AFX_DATA(CDlgWiresharkOption)
	enum { IDD = IDD_DLG_WIRESHARK };
	CComboBox	m_cboLinkType;
	CString	m_pipe_name;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgWiresharkOption)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgWiresharkOption)
	afx_msg void OnBtnSave();
	afx_msg void OnChkRealtime();
	afx_msg void OnDestroy();
	virtual BOOL OnInitDialog();
	afx_msg void OnSelchangeLinkType();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGWIRESHARKOPTION_H__0724701F_A9DF_4B3E_B977_8C11C4E89C95__INCLUDED_)
