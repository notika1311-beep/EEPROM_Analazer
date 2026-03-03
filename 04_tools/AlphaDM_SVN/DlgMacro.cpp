// DlgMacro.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgMacro.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgMacro dialog

extern CR2DDlg *pMainDlg;

CDlgMacro::CDlgMacro(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgMacro::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgMacro)
		// NOTE: the ClassWizard will add member initialization here
		m_hThread = NULL;
        m_macroFile = "";
	//}}AFX_DATA_INIT
}


void CDlgMacro::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgMacro)
	DDX_Control(pDX, IDC_LIST_MACRO, m_lstMacro);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgMacro, CDialog)
	//{{AFX_MSG_MAP(CDlgMacro)
	ON_NOTIFY(LVN_GETDISPINFO, IDC_LIST_MACRO, OnGetdispinfoListMacro)
	ON_WM_DESTROY()
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_MACRO, OnDblclkListMacro)
	ON_NOTIFY(NM_CLICK, IDC_LIST_MACRO, OnClickListMacro)
	ON_BN_CLICKED(IDC_BTN_MODIFY, OnBtnModify)
	ON_BN_CLICKED(IDC_BTN_ADD, OnBtnAdd)
	ON_BN_CLICKED(IDC_BTN_REMOVE, OnBtnRemove)
	ON_WM_SIZE()
#if defined(INC_TERMINAL) // [LV]TERMINAL
	ON_BN_CLICKED(IDC_CHK_TERMINALOUT, OnChkTerminalout)
#endif
	ON_BN_CLICKED(IDC_CHK_DM_OUT, OnChkDmOut)
	ON_WM_CLOSE()
	ON_WM_TIMER()
	ON_BN_CLICKED(IDC_BTN_STOP, OnBtnStop)
	ON_BN_CLICKED(IDC_BTN_UP, OnBtnUp)
	ON_BN_CLICKED(IDC_BTN_DOWN, OnBtnDown)
	ON_NOTIFY(LVN_KEYDOWN, IDC_LIST_MACRO, OnKeydownListMacro)
	ON_BN_CLICKED(IDC_BTN_RUN, OnBtnRun)
	ON_BN_CLICKED(IDC_BTN_LOAD, OnBtnLoad)
	ON_BN_CLICKED(IDC_BTN_SAVE, OnBtnSave)
	ON_BN_CLICKED(IDC_BTN_CLEAR, OnBtnClear)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgMacro message handlers

void CDlgMacro::LoadMacro (char *file)
{
    FILE    *fp;
    char    buff[4096], *fn;
    MACRO   macro;

    if (!file || !file[0])
    {
        sprintf (buff, "%smacro\\default.adm", (LPCTSTR)pMainDlg->m_appPath);
        fn = buff;
    }
    else
    {
        fn = file;
    }

    fp = fopen (fn, "r");
    if (!fp)
    {
        sprintf (buff, "File Open Error: %s", file);
        AfxMessageBox (buff);
        return;
    }

    m_macroList.clear ();

    while (!feof (fp))
    {
        buff[0] = 0;
        fgets (buff, sizeof (buff), fp);
        
        if (buff[0] == '#')
        {            
            memset (&macro, 0x00, sizeof (macro));
            StrnCpyWithoutCrLf (macro.desc, &buff[1], sizeof (macro.desc)-1);
           
        }
        else if (buff[0] == '>')
        {
            char *tok;

            tok = strtok (&buff[1], ",");            
            if (tok && tok[0])
            {
                macro.nextItemNo = atoi (tok);
            }
        }
        else if (buff[0] == '?')
        {
            char *tok;

            tok = strtok (&buff[1], ",");
            if (tok && tok[0])
            {
                macro.repeatNo = atoi (tok);
                tok = strtok (NULL, ",");
                if (tok && tok[0])
                {
                    macro.interval = atoi (tok);
                    tok = strtok (NULL, ",");
                    if (tok && tok[0])
                    {
                        StrnCpyWithoutCrLf (macro.rxString, tok, sizeof (macro.rxString)-1);
                    }
                }
            }
        }        
        else if (buff[0] == ':')
        {
            StrnCpyWithoutCrLf (macro.macro, &buff[1], sizeof (macro.macro)-1);
            m_macroList.push_back (macro);
        }
    }

    fclose (fp);

    m_lstMacro.SetItemCount (m_macroList.size ());
    m_bChanged = FALSE;
}

