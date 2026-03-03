// DlgTerm.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgTerm.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgTerm dialog

extern CR2DDlg *pMainDlg;

CDlgTerm::CDlgTerm(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgTerm::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgTerm)
	m_termInput = _T("");
    m_bBinMode = FALSE;
    m_bCr = TRUE;
    m_bLf = TRUE;
	//}}AFX_DATA_INIT
}


void CDlgTerm::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgTerm)
	DDX_Control(pDX, IDC_CBO_BAUDRATE, m_cboBaudRate);
	DDX_Control(pDX, IDC_LIST_TERM, m_lstTerm);
	DDX_Text(pDX, IDC_EDIT_SEND_STRING, m_termInput);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgTerm, CDialog)
	//{{AFX_MSG_MAP(CDlgTerm)
	ON_WM_TIMER()
	ON_NOTIFY(LVN_GETDISPINFO, IDC_LIST_TERM, OnGetdispinfoListTerm)
	ON_WM_DESTROY()
	ON_WM_CLOSE()
	ON_WM_SIZE()
	ON_NOTIFY(NM_CLICK, IDC_LIST_TERM, OnClickListTerm)
	ON_CBN_SELCHANGE(IDC_CBO_BAUDRATE, OnSelchangeCboBaudrate)
	ON_BN_CLICKED(IDC_BTN_CLEAR, OnBtnClear)
	ON_BN_CLICKED(IDC_CHK_HEX, OnChkHex)
	ON_BN_CLICKED(IDC_CHK_BIN_MODE, OnChkBinMode)
	ON_BN_CLICKED(IDC_CHK_CR, OnChkCr)
	ON_BN_CLICKED(IDC_CHK_LF, OnChkLf)
	//}}AFX_MSG_MAP
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_TERM, &CDlgTerm::OnLvnItemchangedListTerm)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgTerm message handlers

