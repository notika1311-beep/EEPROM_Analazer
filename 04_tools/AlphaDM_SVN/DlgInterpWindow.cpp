// DlgInterpWindow.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgInterpWindow.h"
#include "r2ddlg.h"
#include "interpreter.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgInterpWindow dialog
extern CR2DDlg *pMainDlg;

CDlgInterpWindow::CDlgInterpWindow(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgInterpWindow::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgInterpWindow)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CDlgInterpWindow::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgInterpWindow)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgInterpWindow, CDialog)
	//{{AFX_MSG_MAP(CDlgInterpWindow)
	ON_BN_CLICKED(IDC_IP_BTN1, OnIpBtn1)
	ON_BN_CLICKED(IDC_IP_BTN2, OnIpBtn2)
	ON_BN_CLICKED(IDC_IP_BTN3, OnIpBtn3)
	ON_BN_CLICKED(IDC_IP_BTN4, OnIpBtn4)
	ON_BN_CLICKED(IDC_IP_BTN5, OnIpBtn5)
	ON_BN_CLICKED(IDC_IP_BTN10, OnIpBtn10)
	ON_BN_CLICKED(IDC_IP_BTN9, OnIpBtn9)
	ON_BN_CLICKED(IDC_IP_BTN8, OnIpBtn8)
	ON_BN_CLICKED(IDC_IP_BTN6, OnIpBtn6)
	ON_BN_CLICKED(IDC_IP_BTN7, OnIpBtn7)
	ON_WM_HSCROLL()
	ON_WM_VSCROLL()
	ON_WM_CLOSE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgInterpWindow message handlers

static const int buttonList[] = 
{
    IDC_IP_BTN1, IDC_IP_BTN2, IDC_IP_BTN3, IDC_IP_BTN4, IDC_IP_BTN5, IDC_IP_BTN6, IDC_IP_BTN7, IDC_IP_BTN8, IDC_IP_BTN9, IDC_IP_BTN10
};

static const int editList[] = 
{
    IDC_IP_EDIT1, IDC_IP_EDIT2, IDC_IP_EDIT3, IDC_IP_EDIT4, IDC_IP_EDIT5, IDC_IP_EDIT6, IDC_IP_EDIT7, IDC_IP_EDIT8, IDC_IP_EDIT9, IDC_IP_EDIT10,
    IDC_IP_EDIT11, IDC_IP_EDIT12, IDC_IP_EDIT13, IDC_IP_EDIT14, IDC_IP_EDIT15, IDC_IP_EDIT16, IDC_IP_EDIT17, IDC_IP_EDIT18, IDC_IP_EDIT19, IDC_IP_EDIT20        
};

static const int staticList[] = 
{
    IDC_IP_STATIC1, IDC_IP_STATIC2, IDC_IP_STATIC3, IDC_IP_STATIC4, IDC_IP_STATIC5, IDC_IP_STATIC6, IDC_IP_STATIC7, IDC_IP_STATIC8, IDC_IP_STATIC9, IDC_IP_STATIC10,
    IDC_IP_STATIC11, IDC_IP_STATIC12, IDC_IP_STATIC13, IDC_IP_STATIC14, IDC_IP_STATIC15, IDC_IP_STATIC16, IDC_IP_STATIC17, IDC_IP_STATIC18, IDC_IP_STATIC19, IDC_IP_STATIC20        
};

static const int sliderList[] = 
{
    IDC_IP_SLD1, IDC_IP_SLD2, IDC_IP_SLD3, IDC_IP_SLD4, IDC_IP_SLD5, IDC_IP_SLD6, IDC_IP_SLD7, IDC_IP_SLD8, IDC_IP_SLD9, IDC_IP_SLD10    
};

static const int chkboxList[] = 
{
    IDC_IP_CHK1, IDC_IP_CHK2, IDC_IP_CHK3, IDC_IP_CHK4, IDC_IP_CHK5, IDC_IP_CHK6, IDC_IP_CHK7, IDC_IP_CHK8, IDC_IP_CHK9, IDC_IP_CHK10
};