void CDlgMacro::SaveMacro (char *file)
{
    FILE    *fp;
    char    *fn, buff[512];
    UINT32  i;

    if (!m_bChanged) return;

    if (!file || !file[0])
    {
        sprintf (buff, "%smacro\\default.adm", (LPCTSTR)pMainDlg->m_appPath);
        fn = buff;
    }
    else
    {
        fn = file;
    }

    fp = fopen (fn, "w");
    if (!fp) return;

    for (i = 0; i < m_macroList.size (); i++)
    {
        fprintf (fp, "#%s\n", m_macroList[i].desc);
        fprintf (fp, ">%d,\n", m_macroList[i].nextItemNo);
        fprintf (fp, "?%d,%d,%s\n", m_macroList[i].repeatNo, m_macroList[i].interval, m_macroList[i].rxString);
        fprintf (fp, ":%s\n", m_macroList[i].macro);
    }

    fclose (fp);
}

void CDlgMacro::OnGetdispinfoListMacro(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_DISPINFO* pDispInfo = (LV_DISPINFO*)pNMHDR;
    
    MACRO *mac;

	LV_ITEM* pItem= &(pDispInfo)->item;
    
    int itemid = pItem->iItem;

    mac = &m_macroList[itemid];

    if (pItem->mask & LVIF_TEXT)
    {
        CString text ="";
		
        switch (pItem->iSubItem)
        {
        case 0: /* no */
            text.Format ("%d", itemid+1);
            break; 

        case 1: /* desc */
            text.Format ("%s", mac->desc);
            break; 

        case 2: /* macro */
            text.Format ("%s", mac->macro);
            break; 

        case 3:
            text.Format ("%d", mac->nextItemNo);
            break; 

        case 4:
            text.Format ("%d", mac->repeatNo);
            break; 

        case 5:
            text.Format ("%d", mac->interval);
            break; 

        case 6:
            text.Format ("%s", mac->rxString);
            break; 
            
        }
		
        lstrcpyn (pItem->pszText, text, pItem->cchTextMax);
    }
	
	*pResult = 0;
}

BOOL CDlgMacro::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
#define LVS_EX_DOUBLEBUFFER     0x00010000
    
    ListView_SetExtendedListViewStyle (m_lstMacro.m_hWnd, LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);

#if defined(INC_MACRO) // [LV]MACRO
    m_bTermOut = pMainDlg->m_macroOut;
#endif

#if defined(INC_TERMINAL) // [LV]TERMINAL
    if (m_bTermOut)
    {
        SET_ITEM (IDC_CHK_TERMINALOUT, 1);    
    }
    else
    {
        SET_ITEM (IDC_CHK_DM_OUT, 1);    
    }
#else
    SET_ITEM_ENA (IDC_CHK_TERMINALOUT, FALSE);
    SET_ITEM (IDC_CHK_DM_OUT, BST_CHECKED);
#endif

    m_lstMacro.SetColorMode (LM_STRIPE, this);
    m_lstMacro.InsertColumn (0, "No",LVCFMT_LEFT,40);    
    m_lstMacro.InsertColumn (1, "Description",LVCFMT_LEFT,180);
    m_lstMacro.InsertColumn (2, "Macro String",LVCFMT_LEFT,200);    
    m_lstMacro.InsertColumn (3, "Next Item",LVCFMT_LEFT,60);        
    m_lstMacro.InsertColumn (4, "Repeat No",LVCFMT_LEFT,60);    
    m_lstMacro.InsertColumn (5, "Delay",LVCFMT_LEFT,60);    
    m_lstMacro.InsertColumn (6, "Wait String",LVCFMT_LEFT,200);    

    LoadMacro ((char*)(LPCTSTR)m_macroFile);    

    PostMessage (WM_SIZE, 0, 0);
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgMacro::OnDestroy() 
{
	CDialog::OnDestroy();

    SaveMacro ((char*)(LPCTSTR)m_macroFile);
    m_macroList.clear ();
}

