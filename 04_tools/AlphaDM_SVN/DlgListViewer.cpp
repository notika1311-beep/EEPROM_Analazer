// DlgListViewer.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgListViewer.h"
#include "r2ddlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgListViewer dialog

extern CR2DDlg *pMainDlg;

CDlgListViewer::CDlgListViewer(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgListViewer::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgListViewer)
		// NOTE: the ClassWizard will add member initialization here
        m_pLineIndex = NULL;
	//}}AFX_DATA_INIT
}


void CDlgListViewer::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgListViewer)
	DDX_Control(pDX, IDC_LIST_SRC, m_lstSrc);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgListViewer, CDialog)
	//{{AFX_MSG_MAP(CDlgListViewer)
	ON_NOTIFY(LVN_GETDISPINFO, IDC_LIST_SRC, OnGetdispinfoListSrc)
	ON_WM_SIZE()
	ON_WM_DESTROY()
	ON_WM_CLOSE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgListViewer message handlers

void CDlgListViewer::OnGetdispinfoListSrc(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_DISPINFO* pDispInfo = (LV_DISPINFO*)pNMHDR;

	LV_ITEM* pItem= &(pDispInfo)->item;
    
    int itemid = pItem->iItem;
	
    if (pItem->mask & LVIF_TEXT)
    {
        char temp[256], stemp[256], *src, *dst = temp;
        FILE *fp = fopen (m_fileName+".list", "rb");
        if (!fp) 
        {
            fp = fopen (m_fileName+".lst", "rb");
            if (!fp)
            {
                return;
            }
        }
        
        fseek (fp, m_pLineIndex[itemid], SEEK_SET);
        stemp[0] = 0;
        fgets (stemp, sizeof (stemp), fp);
        fclose (fp);

        src = stemp;
        dst += sprintf (dst, "%8d: ", itemid+1);
        
        while (*src)
        {
            if (*src == '\t') 
            {
                *dst++ = ' ';
                *dst++ = ' ';
                *dst++ = ' ';
                *dst++ = ' ';                
            }
            else
            {
                *dst++ = *src;
            }
            src++;
        }
        *dst = 0;

        lstrcpyn (pItem->pszText, temp, pItem->cchTextMax);
    }
	
	*pResult = 0;
}

void CDlgListViewer::OnSize(UINT nType, int cx, int cy) 
{
	CDialog::OnSize(nType, cx, cy);

    if (!IsWindowVisible())
    {
        return;
    }    

    RECT    rt;
    
    GetClientRect (&rt);
    rt.top = 25;
    m_lstSrc.MoveWindow (&rt); 
    m_lstSrc.SetColumnWidth (0, rt.right - rt.left-25);

    CWnd *pWnd = GetDlgItem(IDC_EDIT_FIND_STRING);
    rt.top = 0;
    rt.left = 50;
    rt.bottom = 23;
    pWnd->MoveWindow (&rt);
}
void CDlgListViewer::OnDestroy() 
{
#if defined(INC_READ_ELF) // [LV]ELF
    GetWindowRect (&pMainDlg->m_wndPosListViewer);	
#endif
    
	CDialog::OnDestroy();    	
}

void CDlgListViewer::OnClose() 
{
	// TODO: Add your message handler code here and/or call default
	
	CDialog::OnClose();
}

BOOL CDlgListViewer::BuildLineIndex (FILE *fp)
{
    UINT32 line = 0;
    char buff[4096];

    while (!feof (fp))
    {
        fgets (buff, sizeof (buff), fp);
        line++;
    }

    m_line = line;
    
    fseek (fp, 0, SEEK_SET);

    m_pLineIndex = (UINT32*)malloc (line * 4);
    if (!m_pLineIndex)
    {
        AfxMessageBox ("Memory alloc failed for building Line index !");
        return FALSE;
    }

    line = 0;
    m_pLineIndex[line++] = 0;
    while (!feof (fp))
    {
        fgets (buff, sizeof (buff), fp);
        m_pLineIndex[line] = ftell (fp);
        line++;
    }
    
    fseek (fp, 0, SEEK_SET);

    m_lstSrc.SetItemCount (m_line);

    return TRUE;
}

