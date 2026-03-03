// DlgNVMAnal.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgNVMAnal.h"
#include "mmsystem.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//#define TEST_MODE

/////////////////////////////////////////////////////////////////////////////
// CDlgNVMAnal dialog
extern CR2DDlg *pMainDlg;

CDlgNVMAnal::CDlgNVMAnal(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgNVMAnal::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgNVMAnal)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CDlgNVMAnal::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgNVMAnal)
	DDX_Control(pDX, IDC_CBO_DB, m_cboDb);
	DDX_Control(pDX, IDC_LIST_NVM_LIST, m_lstNVM);
	DDX_Control(pDX, IDC_CBO_BANK, m_cboBank);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgNVMAnal, CDialog)
	//{{AFX_MSG_MAP(CDlgNVMAnal)
	ON_BN_CLICKED(IDC_BTN_READ, OnBtnRead)
	ON_BN_CLICKED(IDC_BTN_CLEAR, OnBtnClear)
	ON_BN_CLICKED(IDC_CHK_HEX, OnChkHex)
	ON_WM_DESTROY()
	ON_WM_CLOSE()
	ON_CBN_SELCHANGE(IDC_CBO_DB, OnSelchangeCboDb)
	//}}AFX_MSG_MAP
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_NVM_LIST, &CDlgNVMAnal::OnLvnItemchangedListNvmList)
	ON_BN_CLICKED(IDC_BTN_WRITE, &CDlgNVMAnal::OnBnClickedBtnWrite)
	ON_NOTIFY(NM_CLICK, IDC_LIST_NVM_LIST, &CDlgNVMAnal::OnClickListNvmList)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_NVM_LIST, &CDlgNVMAnal::OnDblclkListNvmList)
    ON_EN_KILLFOCUS(IDC_EDIT_WRITE_STRING, &CDlgNVMAnal::OnKillfocusEditWriteString)
    ON_BN_CLICKED(IDC_BTN_FLUSH, &CDlgNVMAnal::OnBnClickedBtnFlush)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgNVMAnal message handlers

void CDlgNVMAnal::FindNvmDbFiles (void)
{
    WIN32_FIND_DATA fndData;
    HANDLE h;
    DWORD  err;
    char   filePath[128];
    UINT32 i = 0, idx = 0;
        
    sprintf (filePath, "%snvm*.ini", (LPCTSTR)pMainDlg->m_appPath);

    h = FindFirstFile (filePath, &fndData);

    if (h != INVALID_HANDLE_VALUE)
    {
        SetLastError (0);
        do
        {
            m_cboDb.AddString (fndData.cFileName);
            if (!strcmp (fndData.cFileName, pMainDlg->m_nvmFile)) idx = i;            
            FindNextFile (h, &fndData);
            err = GetLastError ();
            i++;
        } 
        while (err != ERROR_NO_MORE_FILES);
    }

    FindClose (h);

    m_cboDb.SetCurSel (idx);
}

void CDlgNVMAnal::LoadNVM (void)
{
    CString str;
    
    m_cboBank.ResetContent ();
    m_lstNVM.DeleteAllItems ();

    m_nvmAnal.LoadNVMIni ();
    str.Format ("%X", m_nvmAnal.m_baseAddr[0]);
    m_cboBank.AddString (str);
    str.Format ("%X", m_nvmAnal.m_baseAddr[1]);
    m_cboBank.AddString (str);
    m_cboBank.SetCurSel (1);
    
    for (UINT32 i = 0; i < m_nvmAnal.m_nvItemNo; i++)
    {
        NVM_ITEM *pNV = &m_nvmAnal.m_nvItem[i];
        
        str.Format ("%d", i);
        m_lstNVM.InsertItem (i, str);
        m_lstNVM.SetItemText (i, 1, pNV->name);
        str.Format ("%d", pNV->size);
        m_lstNVM.SetItemText (i, 3, str);

#ifdef TEST_MODE
        pNV->size = 3;
#endif

        switch (pNV->typeSize)
        {
        case 0x01:  
            m_lstNVM.SetItemText (i, 2, "UINT8"); 
#ifdef TEST_MODE            
            m_lstNVM.SetItemText (i, 3, "3"); 
            m_lstNVM.SetItemText (i, 4, "12 34 56"); 
#endif            
            break;
        case 0x81:  
            m_lstNVM.SetItemText (i, 2, "INT8");             
            break;
        case 0x02:  
            m_lstNVM.SetItemText (i, 2, "UINT16"); 
#ifdef TEST_MODE            
            m_lstNVM.SetItemText (i, 3, "3"); 
            m_lstNVM.SetItemText (i, 4, "1234 5678 9123");
#endif            
            break;
        case 0x82:  
            m_lstNVM.SetItemText (i, 2, "INT16"); 
            break;
        case 0x04:  
            m_lstNVM.SetItemText (i, 2, "UINT32"); 
#ifdef TEST_MODE            
            m_lstNVM.SetItemText (i, 3, "3"); 
            m_lstNVM.SetItemText (i, 4, "12345678 23456789 98765432");                         
#endif            
            break;
        case 0x84:  
            m_lstNVM.SetItemText (i, 2, "INT32"); 
            break;
        }                
    }

    str.Format ("NV Memory Viewer (Total Size=%d)", m_nvmAnal.m_nvTotalSize);
    SetWindowText (str);
}