void CDlgMacro::EnableControl (BOOL bThreadRun)
{
    GetDlgItem(IDC_BTN_STOP)->EnableWindow (bThreadRun);
    GetDlgItem(IDC_BTN_ADD)->EnableWindow (!bThreadRun);
    GetDlgItem(IDC_BTN_REMOVE)->EnableWindow (!bThreadRun);
    GetDlgItem(IDC_BTN_MODIFY)->EnableWindow (!bThreadRun);
    GetDlgItem(IDC_BTN_CLEAR)->EnableWindow (!bThreadRun);
    GetDlgItem(IDC_BTN_RUN)->EnableWindow (!bThreadRun);
    GetDlgItem(IDC_BTN_LOAD)->EnableWindow (!bThreadRun);
}

UINT MacroThread (LPVOID lparam)
{
    CDlgMacro *pDlg = (CDlgMacro*)lparam;
    char *str, num[3];
    char temp[4096], *out;
    UINT32 curLine;
    
    num[2] = 0;
    
    
    while (pDlg->m_bThreadRun)
    {
        str = pDlg->m_curMacro.macro;
        out = temp;

        while (*str)
        {
            if (*str == '\\' && *(str+1) == 'x')
            {
                str += 2;                
                num[0] = *str++;
                num[1] = *str++;
                *out++ = pMainDlg->StrToHex (num);
            }
            else
            {
                *out++ = *str++;
            }
        }

        if (pDlg->m_bTermOut)
        {
#if defined(INC_TERMINAL) // [LV]TERMINAL
            curLine = pMainDlg->m_dlgTerm.m_termMsgList.size ();
            pMainDlg->ShellProc (FALSE, temp, out - temp);
#endif
        }
        else
        {
            curLine = pMainDlg->m_mdpMsgInfoList.size ();            
            pMainDlg->ShellProc (TRUE, temp, out - temp);
        }
        
        
        if (pDlg->m_curMacro.rxString[0])
        {
            char    temp[256];
            
            while (1)
            {
                if (!pDlg->m_bThreadRun)
                {
                    goto complete;
                }
                
                temp[0] = 0;
                
                if (pDlg->m_bTermOut)
                {
#if defined(INC_TERMINAL) // [LV]TERMINAL
                    if (curLine < pMainDlg->m_dlgTerm.m_termMsgList.size ()) 
                    {
                        strcpy (temp, pMainDlg->m_dlgTerm.m_termMsgList[curLine].str);
                        curLine++;                                
                    }
#endif
                }
                else
                {
                    if (curLine < pMainDlg->m_mdpMsgInfoList.size ()) 
                    {
                        pMainDlg->GetMdpData (temp, curLine);
                        curLine++;
                    }                            
                }
                if (temp[0])
                {
                    if (strstr (temp, pDlg->m_curMacro.rxString))
                    {
                        break;
                    }
                }
                Sleep (10);
            }                
        }        

        if (pDlg->m_curMacro.interval)
        {
            Sleep (pDlg->m_curMacro.interval);
        }
        
        if (pDlg->m_curMacro.repeatNo)
        {
            pDlg->m_curMacro.repeatNo--;
            sprintf (temp, "(%d)", pDlg->m_curMacro.repeatNo);
            ((CButton*)pDlg->GetDlgItem (IDC_LB_REMAIN_CNT))->SetWindowText (temp);                        
            continue;
        }
        else if (pDlg->m_curMacro.nextItemNo)
        {
            pDlg->m_curMacroColor = 0;
            pDlg->m_lstMacro.Update (pDlg->m_curMacroNo);             
            pDlg->m_curMacroNo = pDlg->m_curMacro.nextItemNo-1;
            pDlg->m_curMacro = pDlg->m_macroList[pDlg->m_curMacroNo];
            continue;
        }
complete:        
        pDlg->m_bThreadRun = FALSE;
        pDlg->KillTimer (1);
        pDlg->m_curMacroColor = 0;
        pDlg->m_lstMacro.Update (pDlg->m_curMacroNo);            
        pDlg->EnableControl (FALSE);
    }
    
    pDlg->m_hThread = NULL;
    
    return 0;
}