static const int progbarList[] = 
{
    IDC_IP_PROGRESS1, IDC_IP_PROGRESS2, IDC_IP_PROGRESS3, IDC_IP_PROGRESS4, IDC_IP_PROGRESS5, IDC_IP_PROGRESS6, IDC_IP_PROGRESS7, IDC_IP_PROGRESS8, IDC_IP_PROGRESS9, IDC_IP_PROGRESS10
};

static const int scrollList[] = 
{
    IDC_IP_SCROLL1, IDC_IP_SCROLL2, IDC_IP_SCROLL3, IDC_IP_SCROLL4, IDC_IP_SCROLL5, IDC_IP_SCROLL6, IDC_IP_SCROLL7, IDC_IP_SCROLL8, IDC_IP_SCROLL9, IDC_IP_SCROLL10
};

static const int cboList[] = 
{
    IDC_IP_CBO1, IDC_IP_CBO2, IDC_IP_CBO3, IDC_IP_CBO4, IDC_IP_CBO5, IDC_IP_CBO6, IDC_IP_CBO7, IDC_IP_CBO8, IDC_IP_CBO9, IDC_IP_CBO10
};

static const int lstList[] = 
{
    IDC_IP_LIST1, IDC_IP_LIST2
};

int activeWindow = 0;

extern void PlatformDbgPrintf(const char *Format, ...);

void SetActWindow (int win_no)
{
    if (win_no >= 10) 
    {
        PlatformDbgPrintf ("Invalid Text Item no %d (<5)", win_no);
        return;
    }
    
    activeWindow = win_no;
    pMainDlg->m_dlgInterpWin[activeWindow].m_bWinClosed = FALSE;
}

void ResetWindow (int win_no)
{
    UINT32 i;

    if (win_no >= 5) 
    {
        PlatformDbgPrintf ("Invalid Text Item no %d (<5)", win_no);
        return;
    }
    
    for (i = 0; i < sizeof (buttonList) / 4; i++)
    {
        pMainDlg->m_dlgInterpWin[activeWindow].GetDlgItem (buttonList[i])->ShowWindow (SW_HIDE);
    }
    for (i = 0; i < sizeof (sliderList) / 4; i++)
    {
        pMainDlg->m_dlgInterpWin[activeWindow].GetDlgItem (sliderList[i])->ShowWindow (SW_HIDE);
    }
    for (i = 0; i < sizeof (chkboxList) / 4; i++)
    {
        pMainDlg->m_dlgInterpWin[activeWindow].GetDlgItem (chkboxList[i])->ShowWindow (SW_HIDE);
    }
    for (i = 0; i < sizeof (progbarList) / 4; i++)
    {
        pMainDlg->m_dlgInterpWin[activeWindow].GetDlgItem (progbarList[i])->ShowWindow (SW_HIDE);
    }
    for (i = 0; i < sizeof (scrollList) / 4; i++)
    {
        pMainDlg->m_dlgInterpWin[activeWindow].GetDlgItem (scrollList[i])->ShowWindow (SW_HIDE);
    }
    for (i = 0; i < sizeof (pMainDlg->m_dlgInterpWin[activeWindow].m_btnStatus) / 4; i++)
    {
        pMainDlg->m_dlgInterpWin[activeWindow].m_btnStatus[i] = 0;
    }
    for (i = 0; i < sizeof (editList) / 4; i++)
    {
        pMainDlg->m_dlgInterpWin[activeWindow].GetDlgItem (editList[i])->ShowWindow (SW_HIDE);  
    }
    for (i = 0; i < sizeof (staticList) / 4; i++)
    {
        pMainDlg->m_dlgInterpWin[activeWindow].GetDlgItem (staticList[i])->ShowWindow (SW_HIDE);
    }
    for (i = 0; i < sizeof (cboList) / 4; i++)
    {
        CComboBox *pL = (CComboBox*)pMainDlg->m_dlgInterpWin[activeWindow].GetDlgItem (cboList[i]);
        pL->ResetContent ();
        pL->ShowWindow (SW_HIDE);
    }
    for (i = 0; i < sizeof (lstList) / 4; i++)
    {
        CListCtrl *pL = (CListCtrl*)pMainDlg->m_dlgInterpWin[activeWindow].GetDlgItem (lstList[i]);
        int no, i;

        pL->DeleteAllItems ();
        if (pL->GetHeaderCtrl ())
        {
            no = pL->GetHeaderCtrl()->GetItemCount();
            for (i = 0; i <= no; i++)
            {
                pL->DeleteColumn (0);
            }
        }               
        pL->ShowWindow (SW_HIDE);
    }
}

