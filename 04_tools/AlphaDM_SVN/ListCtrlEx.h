#if !defined(AFX_LISTCTRLEX_H__FF17A736_674F_4791_97B3_04DF1A34D1CD__INCLUDED_)
#define AFX_LISTCTRLEX_H__FF17A736_674F_4791_97B3_04DF1A34D1CD__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// ListCtrlEx.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CListCtrlEx window

typedef enum
{
    LM_MDP,
    LM_FDP,
    LM_PSP,
    LM_RESERVE,
    LM_STRIPE
}
LIST_MODE;

class CListCtrlEx : public CListCtrl
{
// Construction
public:
	CListCtrlEx();

// Attributes
public:
    int     m_mode;
    int     m_scrollMode;
#if defined(INC_MACRO) // [LV]MACRO
    void    *m_pMacroWnd;
#endif

    void SetColorMode (LIST_MODE mode, void *pWnd);
// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CListCtrlEx)
        virtual void SetItemCount(int nItems);
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CListCtrlEx();
    void Scroll (const int iRows, const bool bUp);
    BOOL EnsureVisible (int nItem, BOOL bPartialOK);
    BOOL EnsureVisibleTop (int nItem, BOOL bPartialOK);
    
	// Generated message map functions
protected:
	//{{AFX_MSG(CListCtrlEx)
		afx_msg void OnCustomDrawList(NMHDR*, LRESULT*);
        afx_msg void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);
        afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
        afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	//}}AFX_MSG

	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_LISTCTRLEX_H__FF17A736_674F_4791_97B3_04DF1A34D1CD__INCLUDED_)
