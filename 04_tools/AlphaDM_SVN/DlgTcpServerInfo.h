#if !defined(AFX_DLGTCPSERVERINFO_H__3B74E3F3_AA89_44B3_9FA6_7F430E4499FE__INCLUDED_)
#define AFX_DLGTCPSERVERINFO_H__3B74E3F3_AA89_44B3_9FA6_7F430E4499FE__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgTcpServerInfo.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgTcpServerInfo dialog

class CDlgTcpServerInfo : public CDialog
{
// Construction
public:
	CDlgTcpServerInfo(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CDlgTcpServerInfo)
	enum { IDD = IDD_DLG_TCP_INFO };
	CString	m_ipAddr;
	int		m_portNo;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgTcpServerInfo)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgTcpServerInfo)
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedOk();
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGTCPSERVERINFO_H__3B74E3F3_AA89_44B3_9FA6_7F430E4499FE__INCLUDED_)