void SetWindowSize (int xsize, int ysize)
{
    RECT rt;
    
    pMainDlg->m_dlgInterpWin[activeWindow].GetWindowRect (&rt);
    pMainDlg->m_dlgInterpWin[activeWindow].MoveWindow (rt.left, rt.top, xsize, ysize);
}

void SetWindowPos (int sx, int sy, int ex, int ey)
{
   pMainDlg->m_dlgInterpWin[activeWindow].MoveWindow (sx, sy, ex, ey);
}

void SetWindowTitle (char *str)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetWindowText (str);
}

void SetWindowView (int show_on)
{
    if (show_on)
    {
        pMainDlg->m_dlgInterpWin[activeWindow].m_bWinClosed = FALSE;
        pMainDlg->m_dlgInterpWin[activeWindow].ShowWindow (SW_SHOW);
    }
    else
    {
        pMainDlg->m_dlgInterpWin[activeWindow].ShowWindow (SW_HIDE);
    }
}

int GetWindowClosed (void)
{
    return pMainDlg->m_dlgInterpWin[activeWindow].m_bWinClosed;
}

void SelectFile (int open1_save0, char *file_name, char *ext_string, int buf_size)
{
    int ret, no = 0, i;
    CString filter;
    char *pExtList[16];
    char extAllString[128];
    char *ptr = extAllString;

    if (ext_string)
    {
        pExtList[no++] = ext_string++; 
        
        while (*ext_string)
        {
            if (*ext_string == ' ' || *ext_string == '\t') 
            {
                ext_string++;
                continue;
            }
                
            if (*ext_string == ',')
            {
                *ext_string = 0;
                ext_string++;
                if (*ext_string)
                {
                    pExtList[no++] = ext_string++; 
                    continue;
                }
                else
                {
                    break;
                }
            }
            ext_string++;
        }
    }

    for (i = 0; i < no; i++)
    {        
        ptr += sprintf (ptr, "*.%s;", pExtList[i]);
    }
    ptr[-1] = 0;
    
    filter.Format ("file (%s)|%s|", extAllString, extAllString);
    
    CFileDialog fileDlg (open1_save0, ext_string, file_name, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, filter, NULL);

    if (IDOK == fileDlg.DoModal ())
    {
        ret = _snprintf (file_name, buf_size - 1, "%s", (LPCTSTR)fileDlg.GetPathName());
        file_name[ret] = 0;
    }
    else
    {
        file_name[0] = 0;
    }
}

