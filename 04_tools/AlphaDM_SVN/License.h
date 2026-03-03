#pragma once


// License Dialog

class License : public CDialog
{
	DECLARE_DYNAMIC(License)

public:
	License(CWnd* pParent = nullptr);
	virtual ~License();

#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_DLG_LICENSE };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	DECLARE_MESSAGE_MAP()

protected:
	CListBox m_LIST_LICENSE;
	CEdit m_EDIT_LICENSE;

public:
	afx_msg void OnBnClickedOk();
	afx_msg void OnLbnSelchangeListLicense();
	virtual BOOL OnInitDialog();
	afx_msg void OnEnChangeEditLicense();
};