BOOL CDlgNVMAnal::OnInitDialog() 
{
	CDialog::OnInitDialog();
    
    m_bRunThread = FALSE;
    m_bHexMode = FALSE;

    #define LVS_EX_DOUBLEBUFFER     0x00010000
    
    ListView_SetExtendedListViewStyle (m_lstNVM.m_hWnd, LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);

    m_lstNVM.InsertColumn (0, "No", LVCFMT_LEFT, 40);
    m_lstNVM.InsertColumn (1, "Name", LVCFMT_LEFT, 140);
    m_lstNVM.InsertColumn (2, "Type", LVCFMT_LEFT, 60);
    m_lstNVM.InsertColumn (3, "Count", LVCFMT_LEFT, 50);
    m_lstNVM.InsertColumn (4, "Data (Decimal)", LVCFMT_LEFT, 280);

    LoadNVM ();
    FindNvmDbFiles ();

    m_selItemNo = -1;

    GetDlgItem(IDC_EDIT_WRITE_STRING)->SetWindowPos(NULL, 0, 0, 0, 0, SWP_HIDEWINDOW);
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

BOOL CDlgNVMAnal::WaitString (UINT32 *pos, char *cmpStr, UINT32 timeout)
{
    UINT32 preTime, curTime;
    char  buff[256];

    curTime = preTime = timeGetTime ();

    while (curTime - preTime < timeout)
    {
        while (*pos <= pMainDlg->m_mdpMsgInfoList.size ())
        {
            pMainDlg->GetMdpData (buff, *pos);
            (*pos)++;    
            if (strstr (buff, cmpStr)) 
            {
                return TRUE;
            }
        }
        Sleep (10);
        curTime = timeGetTime ();
    }
    return FALSE;
}

UINT NvmReadThread (void *param)
{
    CDlgNVMAnal *pA = (CDlgNVMAnal*)param;
    
    UINT32  pos, pos2, size, dmpSize, i, j;
    char    str[256], *tok;
    UINT8  *data, *orgData = NULL;    
    UINT32 *data32, addr;
    CString st1, st2;
    BOOL    complete = 0;

    if (pMainDlg->m_comm.m_hComm == INVALID_HANDLE_VALUE) return 0;
    if (!pA->m_nvmAnal.m_nvTotalSize) return 0;
    
    dmpSize = (pA->m_nvmAnal.m_nvTotalSize + 3) & 0xFFFFFFFC;    
    data = (UINT8*)malloc (dmpSize);
    if (!data) 
    {
        pA->m_bRunThread = FALSE;
        return 0;
    }

    orgData = data;
    addr = pA->m_nvmAnal.m_baseAddr[pA->m_cboBank.GetCurSel ()];

    do
    {
        pos = pMainDlg->m_mdpMsgInfoList.size ();
    	pMainDlg->SendString ("debug fd off", sizeof ("debug fd off")-1);    
        if (!pA->WaitString (&pos, "OK", 1000)) break;        
        
    	pMainDlg->SendString ("debug 0", sizeof ("debug 0")-1);    
        if (!pA->WaitString (&pos, "OK", 1000)) break;
        
        pos2 = pos = pMainDlg->m_mdpMsgInfoList.size ();        
        size = sprintf (str, "mem dump %x %d 32", addr , dmpSize);        
        pMainDlg->SendString (str, size);
        if (!pA->WaitString (&pos, "OK", 2000)) break;

        pos2 += 2;
        pos--;
        data32 = (UINT32*)data;

        complete = 1;
        
        while (pos2 < pos && (UINT32)((UINT8*)data32-data) < pA->m_nvmAnal.m_nvTotalSize) // warning C4018: '<': signed/unsigned mismatch
        {
            str[0] = 0;
            pMainDlg->GetMdpData (str, pos2++);
            tok = strtok (str, ":"); /* remove address */
            if (!tok || !tok[0]) 
            {
                complete = 0;
                break;
            }
            i = pMainDlg->StrToHex (tok);
            if (i != addr) 
            {
                complete = 0;
                break;
            }
            i = 4;
            while (i--)
            {
                tok = strtok (NULL, " ");
                if (!tok || !tok[0]) 
                {                    
                    break;
                }
                *data32++ = pMainDlg->StrToHex (tok);
            }
            addr += 16;
        }        
    }
    while (0);

    size = sprintf (str, "debug %d", pMainDlg->m_mdpDbgLevel);
    pMainDlg->SendString (str, size); 
    pMainDlg->SendString ("debug fd on", sizeof ("debug fd on")-1);        

    if (complete)
    {
        for (i = 0; i < pA->m_nvmAnal.m_nvItemNo; i++)
        {
            NVM_ITEM    *pNV = &pA->m_nvmAnal.m_nvItem[i];
            UINT8       *temp;
            BOOL        bSigned = pNV->typeSize & 0x80;
            char        *format = pA->m_bHexMode ? "%X " : (bSigned ? "%d " : "%u ");
            
            st1 = "";
                
            switch (pNV->typeSize & 0x7F)
            {
            case 1:       
                temp = data;
                for (j = 0; j < pNV->size; j++)
                {
                    st2.Format (format, *data);
                    st1 += st2;
                    data++;
                }
                data = temp;
                st1 += " (\"";
                for (j = 0; j < pNV->size; j++)
                {
                    st2.Format ("%c", (*data >= ' ' && *data <= 'z') ? *data: '.');
                    st1 += st2;
                    data++;
                }            
                st1 += "\")";
                break;
                
            case 2:
                for (j = 0; j < pNV->size; j++)
                {
                    st2.Format (format, *(UINT16*)data);
                    st1 += st2;
                    data += 2;
                }
                break;
                
            case 4:
                for (j = 0; j < pNV->size; j++)
                {
                    st2.Format (format, *(UINT32*)data);
                    st1 += st2;
                    data += 4;
                }
                break;            
            }
            pA->m_lstNVM.SetItemText (i, 4, st1);            
        }
        AfxMessageBox ("Read Complete !!");        
    }            
    else
    {
        AfxMessageBox ("Read Failed, Retry !!");
    }

    if (orgData)
    {
        free (orgData);
    }
    pA->m_bRunThread = FALSE;
    
    return 0;
}

void CDlgNVMAnal::OnBtnRead() 
{
    if (m_bRunThread) return;
    
    m_bRunThread = TRUE;
    AfxBeginThread (NvmReadThread ,this,THREAD_PRIORITY_NORMAL);
}


void CDlgNVMAnal::OnBtnClear() 
{
    int i;
    for (i = 0; i < (int)m_nvmAnal.m_nvItemNo; i++) // warning C4018: '<': signed/unsigned mismatch
    {
	    m_lstNVM.SetItemText (i, 4, "");
    }
}

void CDlgNVMAnal::OnChkHex() 
{
    LVCOLUMN lvCol;
    
    m_bHexMode = GET_ITEM (IDC_CHK_HEX);

    ZeroMemory((void *)&lvCol, sizeof(LVCOLUMN));
    lvCol.mask = LVCF_TEXT;
    m_lstNVM.GetColumn (4, &lvCol);
    lvCol.pszText = m_bHexMode ? "Data (Hexagonal)" : "Data (Decimal)";
    m_lstNVM.SetColumn (4, &lvCol);
}


void CDlgNVMAnal::OnDestroy() 
{
	CDialog::OnDestroy();
#if defined(INC_NVM_ANAL) // [LV]NVM
	GetWindowRect (&pMainDlg->m_wndPosNvm);
#endif
}


void CDlgNVMAnal::OnClose() 
{
#if defined(INC_NVM_ANAL) // [LV]NVM
	pMainDlg->m_bWndOpenNvm = FALSE;
#endif
	CDialog::OnClose();
}


void CDlgNVMAnal::OnSelchangeCboDb() 
{
    m_cboDb.GetLBText(m_cboDb.GetCurSel(), pMainDlg->m_nvmFile);
	LoadNVM ();
}



void CDlgNVMAnal::OnLvnItemchangedListNvmList(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	*pResult = 0;
}

void arg_parse (char *pInStr, UINT32 *pArgc, char *pArgv[], UINT32 maxArgc, char seperator)
{
    char    *pStPtr = pInStr;
    UINT32  argc = 0;
    UINT32  ccnt = 0;
    
    while (1)
    {
        if (*pInStr == seperator || *pInStr == 0)
        {
            if (ccnt)
            {
                pArgv[argc++] = pStPtr;
                if (argc == maxArgc)
                {
                    break;
                }
            }
            if (*pInStr == 0)
            {
                break;
            }            
            *pInStr = 0;
            pStPtr = pInStr + 1;
            ccnt = 0;
        }
        else
        {
            ccnt++;
        }
        
        pInStr++;        
    }

    *pArgc = argc;
}


void CDlgNVMAnal::Write (void)
{
    #define MAX_ARG_CNT 10240
        
    char    buff[MAX_ARG_CNT*4], out[MAX_ARG_CNT*4], *ptr = out;
    char    *argv[MAX_ARG_CNT];
    UINT32  argc, i, j;
    NVM_ITEM *pNV;

    if (m_selItemNo < 3)
    {
        AfxMessageBox ("Cannot change NV header !\n");
        return;
    }

    GET_TEXT (IDC_EDIT_WRITE_STRING, buff);

    if (buff[0] == NULL)
    {
        return;
    }

    pNV = &m_nvmAnal.m_nvItem[m_selItemNo];
    strtok (buff, "("); /* remove "( )" string */    
    arg_parse (buff, &argc, argv, MAX_ARG_CNT, ' ');     
    
    if (argc != pNV->size)
    {
        sprintf (buff, "Item size dost not match !! (%d!=%d)", pNV->size, argc);
        AfxMessageBox (buff);
        return;
    }

    for (j = 0; j < m_nvmAnal.m_tokenInfoCnt; j++)
    {
        TOKEN_INFO *pTI = &m_nvmAnal.m_tokenInfoList[j];
        
        switch (pTI->type)
        {
        case NV_CMD_TK_STR: 
            ptr += sprintf (ptr, "%s", pTI->string);
            break;
            
        case NV_CMD_TK_ID:
            ptr += sprintf (ptr, "%d", m_selItemNo - m_nvmAnal.m_headerLines);
            break;
            
        case NV_CMD_TK_SIZE_BYTE:
            ptr += sprintf (ptr, "%d", (pNV->typeSize & 0x0F) * pNV->size);
            break;
            
        case NV_CMD_TK_SIZE_TYPE:
            ptr += sprintf (ptr, "%d", pNV->size);
            break;
                
        case NV_CMD_TK_OFFSET:
            ptr += sprintf (ptr, "%d", pNV->offset);
            break;
            
        case NV_CMD_TK_DATA_BYTE_ARRAY:
            for (i = 0; i < argc; i++)
            {
                switch (pNV->typeSize)
                {
                case 0x01: case 0x81:
                    if (m_bHexMode)
                    {
                        ptr += sprintf (ptr, "%02X ", pMainDlg->StrToHexBytes (argv[i], 1) & 0xFF);
                    }
                    else
                    {
                        ptr += sprintf (ptr, "%02X ", atoi(argv[i]) & 0xFF);
                    }
                    break;

                case 0x02: case 0x82:
                    UINT16 temp16;
                    
                    if (m_bHexMode)
                    {
                        temp16 = pMainDlg->StrToHexBytes (argv[i], 2) & 0xFFFF;                
                        ptr += sprintf (ptr, "%02X %02X ", temp16 & 0xFF, temp16 >> 8);
                    }
                    else
                    {
                        temp16 = atoi (argv[i]) & 0xFFFF;                
                        ptr += sprintf (ptr, "%02X %02X ", temp16 & 0xFF, temp16 >> 8);
                    }
                    break;
                    
                case 0x04: case 0x84:
                    UINT32 temp32;
                    
                    if (m_bHexMode)
                    {
                        temp32 = pMainDlg->StrToHexBytes (argv[i], 4); 
                        ptr += sprintf (ptr, "%02X %02X %02X %02X ", 
                            temp32 & 0xFF, (temp32 >> 8) & 0xFF, (temp32 >> 16) & 0xFF, (temp32 >> 24) & 0xFF);
                    }
                    else
                    {
                        temp32 = atoi (argv[i]);
                        ptr += sprintf (ptr, "%02X %02X %02X %02X ", 
                            temp32 & 0xFF, (temp32 >> 8) & 0xFF, (temp32 >> 16) & 0xFF, (temp32 >> 24) & 0xFF);
                    }
                    break;            
                }
            }
            break;
                
        case NV_CMD_TK_DATA_BYTE_STREAM:
            for (i = 0; i < argc; i++)
            {
                switch (pNV->typeSize)
                {
                case 0x01: case 0x81:
                    if (m_bHexMode)
                    {
                        ptr += sprintf (ptr, "%02X", pMainDlg->StrToHexBytes (argv[i], 1) & 0xFF);
                    }
                    else
                    {
                        ptr += sprintf (ptr, "%02X", atoi(argv[i]) & 0xFF);
                    }
                    break;

                case 0x02: case 0x82:
                    UINT16 temp16;
                    
                    if (m_bHexMode)
                    {
                        temp16 = pMainDlg->StrToHexBytes (argv[i], 2) & 0xFFFF;                
                        ptr += sprintf (ptr, "%02X%02X", temp16 & 0xFF, temp16 >> 8);
                    }
                    else
                    {
                        temp16 = atoi (argv[i]) & 0xFFFF;                
                        ptr += sprintf (ptr, "%02X%02X", temp16 & 0xFF, temp16 >> 8);
                    }
                    break;
                    
                case 0x04: case 0x84:
                    UINT32 temp32;
                    
                    if (m_bHexMode)
                    {
                        temp32 = pMainDlg->StrToHexBytes (argv[i], 4); 
                        ptr += sprintf (ptr, "%02X%02X%02X%02X", 
                            temp32 & 0xFF, (temp32 >> 8) & 0xFF, (temp32 >> 16) & 0xFF, (temp32 >> 24) & 0xFF);
                    }
                    else
                    {
                        temp32 = atoi (argv[i]);
                        ptr += sprintf (ptr, "%02X%02X%02X%02X", 
                            temp32 & 0xFF, (temp32 >> 8) & 0xFF, (temp32 >> 16) & 0xFF, (temp32 >> 24) & 0xFF);
                    }
                    break;            
                }
            }
            break;
            
        case NV_CMD_TK_DATA_TYPE_ARRAY:
            for (i = 0; i < argc; i++)
            {
                switch (pNV->typeSize)
                {
                case 0x01: case 0x81:
                    if (m_bHexMode)
                    {
                        ptr += sprintf (ptr, "%02X ", pMainDlg->StrToHexBytes (argv[i], 1) & 0xFF);
                    }
                    else
                    {
                        ptr += sprintf (ptr, "%02X ", atoi(argv[i]) & 0xFF);
                    }
                    break;

                case 0x02: case 0x82:
                    UINT16 temp16;
                    
                    if (m_bHexMode)
                    {
                        temp16 = pMainDlg->StrToHexBytes (argv[i], 2) & 0xFFFF;                
                        ptr += sprintf (ptr, "%04X ", temp16);
                    }
                    else
                    {
                        temp16 = atoi (argv[i]) & 0xFFFF;                
                        ptr += sprintf (ptr, "%04X ", temp16);
                    }
                    break;
                    
                case 0x04: case 0x84:
                    UINT32 temp32;
                    
                    if (m_bHexMode)
                    {
                        temp32 = pMainDlg->StrToHexBytes (argv[i], 4); 
                        ptr += sprintf (ptr, "%08X ", temp32);
                    }
                    else
                    {
                        temp32 = atoi (argv[i]);
                        ptr += sprintf (ptr, "%08X ", temp32);
                    }
                    break;            
                }
            }
            break;
        }
    }

#ifdef TEST_MODE
    pMainDlg->AddMdpMsg (out);
#else
    pMainDlg->SendString (out, ptr-out);
#endif    
}

void CDlgNVMAnal::OnBnClickedBtnWrite()
{
#if 0
    #define MAX_ARG_CNT 1024
    
    char    buff[4096], out[1024], *ptr = out;
    char    *argv[MAX_ARG_CNT];
    UINT32  argc, i;
    char    *format[2] = { "%d", "%x" };
    NVM_ITEM *pNV;
#endif /* DELETEME */

    if (m_nvmAnal.m_writeCmd[0] == 0)
    {
        AfxMessageBox (
            "There is no Write Command in NV INI file !\n\n"
            "Ex)\"WriteCommand=nv write\"\n"
            "   \"FlushCommand=nv flush\"");
        return;
    }
            
    if (m_selItemNo < 0)
    {
        return;
    }

    Write ();
}

void CDlgNVMAnal::OnClickListNvmList(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);

    do
    {
        char buff[4096];
        
        if (m_lstNVM.GetItemCount() <= 0)
        {
            break;
        }

        m_selItemNo = m_lstNVM.GetSelectionMark();    
        
        if (m_selItemNo < 0)
        {
            break;
        }
        
        m_lstNVM.GetItemText (m_selItemNo, 4, buff, sizeof (buff)-1);
        SET_TEXT (IDC_EDIT_WRITE_STRING, buff);             
    }
    while (0);        

	*pResult = 0;
}


