#if !defined(AFX_PSLOGDLG_H__INCLUDED_)
#define AFX_PSLOGDLG_H__INCLUDED_

#pragma once

#if defined(PSASN1) //ASN.1 For PS

class CPsLogDlg : public CDialog
{
    DECLARE_DYNAMIC(CPsLogDlg)

public:
    CPsLogDlg(CWnd* pParent = nullptr);
    virtual ~CPsLogDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DLG_PSLOG };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

    DECLARE_MESSAGE_MAP()

protected:
#if !defined(PSLIGHT)
    CStringArray m_saOrTexts;
    CStringArray m_saAndTexts;
    CStringArray m_saNotTexts;
    CButton m_rdoShowAll;
    CButton m_rdoOnlyAir;
    CButton m_rdoTextMatch;
    CEdit m_edtTextMatch;
    CProgressCtrl m_prgFilter;
#endif

public:
    enum FilterMode { ShowAll, OnlyAir, TextMatch };
    int m_filterMode;
#if !defined(PSLIGHT)
    CString m_strTextMatch;
#endif

protected:
    void Copy();
#if !defined(PSLIGHT)
    void EnableFilterControl(BOOL bEnable);
    void PrepareTextMatch();
#endif

public:
    BOOL CheckFilter(char *str);

protected:
    LONG m_nWndWidth;
    BOOL m_bLBtnDown;
    CPoint m_posSplitBar;
    CStatic m_splitBar;

protected:
    BOOL IsInSplitBar(CPoint point);

public:
    void ResizeColumn();
    void Clear();
    void ThemeColor();

protected:
    enum TimerId { UpdateList, UpdateProgress };
    CEdit m_edtPsDetail;
    CBrush m_blackBrush;
    CBrush m_whiteBrush;
    COLORREF m_blackColor;
    COLORREF m_whiteColor;
    int m_iLastFocus = -1;

public:
    BOOL m_bFwTime;
#if !defined(PSLIGHT)
    CButton m_chkScrollPs;
#endif
    CListCtrlEx m_lstPsLog;

public:
    virtual BOOL OnInitDialog();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
#if !defined(PSLIGHT)
    afx_msg void OnBnClickedRadioFilter(UINT id);
    afx_msg void OnBnClickedCheckFwtime();
    afx_msg void OnBnClickedButtonClearPs();
    afx_msg void OnBnClickedCheckScrollPs();
    afx_msg void OnBnClickedButtonSaveAir();
    afx_msg void OnBnClickedButtonSaveIp();
#endif
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
    afx_msg void OnGetdispinfoListPslog(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnItemchangedListPslog(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnClickListPslog(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnDblclkListPslog(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg LRESULT OnPostText(WPARAM wParam, LPARAM lParam);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
};

#endif // defined(PSASN1)

#endif // !defined(AFX_PSLOGDLG_H__INCLUDED_)