void CDlgInterpWindow::SetLabel (int no, int sx, int sy, int x_size, int y_size, char *caption)
{
    CStatic *btn;
    if (no > sizeof (staticList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Text Item no %d (<%d)", no, sizeof (staticList) / 4);
        return;
    }
    btn = (CStatic*)GetDlgItem (staticList[no]);
    btn->MoveWindow (sx, sy, x_size, y_size);
    btn->SetWindowText (caption);  
    btn->ShowWindow (SW_SHOW);
}

void CDlgInterpWindow::SetLabelText (int no, char *caption)
{
    CStatic *btn;
    if (no > sizeof (staticList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Text Item no %d (<%d)", no, sizeof (staticList) / 4);
        return;
    }
    btn = (CStatic*)GetDlgItem (staticList[no]);
    btn->SetWindowText (caption);  
}


void CDlgInterpWindow::SetButton (int no, int sx, int sy, int x_size, int y_size, char *caption)
{
    CButton *btn;
    if (no > sizeof (buttonList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Button Item no %d (<%d)", no, sizeof (buttonList) / 4);
        return;
    }    
    btn = (CButton*)GetDlgItem (buttonList[no]);
    btn->MoveWindow (sx, sy, x_size, y_size);
    btn->SetWindowText (caption);    
    btn->ShowWindow (SW_SHOW);    
}

int CDlgInterpWindow::GetButton (int no)
{
    int status;
    
    if (no > sizeof (buttonList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Button Item no %d (<%d)", no, sizeof (buttonList) / 4);
        return 0 ;
    } 

    status = m_btnStatus[no];
    m_btnStatus[no] = 0;
    return status;
}

void CDlgInterpWindow::SetCheckBox (int no, int sx, int sy, int x_size, int y_size, char *caption, int value)
{
    CButton *btn;
    if (no > sizeof (chkboxList) / 4) 
    {
        PlatformDbgPrintf ("Invalid CheckBox Item no %d (<%d)", no, sizeof (chkboxList) / 4);
        return;
    }      
    btn = (CButton*)GetDlgItem (chkboxList[no]);
    btn->MoveWindow (sx, sy, x_size, y_size);
    btn->SetWindowText (caption);    
    btn->SetCheck (value);
    btn->ShowWindow (SW_SHOW);    
}

int CDlgInterpWindow::GetCheckBox (int no)
{
    CButton *btn;
    if (no > sizeof (chkboxList) / 4) 
    {
        PlatformDbgPrintf ("Invalid CheckBox Item no %d (<%d)", no, sizeof (chkboxList) / 4);
        return 0;
    }      
    btn = (CButton*)GetDlgItem (chkboxList[no]);
    return btn->GetCheck ();
}

void CDlgInterpWindow::SetSlider (int no, int sx, int sy, int x_size, int y_size, int min, int max)
{
    CSliderCtrl *sld;
    if (no > sizeof (sliderList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Slider Item no %d (<%d)", no, sizeof (sliderList) / 4);
        return;
    }      
    sld = (CSliderCtrl*)GetDlgItem (sliderList[no]);
    sld->MoveWindow (sx, sy, x_size, y_size);
    sld->SetRange (min, max);
    sld->ShowWindow (SW_SHOW);    
}

int CDlgInterpWindow::GetSliderPos (int no)
{
    CSliderCtrl *sld;
    if (no > sizeof (sliderList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Slider Item no %d (<%d)", no, sizeof (sliderList) / 4);
        return 0;
    }     
    sld = (CSliderCtrl*)GetDlgItem (sliderList[no]);
    return sld->GetPos ();
}

void CDlgInterpWindow::SetSliderPos (int no, int pos)
{
    CSliderCtrl *sld;
    if (no > sizeof (sliderList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Slider Item no %d (<%d)", no, sizeof (sliderList) / 4);
        return;
    }     
    sld = (CSliderCtrl*)GetDlgItem (sliderList[no]);
    sld->SetPos (pos);
}

void CDlgInterpWindow::SetEdit (int no, int sx, int sy, int x_size, int y_size, char *default_string)
{
    CEdit *edit;
    if (no > sizeof (editList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Edit Item no %d (<%d)", no, sizeof (editList) / 4);
        return;
    }     
    edit = (CEdit*)GetDlgItem (editList[no]);
    edit->MoveWindow (sx, sy, x_size, y_size);
    edit->SetWindowText (default_string);
    edit->ShowWindow (SW_SHOW);  
}

void CDlgInterpWindow::GetEdit (int no, char *input, int max_size)
{
    CEdit *edit;
    if (no > sizeof (editList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Edit Item no %d (<%d)", no, sizeof (editList) / 4);
        return;
    }     
    edit = (CEdit*)GetDlgItem (editList[no]);
    edit->GetWindowText (input, max_size);
}

void CDlgInterpWindow::SetEditText (int no, char *text)
{
    CEdit *edit;
    if (no > sizeof (editList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Edit Item no %d (<%d)", no, sizeof (editList) / 4);
        return;
    }        
    edit = (CEdit*)GetDlgItem (editList[no]);
    edit->SetWindowText (text);
}


void CDlgInterpWindow::SetProgress (int no, int sx, int sy, int x_size, int y_size, int min, int max)
{
    CProgressCtrl *prog;
    if (no > sizeof (progbarList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Progress Item no %d (<%d)", no, sizeof (progbarList) / 4);
        return;
    }        
    prog = (CProgressCtrl*)GetDlgItem (progbarList[no]);
    prog->MoveWindow (sx, sy, x_size, y_size);
    prog->SetRange (min, max);
    prog->ShowWindow (SW_SHOW);    
}

int CDlgInterpWindow::GetProgressPos (int no)
{
    CProgressCtrl *prog;
    if (no > sizeof (progbarList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Progress Item no %d (<%d)", no, sizeof (progbarList) / 4);
        return 0;
    }     
    prog = (CProgressCtrl*)GetDlgItem (progbarList[no]);
    return prog->GetPos ();
}

void CDlgInterpWindow::SetProgressPos (int no, int pos)
{
    CProgressCtrl *prog;
    if (no > sizeof (progbarList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Progress Item no %d (<%d)", no, sizeof (progbarList) / 4);
        return;
    }     
    prog = (CProgressCtrl*)GetDlgItem (progbarList[no]);
    prog->SetPos (pos);
}

void CDlgInterpWindow::SetScrollBar (int no, int sx, int sy, int x_size, int y_size, int min, int max)
{
    CScrollBar *scr;
    if (no > sizeof (scrollList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Scrollbar Item no %d (<%d)", no, sizeof (scrollList) / 4);
        return;
    }        
    scr = (CScrollBar*)GetDlgItem (scrollList[no]);
    scr->MoveWindow (sx, sy, x_size, y_size);
    scr->SetScrollRange (min, max, TRUE);
    scr->ShowWindow (SW_SHOW);    
}

int CDlgInterpWindow::GetScrollBarPos (int no)
{
    CScrollBar *scr;
    if (no > sizeof (scrollList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Progress Item no %d (<%d)", no, sizeof (scrollList) / 4);
        return 0;
    }     
    scr = (CScrollBar*)GetDlgItem (scrollList[no]);
    return scr->GetScrollPos ();
}

void CDlgInterpWindow::SetScrollBarPos (int no, int pos)
{
    CScrollBar *scr;
    if (no > sizeof (scrollList) / 4) 
    {
        PlatformDbgPrintf ("Invalid Progress Item no %d (<%d)", no, sizeof (scrollList) / 4);
        return;
    }     
    scr = (CScrollBar*)GetDlgItem (scrollList[no]);
    scr->SetScrollPos (pos);
}

void CDlgInterpWindow::SetComboBox (int no, int sx, int sy, int x_size, int y_size, char **item_list, int item_no, int def_item_idx)
{
    CComboBox *pC;
    int       i;
    
    if (no > sizeof (cboList) / 4) 
    {
        PlatformDbgPrintf ("Invalid ComboBox Item no %d (<%d)", no, sizeof (cboList) / 4);
        return;
    }     
    pC = (CComboBox*)GetDlgItem (cboList[no]);
    for (i = 0; i < item_no; i++)
    {
        pC->AddString (item_list[i]);
    }
    if (def_item_idx >= item_no)
    {
        def_item_idx = 0;
    }
    pC->SetCurSel (def_item_idx);
    pC->MoveWindow (sx, sy, x_size, y_size);
    pC->ShowWindow (SW_SHOW);  
}

void CDlgInterpWindow::SetComboBoxSel (int no, int index)
{
    CComboBox *pC;
    
    if (no > sizeof (cboList) / 4) 
    {
        PlatformDbgPrintf ("Invalid ComboBox Item no %d (<%d)", no, sizeof (cboList) / 4);
        return;
    }     
    pC = (CComboBox*)GetDlgItem (cboList[no]);
    pC->SetCurSel (index);
}

int CDlgInterpWindow::GetComboBoxSel (int no)
{
    CComboBox *pC;
    
    if (no > sizeof (cboList) / 4) 
    {
        PlatformDbgPrintf ("Invalid ComboBox Item no %d (<%d)", no, sizeof (cboList) / 4);
        return 0 ;
    }     
    pC = (CComboBox*)GetDlgItem (cboList[no]);
    return pC->GetCurSel ();
}

void CDlgInterpWindow::ResetComboBox (int no)
{
    CComboBox *pC;
    
    if (no > sizeof (cboList) / 4) 
    {
        PlatformDbgPrintf ("Invalid ComboBox Item no %d (<%d)", no, sizeof (cboList) / 4);
        return;
    }     
    pC = (CComboBox*)GetDlgItem (cboList[no]);
    pC->ResetContent ();
}

void CDlgInterpWindow::SetListControl (int no, int sx, int sy, int x_size, int y_size, char **column_name, int *column_size, int column_no)
{
    CListCtrl *pL;
    int       i;
    
    if (no > sizeof (lstList) / 4) 
    {
        PlatformDbgPrintf ("Invalid ListControl Item no %d (<%d)", no, sizeof (lstList) / 4);
        return;
    }     
    pL = (CListCtrl*)GetDlgItem (lstList[no]);
    
    #define LVS_EX_DOUBLEBUFFER     0x00010000
    ListView_SetExtendedListViewStyle (pL->m_hWnd, LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
    
    for (i = 0; i < column_no; i++)
    {    
        pL->InsertColumn (i, column_name[i], LVCFMT_LEFT, column_size[i]);    
    }

    pL->MoveWindow (sx, sy, x_size, y_size);
    pL->ShowWindow (SW_SHOW);  
}

void CDlgInterpWindow::AddListControl (int no, int row_no, char *row_name)
{
    CListCtrl *pL;
    
    if (no > sizeof (lstList) / 4) 
    {
        PlatformDbgPrintf ("Invalid ListControl Item no %d (<%d)", no, sizeof (lstList) / 4);
        return;
    }     
    pL = (CListCtrl*)GetDlgItem (lstList[no]);
    pL->InsertItem (row_no, row_name);
}

void CDlgInterpWindow::RemoveListControl (int no, int row_no)
{
    CListCtrl *pL;
    
    if (no > sizeof (lstList) / 4) 
    {
        PlatformDbgPrintf ("Invalid ListControl Item no %d (<%d)", no, sizeof (lstList) / 4);
        return;
    }     
    pL = (CListCtrl*)GetDlgItem (lstList[no]);
    pL->DeleteItem (row_no);
}

void CDlgInterpWindow::SetListControlText (int no, int row_no, int column_no, char *text)
{
    CListCtrl *pL;
    
    if (no > sizeof (lstList) / 4) 
    {
        PlatformDbgPrintf ("Invalid ListControl Item no %d (<%d)", no, sizeof (lstList) / 4);
        return;
    }     
    pL = (CListCtrl*)GetDlgItem (lstList[no]);
    pL->SetItemText (row_no, column_no, text);
}

const char *CDlgInterpWindow::GetListControlText (int no, int row_no, int column_no)
{
    CListCtrl *pL;
    
    if (no > sizeof (lstList) / 4) 
    {
        PlatformDbgPrintf ("Invalid ListControl Item no %d (<%d)", no, sizeof (lstList) / 4);
        return 0;
    }     
    pL = (CListCtrl*)GetDlgItem (lstList[no]);
    return (LPCTSTR)pL->GetItemText (row_no, column_no);
}

int CDlgInterpWindow::GetListControlSel (int no)
{
    CListCtrl *pL;
    
    if (no > sizeof (lstList) / 4) 
    {
        PlatformDbgPrintf ("Invalid ListControl Item no %d (<%d)", no, sizeof (lstList) / 4);
        return 0;
    }     
    pL = (CListCtrl*)GetDlgItem (lstList[no]);
    return pL->GetSelectionMark ();
}

void CDlgInterpWindow::ResetListControl (int no)
{
    CListCtrl *pL;
    
    if (no > sizeof (lstList) / 4) 
    {
        PlatformDbgPrintf ("Invalid ListControl Item no %d (<%d)", no, sizeof (lstList) / 4);
        return;
    }     
    pL = (CListCtrl*)GetDlgItem (lstList[no]);
    pL->DeleteAllItems ();
}

int CDlgInterpWindow::GetKey (void)
{
    int key = m_key;
    m_key = 0;
    return key;
}

void CDlgInterpWindow::OnIpBtn1() 
{
	m_btnStatus[0] = 1;
}

void CDlgInterpWindow::OnIpBtn2() 
{
	m_btnStatus[1] = 1;
}

void CDlgInterpWindow::OnIpBtn3() 
{
	m_btnStatus[2] = 1;
}

void CDlgInterpWindow::OnIpBtn4() 
{
	m_btnStatus[3] = 1;
}

void CDlgInterpWindow::OnIpBtn5() 
{
	m_btnStatus[4] = 1;
}

void CDlgInterpWindow::OnIpBtn10() 
{
	m_btnStatus[9] = 1;
}

void CDlgInterpWindow::OnIpBtn9() 
{
	m_btnStatus[8] = 1;
}

void CDlgInterpWindow::OnIpBtn8() 
{
	m_btnStatus[7] = 1;
}

void CDlgInterpWindow::OnIpBtn6() 
{
	m_btnStatus[5] = 1;
}

void CDlgInterpWindow::OnIpBtn7() 
{
	m_btnStatus[6] = 1;
}

BOOL CDlgInterpWindow::PreTranslateMessage(MSG* pMsg) 
{
    switch (pMsg->message)
    {
    case WM_KEYDOWN:        
    case WM_KEYUP:
        m_key = pMsg->wParam;
        if (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_ESCAPE)
        {
            return FALSE;
        }
        break;
    } 

	return CDialog::PreTranslateMessage(pMsg);
}

void CDlgInterpWindow::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) 
{
    int curPos, min, max, step;

    pScrollBar->GetScrollRange(&min, &max);
    curPos = pScrollBar->GetScrollPos();
    step = (max - min) / 10;

    switch (nSBCode)
    {
    case SB_THUMBTRACK:
        curPos = nPos;        
        break;

    case SB_PAGELEFT:
		if (curPos > min+step) curPos -= step;
		break;

	case SB_PAGERIGHT:     
        if (curPos < max-step) curPos += step;
        break;

    case SB_LINELEFT:      
		if (curPos > min) curPos--;
		break;

	case SB_LINERIGHT:   
		if (curPos < max) curPos++;
		break;
    }
    pScrollBar->SetScrollPos (curPos);

	CDialog::OnHScroll(nSBCode, nPos, pScrollBar);
}

void CDlgInterpWindow::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) 
{	
	CDialog::OnVScroll(nSBCode, nPos, pScrollBar);
}

void CDlgInterpWindow::OnClose() 
{
    m_bWinClosed = TRUE;
	
	CDialog::OnClose();
}