void CDlgNVMAnal::OnDblclkListNvmList(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);

	do
	{
        LPNMITEMACTIVATE pNMITEM = (LPNMITEMACTIVATE)pNMHDR;

        if (m_lstNVM.GetItemCount() <= 0)
        {
            break;
        }

        m_selItemNo = pNMITEM->iItem;
        m_selSubItem = pNMITEM->iSubItem;

        if (m_selItemNo == -1 || m_selSubItem != 4)
        {
            break;
        }

        CRect rect;

        m_lstNVM.SetSelectionMark (m_selItemNo);
        m_lstNVM.GetSubItemRect (m_selItemNo, m_selSubItem, LVIR_BOUNDS, rect); 
        m_lstNVM.ClientToScreen (rect);
        this->ScreenToClient (rect);
 
        GetDlgItem(IDC_EDIT_WRITE_STRING)->SetWindowText (m_lstNVM.GetItemText (m_selItemNo, m_selSubItem));
        GetDlgItem(IDC_EDIT_WRITE_STRING)->SetWindowPos (NULL, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, SWP_SHOWWINDOW);
        GetDlgItem(IDC_EDIT_WRITE_STRING)->SetFocus ();
	} 
    while (0);

	*pResult = 0;
}


BOOL CDlgNVMAnal::PreTranslateMessage(MSG* pMsg)
{
    if (pMsg->message == WM_KEYDOWN)
    {
        UINT nChar = pMsg->wParam;
        if (nChar == VK_RETURN)
        {
            int nFocusCtrl = GetFocus()->GetDlgCtrlID();

            if (nFocusCtrl == IDC_EDIT_WRITE_STRING)
            {
                if (nChar == VK_RETURN)
                {
                    if (pMsg->hwnd == GetDlgItem(IDC_EDIT_WRITE_STRING)->GetSafeHwnd())
                    {
                        CString str;
                        GetDlgItemText(IDC_EDIT_WRITE_STRING, str);
                        m_lstNVM.SetItemText(m_selItemNo, m_selSubItem, str);

                        GetDlgItem(IDC_EDIT_WRITE_STRING)->SetWindowPos(NULL, 0, 0, 0, 0, SWP_HIDEWINDOW);
                    }

                    return TRUE;                // Do not process further
                }
            }
        }
    }

    return CDialog::PreTranslateMessage(pMsg);
}


void CDlgNVMAnal::OnKillfocusEditWriteString()
{
    CString str;
    GetDlgItemText (IDC_EDIT_WRITE_STRING, str);
    m_lstNVM.SetItemText (m_selItemNo, m_selSubItem, str);
    GetDlgItem(IDC_EDIT_WRITE_STRING)->SetWindowPos(NULL, 0, 0, 0, 0, SWP_HIDEWINDOW);
}



void CDlgNVMAnal::OnBnClickedBtnFlush()
{
    if (m_nvmAnal.m_flushCmd[0])
    {
        pMainDlg->SendString(m_nvmAnal.m_flushCmd, strlen(m_nvmAnal.m_flushCmd));
        //pMainDlg->AddMdpMsg (m_nvmAnal.m_flushCmd);        
    }
    else
    {
        AfxMessageBox (
            "There is no Flush Command in NV INI file !\n\n"
            "Ex)\"WriteCommand=nv write\"\n"
            "   \"FlushCommand=nv flush\"");
    }
}