void CDlgMacro::UpdateControl (int i)
{
    char buff[4096];
    
    i = m_lstMacro.GetSelectionMark();
    if (i < 0) return;
    SET_TEXT (IDC_EDIT_DESC, m_macroList[i].desc);
    SET_TEXT (IDC_EDIT_MACRO, m_macroList[i].macro);    	
    sprintf (buff, "%d", m_macroList[i].repeatNo);
    SET_TEXT (IDC_EDIT_REPEAT_NO, buff);  
    sprintf (buff, "%d", m_macroList[i].interval);
    SET_TEXT (IDC_EDIT_REPEAT_INTERVAL, buff);  
    SET_TEXT (IDC_EDIT_REPEAT_STRING, m_macroList[i].rxString);
    
    sprintf (buff, "%d", m_macroList[i].nextItemNo);
    SET_TEXT (IDC_EDIT_NEXT_ITEM_NO, buff);  
}

void CDlgMacro::Run (void)
{
    int  i;
    
    i = m_lstMacro.GetSelectionMark();
    
    if (i >= 0)
    {         
        if (m_hThread)
        {
            StopThread ();
        }

        EnableControl (TRUE);
                
        UpdateControl (i);
        m_curMacroNo = i;
        m_curMacro = m_macroList[i];
        m_curMacroColor = TRUE;
        m_bThreadRun = TRUE;
        SetTimer (1, 250, NULL);
        m_hThread = AfxBeginThread (MacroThread, this, THREAD_PRIORITY_NORMAL);
    }
}

void CDlgMacro::OnDblclkListMacro(NMHDR* pNMHDR, LRESULT* pResult) 
{
    Run ();    
	*pResult = 0;
}

#if defined(INC_TERMINAL) // [LV]TERMINAL
void CDlgMacro::OnChkTerminalout() 
{
    m_bTermOut = GET_ITEM (IDC_CHK_TERMINALOUT);	
    SET_ITEM (IDC_CHK_DM_OUT, !m_bTermOut);
#if defined(INC_MACRO) // [LV]MACRO
    pMainDlg->m_macroOut = m_bTermOut;
#endif
}
#endif

void CDlgMacro::OnClickListMacro(NMHDR* pNMHDR, LRESULT* pResult) 
{
    UpdateControl (m_lstMacro.GetSelectionMark());
	*pResult = 0;
}

void CDlgMacro::ItemUpdate (void)
{
    char buff[4096];
    int  i;
    i = m_lstMacro.GetSelectionMark();
    if (i < 0) return;

    GET_TEXT (IDC_EDIT_DESC, buff);
    strncpy (m_macroList[i].desc, buff, sizeof (m_macroList[i].desc)-1);
    m_macroList[i].desc[sizeof (m_macroList[i].desc)-1] = 0;
    
    GET_TEXT (IDC_EDIT_MACRO, buff);  
    strncpy (m_macroList[i].macro, buff, sizeof (m_macroList[i].macro)-1);
    m_macroList[i].macro[sizeof (m_macroList[i].macro)-1] = 0;        

    GET_TEXT (IDC_EDIT_REPEAT_NO, buff);  
    m_macroList[i].repeatNo = atoi (buff);

    GET_TEXT (IDC_EDIT_REPEAT_INTERVAL, buff);  
    m_macroList[i].interval = atoi (buff);

    GET_TEXT (IDC_EDIT_REPEAT_STRING, buff);  
    strncpy (m_macroList[i].rxString, buff, sizeof (m_macroList[i].rxString)-1);
    m_macroList[i].rxString[sizeof (m_macroList[i].rxString)-1] = 0;        

    GET_TEXT (IDC_EDIT_NEXT_ITEM_NO, buff);  
    m_macroList[i].nextItemNo = atoi (buff);    

    m_bChanged = TRUE;
    m_lstMacro.Invalidate ();
}

void CDlgMacro::OnBtnModify() 
{
    ItemUpdate ();
}

void CDlgMacro::OnBtnAdd() 
{
    MACRO macro;
    char  buff[4096];
    int   idx = m_lstMacro.GetSelectionMark();
    
    GET_TEXT (IDC_EDIT_DESC, macro.desc);    
    GET_TEXT (IDC_EDIT_MACRO, macro.macro);
    GET_TEXT (IDC_EDIT_REPEAT_NO, buff);  
    macro.repeatNo = atoi (buff);    
    GET_TEXT (IDC_EDIT_REPEAT_INTERVAL, buff); 
    macro.interval = atoi (buff);
    GET_TEXT (IDC_EDIT_REPEAT_STRING, macro.rxString);  
    GET_TEXT (IDC_EDIT_NEXT_ITEM_NO, buff);  
    macro.nextItemNo = atoi (buff); 

    if (idx < 0)
    {
        m_macroList.push_back (macro);
    }
    else
    {
        m_macroList.insert (m_macroList.begin()+idx, macro);
    }
    m_lstMacro.SetItemCount (m_macroList.size ());
    m_bChanged = TRUE;
}

