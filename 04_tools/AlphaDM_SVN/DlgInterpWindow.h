#if !defined(AFX_DLGINTERPWINDOW_H__E5CE0EC6_8F59_4ED0_9CD4_7A638F8A6B12__INCLUDED_)
#define AFX_DLGINTERPWINDOW_H__E5CE0EC6_8F59_4ED0_9CD4_7A638F8A6B12__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgInterpWindow.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgInterpWindow dialog

void SetActWindow (int win_no);
void SetWindowSize (int xsize, int ysize);
void SetWindowPos (int sx, int sy, int ex, int ey);
void SetWindowTitle (char *str);
void SetWindowView (int show_on);
void ResetWindow (int win_no);
int  GetWindowClosed (void);
void SelectFile (int open1_save0, char *file_name, char *ext_string, int buf_size);

extern int activeWindow;

class CDlgInterpWindow : public CDialog
{
// Construction
public:
	CDlgInterpWindow(CWnd* pParent = NULL);   // standard constructor

    void SetLabel (int no, int sx, int sy, int x_size, int y_size, char *caption);
    void SetLabelText (int no, char *caption);
    void SetButton (int no, int sx, int sy, int x_size, int y_size, char *caption);
    int  GetButton (int no);
    void SetCheckBox (int no, int sx, int sy, int x_size, int y_size, char *caption, int value);
    int  GetCheckBox (int no);
    void SetSlider (int no, int sx, int sy, int x_size, int y_size, int min, int max);
    int  GetSliderPos (int no);
    void SetSliderPos (int no, int pos);
    void SetEdit (int no, int sx, int sy, int x_size, int y_size, char *default_string);
    void GetEdit (int no, char *input, int max_size);  
    void SetEditText (int no, char *text);
    void SetProgress (int no, int sx, int sy, int x_size, int y_size, int min, int max);
    int  GetProgressPos (int no);
    void SetProgressPos (int no, int pos);    
    void SetScrollBar (int no, int sx, int sy, int x_size, int y_size, int min, int max);
    int  GetScrollBarPos (int no);
    void SetScrollBarPos (int no, int pos);
    void SetComboBox (int no, int sx, int sy, int x_size, int y_size, char **item_list, int item_no, int def_item_idx);
    void SetComboBoxSel (int no, int index);
    int  GetComboBoxSel (int no);
    void ResetComboBox (int no)  ;  
    void SetListControl (int no, int sx, int sy, int x_size, int y_size, char **column_name, int *column_size, int column_no);
    void AddListControl (int no, int row_no, char *row_name);
    void RemoveListControl (int no, int row_no);
    void SetListControlText (int no, int row_no, int column_no, char *text);
    const char* GetListControlText (int no, int row_no, int column_no);   
    void ResetListControl (int no);
    int GetListControlSel (int no);
    int  GetKey (void);

    int m_btnStatus[10];
    int m_bWinClosed;
    int m_key;
    
// Dialog Data
	//{{AFX_DATA(CDlgInterpWindow)
	enum { IDD = IDD_DLG_INTERPRETER };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CDlgInterpWindow)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CDlgInterpWindow)
	afx_msg void OnIpBtn1();
	afx_msg void OnIpBtn2();
	afx_msg void OnIpBtn3();
	afx_msg void OnIpBtn4();
	afx_msg void OnIpBtn5();
	afx_msg void OnIpBtn10();
	afx_msg void OnIpBtn9();
	afx_msg void OnIpBtn8();
	afx_msg void OnIpBtn6();
	afx_msg void OnIpBtn7();
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnClose();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGINTERPWINDOW_H__E5CE0EC6_8F59_4ED0_9CD4_7A638F8A6B12__INCLUDED_)
