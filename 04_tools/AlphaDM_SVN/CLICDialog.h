#pragma once


// CLICDialog 대화 상자
// License Dialog 

class CLICDialog : public CDialog
{
	DECLARE_DYNAMIC(CLICDialog)

public:
	CLICDialog(CWnd* pParent = nullptr);   // 표준 생성자입니다.

	int  SetLoadLicenseMacListFile(void);
	void SetUpdateLicenseFile(CString str_lecese_file);
	BOOL GetNetworkInfo(void);
	BOOL GetYourMacAddressCheck(void);

	virtual ~CLICDialog();

// 대화 상자 데이터입니다.
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_DIALOG1 };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 지원입니다.

	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedOk();
	afx_msg void OnBnClickedCancel();
	afx_msg void OnDestroy();
	afx_msg void OnLvnItemchangedList1(NMHDR *pNMHDR, LRESULT *pResult);
	// m_List
	afx_msg void OnLbnSelchangeList3();
	char mEDIT1;
	afx_msg void OnBnClickedButton1();
	afx_msg void OnBnClickedButton2();
};
