#if !defined(AFX_DLGLISTVIEWER_H__09C46C63_B764_42E5_9F2A_65F6C2355DE8__INCLUDED_)
#define AFX_DLGLISTVIEWER_H__09C46C63_B764_42E5_9F2A_65F6C2355DE8__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgListViewer.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgListViewer dialog

#define LINE_SIZE       128
#define MAX_VIEW_LINE   1024

class CDlgListViewer : public CDialog
{
// Construction
public:
	CDlgListViewer(CWnd* pParent = NULL);   // standard constructor

    void SetAddress (UINT32 addr);
    void FindString (BOOL bFind);
    void SetFileName (CString elfFileName);
    void Copy (void);
    BOOL BuildLineIndex (FILE *fp);

    CString m_fileName;
	char    m_cache[MAX_VIEW_LINE][LINE_SIZE];
    UINT32  *m_pLineIndex;
    UINT32  m_line;

// Dialog Data
	//{{AFX_DATA(CDlgListViewer)
	enum { IDD = IDD_DLG_SRC_VIEWER };
	CListCtrl	m_lstSrc;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgListViewer)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgListViewer)
	afx_msg void OnGetdispinfoListSrc(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnDestroy();
	afx_msg void OnClose();
	virtual BOOL OnInitDialog();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGLISTVIEWER_H__09C46C63_B764_42E5_9F2A_65F6C2355DE8__INCLUDED_)
