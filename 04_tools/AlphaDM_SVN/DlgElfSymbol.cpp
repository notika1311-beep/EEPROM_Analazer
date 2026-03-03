// DlgElfSymbol.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgElfSymbol.h"
#include "r2ddlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgElfSymbol dialog
extern CR2DDlg *pMainDlg;


CDlgElfSymbol::CDlgElfSymbol(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgElfSymbol::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgElfSymbol)
	//}}AFX_DATA_INIT
}


void CDlgElfSymbol::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgElfSymbol)
	DDX_Control(pDX, IDC_CBO_SYM_TYPE, m_cboSymType);
	DDX_Control(pDX, IDC_LIST_SYMBOL, m_lstSym);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CDlgElfSymbol, CDialog)
	//{{AFX_MSG_MAP(CDlgElfSymbol)
	ON_NOTIFY(LVN_GETDISPINFO, IDC_LIST_SYMBOL, OnGetdispinfoListSymbol)
	ON_CBN_SELCHANGE(IDC_CBO_SYM_TYPE, OnSelchangeCboSymType)
	ON_EN_CHANGE(IDC_EDIT_FIND_STRING, OnChangeEditFindString)
	ON_BN_CLICKED(IDC_BTN_LOAD, OnBtnLoad)
	ON_BN_CLICKED(IDC_BTN_DUMP, OnBtnDump)
#if defined(INC_MEM_DUMP) // [LV]DUMP
	ON_BN_CLICKED(IDC_BTN_MONITOR, OnBtnMonitor)
#endif
	ON_NOTIFY(NM_CLICK, IDC_LIST_SYMBOL, OnClickListSymbol)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_SYMBOL, OnDblclkListSymbol)
	ON_NOTIFY(LVN_COLUMNCLICK, IDC_LIST_SYMBOL, OnColumnclickListSymbol)
	ON_WM_DESTROY()
	ON_WM_CLOSE()
	ON_BN_CLICKED(IDC_BTN_SIZE, OnBtnSize)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgElfSymbol message handlers