void CDlgListViewer::FindString (BOOL bFind)
{
    char    find[1024], buff[4096], *ptr;
    FILE    *fp;
    UINT32  line=0;

    if (bFind)
    {
        find[0] = 0;
        GetDlgItemText (IDC_EDIT_FIND_STRING, find, sizeof (find)-1);
        ptr = trimLeft (find);
        trimRight (ptr);

        if (ptr[0] == 0) return;
    }

    fp = fopen (m_fileName+".list", "rb");
    if (!fp) 
    {
        fp = fopen (m_fileName+".lst", "rb");
        if (!fp)
        {
            return;
        }
    }

    if (!m_pLineIndex)
    {
        if (!BuildLineIndex (fp))
        {
            fclose (fp);
            return;
        }
    }

    if (bFind)
    {
        while (!feof (fp))
        {
            fgets (buff, sizeof (buff), fp);            
            if (strstr (buff, ptr))
            {
                m_lstSrc.SetItemState (line, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                m_lstSrc.EnsureVisible (line, TRUE);
                break;
            }
            line++;        
        }
    }
    
    ShowWindow (SW_SHOW);
    SendMessage (WM_SIZE, 0, 0);

    fclose (fp);
}

void CDlgListViewer::SetAddress (UINT32 addr)
{
    FILE    *fp;
    char    saddr[10], saddr2[10];
    char    buff[4096];
    UINT32  line=0;

    int Item;

    while ((Item = m_lstSrc.GetNextItem (-1, LVNI_SELECTED)) != -1)
    {
        m_lstSrc.SetItemState (Item, 0, LVIS_SELECTED);
    }
        
    fp = fopen (m_fileName+".list", "rb");
    if (!fp) 
    {
        fp = fopen (m_fileName+".lst", "rb");
        if (!fp)
        {
            return;
        }
    }

    if (!m_pLineIndex)
    {
        if (!BuildLineIndex (fp))
        {
            fclose (fp);
            return;
        }
    }

    sprintf (saddr, "%08x:", addr);
    sprintf (saddr2, "%8x:", addr-1); /* gcc특성 주소가 1바이트 밀림 */

    while (!feof (fp))
    {
        fgets (buff, sizeof (buff), fp);            
        if (!strncmp (saddr, buff, 9) || !strncmp (saddr2, buff, 9) || !strncmp (saddr, &buff[10], 9))
        {
            m_lstSrc.SetItemState (line, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            m_lstSrc.EnsureVisible (line, TRUE);
            break;
        }
        line++;        
    }
    
    ShowWindow (SW_SHOW);
    SendMessage (WM_SIZE, 0, 0);

    fclose (fp);
}

BOOL CDlgListViewer::OnInitDialog() 
{
	CDialog::OnInitDialog();

#define LVS_EX_DOUBLEBUFFER     0x00010000
        
    ListView_SetExtendedListViewStyle (m_lstSrc.m_hWnd, LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);

    m_lstSrc.InsertColumn (0, "", LVCFMT_LEFT, 300);
    m_lstSrc.SetItemCount (0);

    m_fileName = "";
    	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgListViewer::SetFileName (CString elfFileName)
{
    m_fileName = elfFileName.Left (elfFileName.GetLength () - 4);
    if (m_pLineIndex)
    {
        free (m_pLineIndex);
        m_pLineIndex = NULL;
    }

    //FindString (FALSE);
}


void CDlgListViewer::Copy (void) 
{	
	POSITION    pos;    
    UINT        idx;
	char		*str, *ptr, tmp[4096];
    FILE        *fp;

	if (m_lstSrc.GetSelectedCount() == 0)
	{
		return;
	}

    pos = m_lstSrc.GetFirstSelectedItemPosition();	

    if (pos == NULL)
    {
        return;
    }

    str = (char*)malloc (m_lstSrc.GetSelectedCount() * 1024);

	if (!str)
	{
		AfxMessageBox ("Memory allocation failed !!");
		return;
	}

    fp = fopen (m_fileName+".list", "rb");
    if (!fp) 
    {
        fp = fopen (m_fileName+".lst", "rb");
        if (!fp)
        {
            free (str);
            return;
        }
    }

	ptr = str;

    while (pos != NULL)
    {        
        idx = m_lstSrc.GetNextSelectedItem (pos);
        fseek (fp, m_pLineIndex[idx], SEEK_SET);
        fgets (tmp, sizeof (tmp), fp);
        ptr += sprintf (ptr, "%s\r\n", tmp);
    } 
    pMainDlg->ToClipboard (str);
	free (str);
    fclose (fp);
}


BOOL CDlgListViewer::PreTranslateMessage(MSG* pMsg) 
{
    switch (pMsg->message)
    {
    case WM_KEYDOWN:        
        if (GetAsyncKeyState (VK_CONTROL))
        {
            if (pMsg->wParam == 'C') /* CTRL_C */
            {
                Copy ();
                return TRUE;
            }
            return FALSE;
        }
        else if (pMsg->wParam == VK_RETURN)
        {
            FindString (TRUE);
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