BOOL CDlgTerm::OnInitDialog() 
{
	CDialog::OnInitDialog();

#define LVS_EX_DOUBLEBUFFER     0x00010000
	ListView_SetExtendedListViewStyle (m_lstTerm.m_hWnd, LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
    ListView_SetExtendedListViewStyle (m_lstTerm.m_hWnd, LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);

    m_lstTerm.SetColorMode (LM_STRIPE, NULL);
    m_lstTerm.InsertColumn (0, "Time",LVCFMT_LEFT,40);
    m_lstTerm.InsertColumn (1, "Info",LVCFMT_LEFT,489);
    //m_termMsgList.clear ();

    char buff[32];
    
    for (UINT32 i = 0; i < pMainDlg->m_noOfBaud; i++)
	{
		sprintf (buff, "%d", pMainDlg->m_baudRateList[i]);
		m_cboBaudRate.AddString (buff);
	}
#if defined(INC_TERMINAL) // [LV]TERMINAL
	m_cboBaudRate.SetCurSel (pMainDlg->m_termBaudRate);
#endif
    m_bHex = FALSE;
    
    SET_ITEM (IDC_CHK_CR, m_bCr);
    SET_ITEM (IDC_CHK_LF, m_bLf);
    
    SetTimer (0, 200, NULL);
    PostMessage (WM_SIZE, 0, 0);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgTerm::AddTermMsg (char *msg)
{	
    struct 
    {
        char            buff[8];
        TRM_MSG_INFO    trm;
    } 
    msgInfo;
    
    int len, binMode = ((UINT8)msg[BIN_MODE_CODE_OFFSET] == (UINT8)BIN_MODE_CODE);

    if (binMode)
    {
        _snprintf (&msg[BIN_MODE_TIME_OFFSET], 9, "%08X ", pMainDlg->GetModemTimeStamp ());
        memcpy (msgInfo.trm.str, msg, TRM_MSG_SIZE);
    }
    else
    {
        len = _snprintf (&msgInfo.buff[2], sizeof(TRM_MSG_INFO)+6-2, "[TRM] %08X %s", pMainDlg->GetModemTimeStamp (), msg);
    	msgInfo.trm.str[sizeof(TRM_MSG_INFO)-1] = 0;        
    }

    pMainDlg->SetTime (&msgInfo.trm.time);

	if (m_termMsgList.size() > MEGA250/sizeof(TRM_MSG_INFO))
	{
		m_termMsgList.erase (m_termMsgList.begin(), m_termMsgList.begin()+MEGA8/sizeof(TRM_MSG_INFO));		
	}    
    
    m_termMsgList.push_back (msgInfo.trm); 
    
#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
    if (pMainDlg->m_bOutDebug && pMainDlg->m_bOutDebugType[2])
    {
        if (binMode)
        {
            char    buff[512], *ptr = buff, *dat = &msgInfo.trm.str[BIN_MODE_DATA_OFFSET];
            UINT32  i;
            
            ptr += sprintf (ptr, "[TRM] %08X", pMainDlg->GetModemTimeStamp ());
            for (i = 0; i < (UINT8)msg[BIN_MODE_SIZE_OFFSET]; i++)
            {
                ptr += sprintf (ptr, " %02X", (UINT8)*dat++);
            }
            sprintf (ptr, "\n");
            OutputDebugString (buff);
        }
        else
        {
            msgInfo.trm.str[len-6] = '\n';
            msgInfo.trm.str[len-5] = 0;
            OutputDebugString (&msgInfo.buff[2]);
        }
    }
#endif
}

void CDlgTerm::OnTimer(UINT nIDEvent) 
{
    if (pMainDlg->m_bAutoScroll)
    {
        static UINT32 preTrmPos = 0;

        UINT32 nPos = m_termMsgList.size ();
    
        if (m_lstTerm.GetItemCount() != nPos)
        {
            m_lstTerm.SetItemCountEx (nPos, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);
        
            if (preTrmPos != nPos)
            {
                preTrmPos = nPos;
    
                if (nPos)
                {
                    m_lstTerm.EnsureVisible (nPos-1, TRUE);                  
                }
            }
        } 
    }
    else
    {
        static UINT32 preTrmSize = 0;
        
        UINT32 curSize = m_termMsgList.size ();
        
        /* to do not blink */
        if (preTrmSize != curSize)
        {
            m_lstTerm.SetItemCountEx (curSize, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);
            preTrmSize = curSize;
        }
    }
	
	CDialog::OnTimer(nIDEvent);
}

void CDlgTerm::OnGetdispinfoListTerm(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_DISPINFO* pDispInfo = (LV_DISPINFO*)pNMHDR;

    LV_ITEM* pItem= &(pDispInfo)->item;
    
    int itemid = pItem->iItem;
    
    TIME_INFO   *pI = (TIME_INFO *)&m_termMsgList[itemid].time;    
    char        *ptr;
    BOOL        binMode = ((UINT8)m_termMsgList[itemid].str[BIN_MODE_CODE_OFFSET] == (UINT8)BIN_MODE_CODE);

    ptr = (binMode) ? &m_termMsgList[itemid].str[BIN_MODE_DATA_OFFSET] : m_termMsgList[itemid].str;
    
    if (pItem->mask & LVIF_TEXT)
    {
        switch (pItem->iSubItem)
        {
        case 0:            
            sprintf (pItem->pszText, "%02d/%02d-%02d:%02d:%02d", pI->month, pI->day, pI->hour, pI->minute, pI->sec);
            break;
            
        case 1:
            if (m_bHex)
            {
                char temp[1024], *dst = temp, *src = ptr;

                if (binMode)
                {
                    UINT32 size = (UINT8)m_termMsgList[itemid].str[BIN_MODE_SIZE_OFFSET], i;
                    memcpy (dst, &m_termMsgList[itemid].str[BIN_MODE_TIME_OFFSET], 9);
                    dst += 9;
                    
                    for (i = 0; i < size; i++)
                    {
                        dst += sprintf (dst, "%02X ", (UINT8)ptr[i]);
                    }
                    strcpy (pItem->pszText, temp);
                }
                else
                {
                    strncpy (temp, src, 9);
                    dst += 9;
                    src += 9;
                    *dst = 0;
                    
                    while (*src)
                    {
                        dst += sprintf (dst, "%02X ", (UINT8)*src++);
                    }
                    strcpy (pItem->pszText, temp);
                }
            }
            else
            {
                if (binMode)
                {
                    strncpy (pItem->pszText, &m_termMsgList[itemid].str[BIN_MODE_TIME_OFFSET], TRM_MSG_SIZE-1);
                }
                else
                {
                    strncpy (pItem->pszText, ptr, TRM_MSG_SIZE-1);
                }
            }
            break;             
        }
    }

    if( pItem->mask & LVIF_IMAGE) 
    {
        //pItem->iImage = m_canMsgInfoList[itemid].dir;
    }
    	
	*pResult = 0;
}

void CDlgTerm::OnDestroy() 
{
	CDialog::OnDestroy();
#if defined(INC_TERMINAL) // [LV]TERMINAL
	GetWindowRect (&pMainDlg->m_wndPosTerm);
#endif
}

void CDlgTerm::OnClose() 
{  
#if defined(INC_TERMINAL) // [LV]TERMINAL
    pMainDlg->m_bWndOpenTerm = FALSE;
    pMainDlg->OnTbTerminal ();
#endif
	CDialog::OnClose();
}

void CDlgTerm::KeyInProc (void)
{
    UpdateData (true);

    if (m_termInput.GetLength())
    {
        m_preTermInput = m_termInput;
    }

    if (m_bCr)
    {
        m_termInput += "\x0d";
    }
    if (m_bLf)
    {
        m_termInput += "\x0a";
    }

#if defined(INC_TERMINAL) // [LV]TERMINAL
    if (pMainDlg->m_bUTF8)
    {
        UINT8 utf8[2048];
        UINT32 len;

        len = pMainDlg->MultiByte2UTF8 ((char*)(LPCTSTR)m_termInput, (char*)utf8);
        pMainDlg->m_commTerm.WriteData (utf8, len);
    }
    else
    {
        pMainDlg->m_commTerm.WriteData ((unsigned char*)(LPCTSTR)m_termInput, m_termInput.GetLength ());
    }
#endif

    m_termInput="";
    
    UpdateData (false);
}

void CDlgTerm::SendString (char *str, int len)
{
#if defined(INC_TERMINAL) // [LV]TERMINAL
    str[len++] = 0x0d;
    str[len] = 0;
    
    if (pMainDlg->m_bUTF8)
    {
        UINT8 utf8[2048];
        UINT32 len;

        len = pMainDlg->MultiByte2UTF8 (str, (char*)utf8);
        pMainDlg->m_commTerm.WriteData (utf8, len);
    }
    else
    {
        pMainDlg->m_commTerm.WriteData ((BYTE*)str, len);
    }
#endif
}

BOOL CDlgTerm::PreTranslateMessage(MSG* pMsg) 
{    
    switch (pMsg->message)
    {
    case WM_KEYDOWN:        
        if (pMsg->wParam == VK_RETURN)
        {
            KeyInProc ();
            return TRUE;      
        }
        else if (pMsg->wParam == VK_ESCAPE)
        {
            return TRUE;
        }
        else if (pMsg->wParam == VK_UP)
        {
            if (m_preTermInput.GetLength ())
            {
                m_termInput = m_preTermInput;
                UpdateData (false);
            }
            return TRUE;
        }
        else if (GetAsyncKeyState (VK_CONTROL))
		{
			if (pMsg->wParam == 'C') /* CTRL_C */
			{
				Copy ();	
                return TRUE;
			}
            else if (pMsg->wParam == 'F') /* CTRL_F */
			{
				pMainDlg->OnBtnFind ();
                return TRUE;
			}
		}
        break;

    case WM_KEYUP:
        if (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_ESCAPE)
        {
            return TRUE;
        }
        break;
    } 
	
	return CDialog::PreTranslateMessage(pMsg);
}

void CDlgTerm::OnSizing (void)
{
    RECT    rt;
    
    GetClientRect (&rt);        
    rt.top += 23;
    rt.bottom -= 23;
    GetDlgItem(IDC_LIST_TERM)->MoveWindow (&rt); 

    GetClientRect (&rt);        
    rt.top = rt.bottom - 22;
    rt.right = rt.right - 45;
    GetDlgItem(IDC_EDIT_SEND_STRING)->MoveWindow (&rt);     

    GetClientRect (&rt);        
    rt.top = rt.bottom - 22;
    rt.left = rt.right - 40;
    rt.right = rt.right - 20;
    GetDlgItem(IDC_CHK_CR)->MoveWindow (&rt);     

    GetClientRect (&rt);        
    rt.top = rt.bottom - 22;
    rt.left = rt.right - 20;
    GetDlgItem(IDC_CHK_LF)->MoveWindow (&rt);     


    m_lstTerm.GetClientRect (&rt);    
    m_lstTerm.SetColumnWidth (1, rt.right-rt.left-m_lstTerm.GetColumnWidth(0)); 
}

void CDlgTerm::OnSize(UINT nType, int cx, int cy) 
{
	CDialog::OnSize(nType, cx, cy);

    if (!IsWindowVisible())
    {
        return;
    }
       
    OnSizing ();
}

void CDlgTerm::Copy (void) 
{	
    static const char *format[] = {"%s ", "%s"};
	POSITION    pos;    
    UINT        idx, j;
    CListCtrl   *pList;
	char		*str, *ptr;

    pList = &m_lstTerm;

	if (pList->GetSelectedCount() == 0)
	{
		return;
	}

    pos = pList->GetFirstSelectedItemPosition();	

    if (pos == NULL)
    {
        return;
    }

    str = (char*)malloc (pList->GetSelectedCount() * (TRM_MSG_SIZE+15));

	if (!str)
	{
		AfxMessageBox ("Memory allocation failed !!");
		return;
	}

	ptr = str;

    while (pos != NULL)
    {        
        idx = pList->GetNextSelectedItem (pos);        
        for (j = 0; j < 2; j++)
        {
            ptr += sprintf (ptr, format[j], pList->GetItemText (idx, j));            
        }
		ptr += sprintf (ptr, "\r\n");
    } 
    pMainDlg->ToClipboard (str);
	free (str);
}



void CDlgTerm::OnClickListTerm(NMHDR* pNMHDR, LRESULT* pResult) 
{
    int temp = m_lstTerm.GetSelectionMark();
    
    pMainDlg->m_bMdpSel = FALSE;
    pMainDlg->m_bTermSel = TRUE;
    pMainDlg->m_bFdpSel = FALSE;
#if defined(PSASN1) //ASN.1 For PS
    pMainDlg->m_bPspSel = FALSE;
#endif
    
    if (temp >= 0)
    {
	    pMainDlg->m_findItemIdxTerm = m_lstTerm.GetSelectionMark();
    }
    
	*pResult = 0;
}

void CDlgTerm::OnSelchangeCboBaudrate() 
{
#if defined(INC_TERMINAL) // [LV]TERMINAL
    pMainDlg->m_termBaudRate = m_cboBaudRate.GetCurSel ();
    pMainDlg->m_commTerm.ChangeBaudRate (pMainDlg->m_baudRateList[pMainDlg->m_termBaudRate]);
#endif
}


void CDlgTerm::OnBtnClear() 
{
    m_termMsgList.clear ();
    m_lstTerm.SetItemCount (0);	
}

void CDlgTerm::OnChkHex() 
{
    m_bHex = GET_ITEM (IDC_CHK_HEX);
    m_lstTerm.RedrawItems (0, m_termMsgList.size ()-1);  
}


void CDlgTerm::OnChkBinMode() 
{
	m_bBinMode = GET_ITEM (IDC_CHK_BIN_MODE);	
}


void CDlgTerm::OnChkCr() 
{
    m_bCr = GET_ITEM (IDC_CHK_CR);	
}

void CDlgTerm::OnChkLf() 
{
    m_bLf = GET_ITEM (IDC_CHK_LF);		
}



void CDlgTerm::OnLvnItemchangedListTerm(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	*pResult = 0;
}