BOOL CDlgElfSymbol::OnInitDialog() 
{
	CDialog::OnInitDialog();

    m_fileType = 0; /* ELF */
    m_type = 0; /* var */
    m_selIdx = 0;

    #define LVS_EX_DOUBLEBUFFER     0x00010000
    
    ListView_SetExtendedListViewStyle (m_lstSym.m_hWnd, LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);

    m_lstSym.InsertColumn (0, "No",LVCFMT_LEFT,40);    
    m_lstSym.InsertColumn (1, "Addr",LVCFMT_LEFT,80);
    m_lstSym.InsertColumn (2, "size",LVCFMT_LEFT,50);    
    m_lstSym.InsertColumn (3, "Name",LVCFMT_LEFT,270);

    m_cboSymType.AddString ("Variable");
    m_cboSymType.AddString ("Function");    
    m_cboSymType.SetCurSel (0);

    if (pMainDlg->m_elfFile.Right(4) == ".elf" || pMainDlg->m_elfFile.Right(4) == ".axf")
    {
        m_fileType = 0; // ELF

        if (m_readElf.ReadSymbol ((char*)(LPCTSTR)pMainDlg->m_elfFile))
        {
            m_lstSym.SetItemCount (m_readElf.m_symListVar.size ());
        }
        else
        {
            pMainDlg->m_elfFile = _T("");
            m_lstSym.SetItemCount (0);
        }
#if defined(INC_READ_ELF) // [LV]ELF
        pMainDlg->m_dlgListViewer.SetFileName (pMainDlg->m_elfFile);
#endif
        
        CString str;
        str.Format ("ELF Symbol Viewer - Total Size : function(%d), variable(%d)", 
            m_readElf.m_funcTotalSize, m_readElf.m_varTotalSize);
        SetWindowText (str);
    }
    else if (pMainDlg->m_elfFile.Right(2) == ".a")
    {
        m_fileType = 1; // COFF

        if (m_readCoff.ReadSymbol ((char*)(LPCTSTR)pMainDlg->m_elfFile))
        {
            m_lstSym.SetItemCount (m_readCoff.m_symListVar.size ());
        }
        else
        {
            pMainDlg->m_elfFile = _T("");
            m_lstSym.SetItemCount (0);
        }
#if defined(INC_READ_ELF) // [LV]ELF
        pMainDlg->m_dlgListViewer.SetFileName (pMainDlg->m_elfFile);
#endif
        
        CString str;
        str.Format ("COFF Symbol Viewer - Total Size : function(%d), variable(%d)", 
            m_readCoff.m_funcTotalSize, m_readCoff.m_varTotalSize);
        SetWindowText (str);
    }

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgElfSymbol::OnGetdispinfoListSymbol(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_DISPINFO* pDispInfo = (LV_DISPINFO*)pNMHDR;
    ELF_SYMBOL  *sym;

	LV_ITEM* pItem= &(pDispInfo)->item;
    
    int itemid = pItem->iItem;

    if (0 == m_fileType) // ELF
    {
        sym = m_type ? &m_readElf.m_symListFunc[itemid] : &m_readElf.m_symListVar[itemid];
    }
    else if (1 == m_fileType) // COFF
    {
        sym = m_type ? &m_readCoff.m_symListFunc[itemid] : &m_readCoff.m_symListVar[itemid];
    }
    else
    {
        return;
    }

    if (pItem->mask & LVIF_TEXT)
    {
        CString text ="";
		
        switch (pItem->iSubItem)
        {
        case 0: /* no */
            text.Format ("%d", itemid);
            break; 

        case 1: /* addr */
            text.Format ("%08X", sym->addr);
            break; 

        case 2: /* size */
            text.Format ("%d", sym->size);
            break; 

        case 3: /* name */
            text = sym->name;
            break;             
        }
		
        lstrcpyn (pItem->pszText, text, pItem->cchTextMax);
    }

	*pResult = 0;
}


void CDlgElfSymbol::OnSelchangeCboSymType() 
{
    UpdateData (TRUE);
    
    m_type = m_cboSymType.GetCurSel ();
    if (0 == m_fileType) // ELF
    {
        if (m_type) m_lstSym.SetItemCount (m_readElf.m_symListFunc.size ());
        else        m_lstSym.SetItemCount (m_readElf.m_symListVar.size ());
    }
    else if (1 == m_fileType) // COFF
    {
        if (m_type) m_lstSym.SetItemCount (m_readCoff.m_symListFunc.size ());
        else        m_lstSym.SetItemCount (m_readCoff.m_symListVar.size ());
    }
    m_lstSym.Invalidate ();
}


void CDlgElfSymbol::OnChangeEditFindString() 
{
    char        buff[256];
    char       *str = &buff[2];
    int         len;
    int         i;
    ELF_SYMBOL *pLst;
    int         size;

    if (0 == m_fileType) // ELF
    {
        pLst = m_type ? &m_readElf.m_symListFunc[0] : &m_readElf.m_symListVar[0];
        size = m_type ? m_readElf.m_symListFunc.size() : m_readElf.m_symListVar.size();
    }
    else if (1 == m_fileType) // COFF
    {
        pLst = m_type ? &m_readCoff.m_symListFunc[0] : &m_readCoff.m_symListVar[0];
        size = m_type ? m_readCoff.m_symListFunc.size() : m_readCoff.m_symListVar.size();
    }
    else
    {
        return;
    }

	GetDlgItemText (IDC_EDIT_FIND_STRING, buff, 255);

    len = strlen (buff);
    if (!len) return;

    while (1)
    {
        i = m_lstSym.GetNextItem (-1, LVIS_SELECTED);
        if (i < 0) break;
        m_lstSym.SetItemState (i, 0, LVIS_SELECTED);
    }

    if (len > 2 && buff[0] == '0' && buff[1] == 'x')
    {
        while (1)
        {
            if (!(*str >= '0' && (*str <= '9' || *str >= 'a' && *str <= 'f' || *str >= 'A' && *str <= 'F')))
            {
                break;
            }
            str++;
            if (!*str)
            {                      
                char temp[16];

                len -= 2;
                str = &buff[2];

                for (i = 0; i < len; i++)
                {
                    if (str[i] >= 'A' && str[i] <= 'F')
                    {
                        str[i] = str[i] - 'A' + 'a';
                    }
                }
                
                for (i = 0; i < size; i++)
                {
#pragma warning(suppress:4996) // warning C4996: 'itoa': The POSIX name for this item is deprecated. Instead, use the ISO C and C++ conformant name: _itoa.
                    itoa (pLst[i].addr, temp, 16);
                    if (!strncmp (temp, str, len))
                    {
                        m_lstSym.SetItemState (i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                        m_lstSym.EnsureVisible (i, TRUE);
                        return;
                    }
                }
                break;
            }
        }    
    }    
    else
    {
        for (i = 0; i < size; i++)
        {
            if (!strncmp (pLst[i].name, buff, len))
            {
                m_lstSym.SetItemState (i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                m_lstSym.EnsureVisible (i, TRUE);
                return;
            }
        }
    }
}

void CDlgElfSymbol::OnBtnLoad() 
{	
    CFileDialog fileDlg (TRUE, "elf", pMainDlg->m_elfFile, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, 
                "ELF/COFF file (*.elf;*.axf;*.a)|*.elf;*.axf;*.a|", NULL);

    if (IDOK == fileDlg.DoModal ())
    {
        CString temp = fileDlg.GetPathName ();
        
        if (temp.Right(4) == ".elf" || temp.Right(4) == ".axf")
        {
            m_fileType = 0; // ELF
            m_type = 0;
            m_cboSymType.SetCurSel (0);
            if (m_readElf.ReadSymbol ((char*)(LPCTSTR)temp))
            {
                pMainDlg->m_elfFile = temp;
                m_lstSym.SetItemCount (m_readElf.m_symListVar.size ());
            }
            else
            {
                pMainDlg->m_elfFile = _T("");
                m_lstSym.SetItemCount (0);
            }
#if defined(INC_READ_ELF) // [LV]ELF
            pMainDlg->m_dlgListViewer.SetFileName (pMainDlg->m_elfFile);
#endif

            CString str;
            str.Format ("ELF Symbol Viewer - Total Size : function(%d), variable(%d)", 
                m_readElf.m_funcTotalSize, m_readElf.m_varTotalSize);
            SetWindowText (str);
        }
        else if (temp.Right(2) == ".a")
        {
            m_fileType = 1; // COFF
            m_type = 0;
            m_cboSymType.SetCurSel (0);
            if (m_readCoff.ReadSymbol ((char*)(LPCTSTR)temp))
            {
                pMainDlg->m_elfFile = temp;
                m_lstSym.SetItemCount (m_readCoff.m_symListVar.size ());
            }
            else
            {
                pMainDlg->m_elfFile = _T("");
                m_lstSym.SetItemCount (0);
            }
#if defined(INC_READ_ELF) // [LV]ELF
            pMainDlg->m_dlgListViewer.SetFileName (pMainDlg->m_elfFile);
#endif

            CString str;
            str.Format ("COFF Symbol Viewer - Total Size : function(%d), variable(%d)", 
                m_readCoff.m_funcTotalSize, m_readCoff.m_varTotalSize);
            SetWindowText (str);
        }
    }
}

void CDlgElfSymbol::OnBtnDump() 
{
    ELF_SYMBOL *pLst;
    int         size;
    char        buff[128];
    int         len, bits;

    if (0 == m_fileType) // ELF
    {
        pLst = m_type ? &m_readElf.m_symListFunc[m_selIdx] : &m_readElf.m_symListVar[m_selIdx];
        size = m_type ? m_readElf.m_symListFunc.size() : m_readElf.m_symListVar.size();
    }
    else if (1 == m_fileType) // COFF
    {
        pLst = m_type ? &m_readCoff.m_symListFunc[m_selIdx] : &m_readCoff.m_symListVar[m_selIdx];
        size = m_type ? m_readCoff.m_symListFunc.size() : m_readCoff.m_symListVar.size();
    }
    else
    {
        return;
    }

    if (!size) return;

    switch (pLst->size)
    {
    case 2: bits = 16; break;
    case 4: bits = 32; break;
    default: bits = 8; break;
    }

    len = sprintf (buff, "mem dump %x %d %d", pLst->addr, pLst->size, bits);
    pMainDlg->SendString (buff, len);
}

#if defined(INC_MEM_DUMP) // [LV]DUMP
void CDlgElfSymbol::OnBtnMonitor() 
{
    ELF_SYMBOL *pLst;
    UINT32      size;
    POSITION    pos;
    UINT32      addr[10], idx;
    UINT32      bit32, bit16, bit8, bitAny;
    UINT32      cnt = 0;
    char        cmd[256], *ptr = cmd;    

    if (0 == m_fileType) // ELF
    {
        pLst = m_type ? &m_readElf.m_symListFunc[0] : &m_readElf.m_symListVar[0];
        size = m_type ? m_readElf.m_symListFunc.size() : m_readElf.m_symListVar.size();
    }
    else if (1 == m_fileType) // COFF
    {
        pLst = m_type ? &m_readCoff.m_symListFunc[0] : &m_readCoff.m_symListVar[0];
        size = m_type ? m_readCoff.m_symListFunc.size() : m_readCoff.m_symListVar.size();
    }
    else
    {
        return;
    }

	if (m_lstSym.GetSelectedCount() == 0)
	{
		return;
	}

    GetDlgItemText (IDC_BTN_MONITOR, cmd, sizeof (cmd));

    if (!strcmp (cmd, "Monitor On"))
    {
        SetDlgItemText (IDC_BTN_MONITOR, "Monitor Off");
        bit32 = bit16 = bit8 = bitAny = 0;

        pos = m_lstSym.GetFirstSelectedItemPosition();	

        while (pos) 
        {
            idx = m_lstSym.GetNextSelectedItem (pos);
            
            addr[cnt] = pLst[idx].addr;
            
            switch (pLst[idx].size)
            {
            case 1: bit8++; break;
            case 2: bit16++; break;
            case 4: bit32++; break;
            default: bitAny++; break;
            }
            
            cnt++;
            if (cnt == 10) break;        
        }    

        if (!cnt) return;

        if (bitAny) { bitAny = 32; pMainDlg->m_memBits = 2; }
        else if (bit8 && !bit16 && !bit32) { bitAny = 8; pMainDlg->m_memBits = 0; }
        else if (!bit8 && bit16 && !bit32) { bitAny = 16; pMainDlg->m_memBits = 1; }
        else if (!bit8 && !bit16 && bit32) { bitAny = 32; pMainDlg->m_memBits = 2; }
        else if (bit8 && bit16 && !bit32)  { bitAny = 16; pMainDlg->m_memBits = 1; }
        else { bitAny = 32; pMainDlg->m_memBits = 2; }
        
        pMainDlg->m_dlgMemDump.m_cboBits.SetCurSel (pMainDlg->m_memBits);
        pMainDlg->m_dlgMemDump.SetAddress (addr, cnt, 1);
        pMainDlg->m_dlgMemDump.m_period = pMainDlg->m_memPeriod = 1;
        pMainDlg->m_dlgMemDump.UpdateData (FALSE);
        
        ptr += sprintf (ptr, "mem cget %x", addr[0]);
        for (idx = 1; idx < cnt; idx++)
        {
            ptr += sprintf (ptr, ",%x", addr[idx]);
        }
        ptr += sprintf (ptr, " %d 1", bitAny);

        pMainDlg->SendString (cmd, ptr - cmd);

        pMainDlg->m_bDumpView = 1;
    }
    else
    {
        SetDlgItemText (IDC_BTN_MONITOR, "Monitor On");
        pMainDlg->m_dlgMemDump.m_period = pMainDlg->m_memPeriod = 1;
        pMainDlg->m_dlgMemDump.UpdateData (FALSE);
        pMainDlg->m_bDumpView = 1;        
        pMainDlg->SendString ("mem cget 0 32 0", sizeof ("mem cget 0 32 0")-1);
    }
}
#endif

void CDlgElfSymbol::OnClickListSymbol(NMHDR* pNMHDR, LRESULT* pResult) 
{
    int temp;
    
    if (m_lstSym.GetItemCount() <= 0)
    {
        return;
    }

    temp = m_lstSym.GetSelectionMark();
    if (temp >= 0)
    {
	    m_selIdx = temp;
    }
	
	*pResult = 0;
}

void CDlgElfSymbol::OnDblclkListSymbol(NMHDR* pNMHDR, LRESULT* pResult) 
{
    int temp;
    
    if (m_lstSym.GetItemCount() <= 0)
    {
        return;
    }

    temp = m_lstSym.GetSelectionMark();
    if (temp >= 0)
    {
        m_selIdx = temp;
    }

    if (m_type)
    {
#if defined(INC_READ_ELF) // [LV]ELF
        if (0 == m_fileType) // ELF
        {
            pMainDlg->m_dlgListViewer.SetAddress (m_readElf.m_symListFunc[m_selIdx].addr);
        }
        else if (1 == m_fileType) // COFF
        {
            pMainDlg->m_dlgListViewer.SetAddress (m_readCoff.m_symListFunc[m_selIdx].addr);
        }
        else
        {
            return;
        }
#else
        return;
#endif
    }
    else
    {
        OnBtnDump ();
    }
    
	*pResult = 0;
}

void CDlgElfSymbol::OnColumnclickListSymbol(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;

    if (pNMListView->iSubItem > 0)
    {
        if (0 == m_fileType) // ELF
        {
            m_readElf.Sort (pNMListView->iSubItem-1);
        }
        else if (1 == m_fileType) // COFF
        {
            m_readCoff.Sort (pNMListView->iSubItem-1);
        }
    }
    m_lstSym.Invalidate ();
	
	*pResult = 0;
}

void CDlgElfSymbol::OnDestroy() 
{
	CDialog::OnDestroy();
#if defined(INC_READ_ELF) // [LV]ELF
	GetWindowRect (&pMainDlg->m_wndPosElf);
#endif
}

void CDlgElfSymbol::OnClose() 
{
#if defined(INC_READ_ELF) // [LV]ELF
    pMainDlg->m_bWndOpenElf = FALSE;
#endif
	CDialog::OnClose();
}

void CDlgElfSymbol::OnBtnSize() 
{
    ELF_SYMBOL *pLst;
    UINT32      size;
    POSITION    pos;
    UINT32      idx;
    UINT32      totalSize = 0;

    if (0 == m_fileType) // ELF
    {
        pLst = m_type ? &m_readElf.m_symListFunc[0] : &m_readElf.m_symListVar[0];
        size = m_type ? m_readElf.m_symListFunc.size() : m_readElf.m_symListVar.size();
    }
    else if (1 == m_fileType) // COFF
    {
        pLst = m_type ? &m_readCoff.m_symListFunc[0] : &m_readCoff.m_symListVar[0];
        size = m_type ? m_readCoff.m_symListFunc.size() : m_readCoff.m_symListVar.size();
    }
    else
    {
        return;
    }

	if (m_lstSym.GetSelectedCount() == 0)
	{
		return;
	}

    pos = m_lstSym.GetFirstSelectedItemPosition();	

    while (pos) 
    {
        idx = m_lstSym.GetNextSelectedItem (pos);
        
        totalSize += pLst[idx].size;
    }   	

    CString str;
    str.Format ("Size of selected items = %d bytes", totalSize);
    AfxMessageBox (str);
}

char* CDlgElfSymbol::FindFunction (char *str, UINT32 *pAaddr, BOOL bViewWin)
{
    char       *tok;
    UINT32      addr;
    UINT32      i;
    int         j;
    ELF_SYMBOL *pLst;
    UINT32      size;

    if (0 == m_fileType) // ELF
    {
        pLst = &m_readElf.m_symListFunc[0];
        size = m_readElf.m_symListFunc.size();
    }
    else if (1 == m_fileType) // COFF
    {
        pLst = &m_readCoff.m_symListFunc[0];
        size = m_readCoff.m_symListFunc.size();
    }
    else
    {
        return "error";
    }

    *pAaddr = 0;
    if (!size)
    {
        return "empty";
    }
    /* 05CEA740 E:000, 0x40029060*/
    #define SEP "[]/-+*#>=:,.() \t\n\r"
    
    str += 11;
    tok = strtok (str, SEP);
    while (tok && tok[0])
    {
        if (!strncmp (tok, "0x", 2))
        {
            addr = pMainDlg->StrToHex (&tok[2]);
        }
        tok = strtok (NULL, SEP);
    }

    if (0 == m_fileType) // ELF
    {
        m_readElf.Sort (0); /* addr sort */
    }
    else if (1 == m_fileType) // COFF
    {
        m_readCoff.Sort (0); /* addr sort */
    }

    for (i = 0; i < size - 1; i++)
    {
        if (pLst[i].addr <= addr && pLst[i+1].addr >= addr)
        {
            if (bViewWin)
            {
                while (1)
                {
                    j = m_lstSym.GetNextItem (-1, LVIS_SELECTED);
                    if (j < 0) break;
                    m_lstSym.SetItemState (j, 0, LVIS_SELECTED);
                }
                m_type = 1;
                m_cboSymType.SetCurSel (m_type); /* function */
                m_lstSym.SetItemCount (size);
                m_lstSym.SetItemState (i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                m_lstSym.EnsureVisible (i, TRUE);
                ShowWindow (SW_SHOW);       
            }
            *pAaddr = pLst[i].addr; 
            return pLst[i].name;
        }
    }  
    return "unknown";
}

void CDlgElfSymbol::Copy (void) 
{	    
    static const char *format[] = {"%s, ", "%s, ", "%s\r\n"};
    POSITION    pos;    
    UINT        idx, j;
    CListCtrl   *pList;
	char		*str, *ptr;

    pList = &m_lstSym;

	if (pList->GetSelectedCount() == 0)
	{
		return;
	}

    pos = pList->GetFirstSelectedItemPosition();	

    if (pos == NULL)
    {
        return;
    }

    str = (char*)malloc (pList->GetSelectedCount() * (65));

	if (!str)
	{
		AfxMessageBox ("Memory allocation failed !!");
		return;
	}

	ptr = str;

    while (pos != NULL)
    {        
        idx = pList->GetNextSelectedItem (pos);        
        for (j = 1; j <= 3; j++)
        {
            ptr += sprintf (ptr, format[j-1], pList->GetItemText (idx, j));            
        }
    } 
    pMainDlg->ToClipboard (str);
	free (str);
}


BOOL CDlgElfSymbol::PreTranslateMessage(MSG* pMsg)
{
	switch (pMsg->message)
	{
	case WM_KEYDOWN:
		if (GetAsyncKeyState(VK_CONTROL))
		{
			if (pMsg->wParam == 'C') /* CTRL_C */
			{
				Copy ();
				return TRUE;
			}
			return FALSE;
		}
		else if (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_ESCAPE)
		{
			return FALSE;
		}
		break;

	case WM_KEYUP:
		if (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_ESCAPE)
		{
			return FALSE;
		}
	}

	return CDialog::PreTranslateMessage(pMsg);
}