void CDlgMacro::ItemDelete (void)
{
    int  i, bEnd = 0;
    
    i = m_lstMacro.GetSelectionMark();
    if (i < 0) return;

    if (m_macroList.size () > 1)
    {
        bEnd = m_macroList.size () == (i+1);
        m_macroList.erase (m_macroList.begin()+i);
    }
    else
    {
        m_macroList.clear ();
    }
    m_lstMacro.SetItemCount (m_macroList.size ());
    if (bEnd)
    {
        i = m_macroList.size () - 1;
        m_lstMacro.SetSelectionMark (i);
        m_lstMacro.SetItemState (i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        m_lstMacro.EnsureVisible (i, TRUE);          
    }
    
    m_bChanged = TRUE;  
}

void CDlgMacro::OnBtnRemove() 
{
    ItemDelete ();   
}

void CDlgMacro::OnSizing (void)
{
    int     wid, temp, i;
    RECT    rt0, rt, rt2;

    GetClientRect (&rt);        
    if (rt.right < 630) rt.right = 630;
    
    rt0 = rt;
    rt.top += 110;
    GetDlgItem(IDC_LIST_MACRO)->MoveWindow (&rt); 

    m_lstMacro.GetClientRect (&rt);    
    wid = rt.right-rt.left-m_lstMacro.GetColumnWidth(0)-m_lstMacro.GetColumnWidth(1);

    temp = 0;
    for (i = 2; i <= 6; i++)    
    {
        temp += m_lstMacro.GetColumnWidth(i);
    }
    for (i = 2; i <= 6; i++)
    {
        m_lstMacro.SetColumnWidth (i, m_lstMacro.GetColumnWidth(i) * wid / temp);		
    }

    GetDlgItem (IDC_EDIT_DESC)->GetWindowRect (&rt2);
    ScreenToClient (&rt2);
    rt2.right = rt0.right - 185;
    GetDlgItem(IDC_EDIT_DESC)->MoveWindow (&rt2); 
 
    GetDlgItem (IDC_EDIT_MACRO)->GetWindowRect (&rt2);
    ScreenToClient (&rt2);
    rt2.right = rt0.right - 185;
    GetDlgItem(IDC_EDIT_MACRO)->MoveWindow (&rt2);     

    GetDlgItem (IDC_BTN_UP)->GetWindowRect (&rt2);
    ScreenToClient (&rt2);
    wid = (rt2.right-rt2.left);
    rt2.left = rt0.right - wid - 135;
    rt2.right = rt2.left + wid;
    GetDlgItem(IDC_BTN_UP)->MoveWindow (&rt2);     

    GetDlgItem (IDC_BTN_DOWN)->GetWindowRect (&rt2);
    ScreenToClient (&rt2);
    wid = (rt2.right-rt2.left);
    rt2.left = rt0.right - wid - 135;
    rt2.right = rt2.left + wid;
    GetDlgItem(IDC_BTN_DOWN)->MoveWindow (&rt2);  
    
    GetDlgItem (IDC_BTN_ADD)->GetWindowRect (&rt2);
    ScreenToClient (&rt2);
    wid = (rt2.right-rt2.left);
    rt2.left = rt0.right - wid - 70;
    rt2.right = rt2.left + wid;
    GetDlgItem(IDC_BTN_ADD)->MoveWindow (&rt2); 

    GetDlgItem (IDC_BTN_REMOVE)->GetWindowRect (&rt2);
    ScreenToClient (&rt2);
    wid = (rt2.right-rt2.left);
    rt2.left = rt0.right - wid - 70;
    rt2.right = rt2.left + wid;
    GetDlgItem(IDC_BTN_REMOVE)->MoveWindow (&rt2); 

    GetDlgItem (IDC_BTN_MODIFY)->GetWindowRect (&rt2);
    ScreenToClient (&rt2);
    wid = (rt2.right-rt2.left);
    rt2.left = rt0.right - wid - 70;
    rt2.right = rt2.left + wid;
    GetDlgItem(IDC_BTN_MODIFY)->MoveWindow (&rt2); 

    GetDlgItem (IDC_BTN_CLEAR)->GetWindowRect (&rt2);
    ScreenToClient (&rt2);
    wid = (rt2.right-rt2.left);
    rt2.left = rt0.right - wid - 70;
    rt2.right = rt2.left + wid;
    GetDlgItem(IDC_BTN_CLEAR)->MoveWindow (&rt2);    
     
    GetDlgItem (IDC_BTN_RUN)->GetWindowRect (&rt2);
    ScreenToClient (&rt2);
    wid = (rt2.right-rt2.left);
    rt2.left = rt0.right - wid - 5;
    rt2.right = rt2.left + wid;
    GetDlgItem(IDC_BTN_RUN)->MoveWindow (&rt2); 

    GetDlgItem (IDC_BTN_STOP)->GetWindowRect (&rt2);
    ScreenToClient (&rt2);
    wid = (rt2.right-rt2.left);
    rt2.left = rt0.right - wid - 5;
    rt2.right = rt2.left + wid;
    GetDlgItem(IDC_BTN_STOP)->MoveWindow (&rt2);     
    
    GetDlgItem (IDC_BTN_LOAD)->GetWindowRect (&rt2);
    ScreenToClient (&rt2);
    wid = (rt2.right-rt2.left);
    rt2.left = rt0.right - wid - 5;
    rt2.right = rt2.left + wid;
    GetDlgItem(IDC_BTN_LOAD)->MoveWindow (&rt2); 

    GetDlgItem (IDC_BTN_SAVE)->GetWindowRect (&rt2);
    ScreenToClient (&rt2);
    wid = (rt2.right-rt2.left);
    rt2.left = rt0.right - wid - 5;
    rt2.right = rt2.left + wid;
    GetDlgItem(IDC_BTN_SAVE)->MoveWindow (&rt2);      
}

void CDlgMacro::OnSize(UINT nType, int cx, int cy) 
{
	CDialog::OnSize(nType, cx, cy);
    
    if (!IsWindowVisible())
    {
        return;
    }

    OnSizing ();  
}

void CDlgMacro::OnChkDmOut() 
{
    m_bTermOut = !GET_ITEM (IDC_CHK_DM_OUT);		
    SET_ITEM (IDC_CHK_TERMINALOUT, m_bTermOut);    
#if defined(INC_MACRO) // [LV]MACRO
    pMainDlg->m_macroOut = m_bTermOut;
#endif
}

void CDlgMacro::OnClose() 
{
    StopThread ();
    
 	pMainDlg->PostMessage (WM_CLOSE_MACRO, 0, (long)this);
    
	CDialog::OnClose();
}

void CDlgMacro::OnTimer(UINT nIDEvent) 
{
	switch (nIDEvent)
	{
    case 1:
        m_curMacroColor = !m_curMacroColor;
        m_lstMacro.Update (m_curMacroNo);
        break;
        
    default: 
        break;
	}
	
	CDialog::OnTimer(nIDEvent);
}

void CDlgMacro::StopThread (void)
{
    DWORD dwExitCode;       
        
    if (m_hThread)
    {
        KillTimer (1);
        m_curMacroColor = 0;
        m_lstMacro.Update (m_curMacroNo);            
        EnableControl (FALSE);
        m_bThreadRun = FALSE;
        Sleep (10);
        
        if (m_hThread)
        {
            GetExitCodeThread (m_hThread->m_hThread, &dwExitCode);
            if (dwExitCode == STILL_ACTIVE)
            {            
                TerminateThread (m_hThread->m_hThread, dwExitCode);
            }
            m_hThread = NULL;
        }        
    }
}

void CDlgMacro::OnBtnStop() 
{    
    StopThread ();
    EnableControl (FALSE);
}

void CDlgMacro::OnBtnUp() 
{
    int     idx = m_lstMacro.GetSelectionMark();
    MACRO   macro;
        
    if (idx < 1) return;

    macro = m_macroList[idx];
    m_macroList[idx] = m_macroList[idx-1];
    m_macroList[idx-1] = macro;    	
    
    m_lstMacro.SetSelectionMark (idx-1);
    m_lstMacro.SetItemState (idx-1, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    m_lstMacro.EnsureVisible (idx-1, TRUE);    

    m_lstMacro.Invalidate ();    
}

void CDlgMacro::OnBtnDown() 
{
    int     idx = m_lstMacro.GetSelectionMark();
    MACRO   macro;        
    if (idx < 0) return;

    macro = m_macroList[idx];
    m_macroList[idx] = m_macroList[idx+1];
    m_macroList[idx+1] = macro;      
    
    m_lstMacro.SetSelectionMark (idx+1);
    m_lstMacro.SetItemState (idx+1, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    m_lstMacro.EnsureVisible (idx+1, TRUE);      

    m_lstMacro.Invalidate ();    
}


void CDlgMacro::OnKeydownListMacro(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_KEYDOWN* pLVKeyDow = (LV_KEYDOWN*)pNMHDR;

    int  i;
    
    switch (pLVKeyDow->wVKey)
    {            
    case VK_HOME:
    case VK_END:
        i = m_lstMacro.GetSelectionMark();
        if (i >= 0)
        {
            UpdateControl (i);
            GetDlgItem(IDC_LIST_MACRO)->SetFocus ();
        }
        break;

    case VK_DELETE:
        ItemDelete ();
        break;            
    }    
	
	*pResult = 0;
}

BOOL CDlgMacro::PreTranslateMessage(MSG* pMsg) 
{    
    int  i;
    
    switch (pMsg->message)
    {
    case WM_KEYUP:
        switch (pMsg->wParam)
        {
        case VK_ESCAPE: 
            return FALSE;
            
        case VK_RETURN:
            ItemUpdate ();
            return FALSE;

        case VK_UP:
        case VK_DOWN:    
        case VK_PRIOR:
        case VK_NEXT:
            i = m_lstMacro.GetSelectionMark();
            if (i >= 0)
            {
                UpdateControl (i);
                GetDlgItem(IDC_LIST_MACRO)->SetFocus ();
            }
            break;
        }
    
    case WM_KEYDOWN:
        if (pMsg->wParam == VK_ESCAPE || pMsg->wParam == VK_RETURN)
        {
            return FALSE;
        }
    } 
    
    return CDialog::PreTranslateMessage(pMsg);
}


void CDlgMacro::OnBtnRun() 
{
    Run ();	
}

void CDlgMacro::OnBtnLoad() 
{
	CString file;
    char szFilter[] = "AlphaDM Macro file (*.adm)|*.adm||";

    if (m_macroFile == "")
    {
        file.Format ("%smacro\\*.adm", pMainDlg->m_appPath);  
    }
    else
    {
        file = m_macroFile;
    }
    
    CFileDialog fileDlg (TRUE, "adm", file, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

    if (IDOK == fileDlg.DoModal ())
    {
        file = fileDlg.GetPathName ();        
    }
    else
    {
        return;
    }

    m_macroFile = file;
#if defined(INC_MACRO) // [LV]MACRO
    pMainDlg->m_macroFile = m_macroFile;
#endif
    LoadMacro ((char*)(LPCTSTR)file);
}

void CDlgMacro::OnBtnSave() 
{
    CString file;
    char szFilter[] = "AlphaDM Macro file (*.adm)|*.adm||";

    if (m_macroFile == "")
    {
        file.Format ("%smacro\\*.adm", pMainDlg->m_appPath);  
    }
    else
    {
        file = m_macroFile;
    }
    
    CFileDialog fileDlg (FALSE, "adm", file, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

    if (IDOK == fileDlg.DoModal ())
    {
        file = fileDlg.GetPathName ();        
    }
    else
    {
        return;
    }

    m_macroFile = file;
#if defined(INC_MACRO) // [LV]MACRO
    pMainDlg->m_macroFile = m_macroFile;
#endif
    SaveMacro ((char*)(LPCTSTR)file);	
}

void CDlgMacro::OnBtnClear() 
{
	m_macroList.clear ();
    m_lstMacro.SetItemCount (0);
    m_lstMacro.Invalidate ();
    m_bChanged = TRUE;
}
