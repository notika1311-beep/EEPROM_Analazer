// DlgVT100.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgVT100.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgVT100 dialog


CDlgVT100::CDlgVT100(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgVT100::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgVT100)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT

    m_vt100Buff = (char (*)[VT100_MAXX+1])malloc(sizeof(*m_vt100Buff) * VT100_MAXY);

    m_maxx = VT100_DEF_MAXX;
    m_maxy = VT100_DEF_MAXY;
}


CDlgVT100::~CDlgVT100()
{
    if (NULL != m_vt100Buff)
    {
        free(m_vt100Buff);
        m_vt100Buff = NULL;
    }
}


void CDlgVT100::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgVT100)
	DDX_Control(pDX, IDC_LIST_DISP, m_lstDisp);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgVT100, CDialog)
	//{{AFX_MSG_MAP(CDlgVT100)
	ON_NOTIFY(LVN_GETDISPINFO, IDC_LIST_DISP, OnGetdispinfoListDisp)	
	ON_BN_CLICKED(IDC_BTN_CLEAR, OnBtnClear)
	ON_WM_CLOSE()
	ON_WM_DESTROY()
	ON_WM_SIZE()
	//}}AFX_MSG_MAP
	ON_WM_TIMER()
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgVT100 message handlers
extern CR2DDlg *pMainDlg;

BOOL CDlgVT100::OnInitDialog() 
{
	CDialog::OnInitDialog();

    m_cx = m_cy = 1;

    VT100ScreenClear ();

    m_lstDisp.InsertColumn (0, "",LVCFMT_LEFT, (int)(m_maxx * 7.1)); // warning C4244: 'argument': conversion from 'double' to 'int', possible loss of data
	m_lstDisp.SetItemCount (m_maxy);
    SetTimer (1, 100, NULL);
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgVT100::OnGetdispinfoListDisp(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_DISPINFO* pDispInfo = (LV_DISPINFO*)pNMHDR;

	LV_ITEM* pItem= &(pDispInfo)->item;
    
    int itemid = pItem->iItem;
	
    if (pItem->mask & LVIF_TEXT)
    {
        CString text ="", temp;
		
        switch (pItem->iSubItem)
        {
        case 0: /* no */
            text.Format ("%s", m_vt100Buff[itemid]);
            break; 
        }
		
        lstrcpyn (pItem->pszText, text, pItem->cchTextMax);
    }

	*pResult = 0;
}

void CDlgVT100::VT100ScreenClear (void)
{
    UINT32 i;
    
    memset (&m_vt100Buff[0][0], ' ', sizeof(*m_vt100Buff) * VT100_MAXY);
    
    for (i = 0; i < m_maxy; i++)
    {
        m_vt100Buff[i][m_maxx] = 0;        
    }     
}

int isInChar (char *str, char cmp, int len)
{
	int i = 0;

	while (i < len)
	{
		if (str[i] == cmp)
		{
			return i;
		}
		i++;
	}
	return -1;
}

void CDlgVT100::Scroll (void)
{
    memmove (m_vt100Buff[0], m_vt100Buff[1], m_maxx*(m_maxy-1));
    memset (m_vt100Buff[m_maxy-1], ' ', m_maxx);    
}

void CDlgVT100::ParseVT100 (char *str, int size)
{
    UINT32  fsm = 0;
    UINT32  i;
    char    *stStr;

    if ((pMainDlg->m_bReportView || pMainDlg->m_bProfileView || pMainDlg->m_bDumpView) && !IsWindowVisible ())
	{
		ShowWindow (SW_SHOW);
	}

    while (*str && size > 0)
    {       
        stStr = str;
        
        if (size >= 3 && str[0] == 0x1b && str[1] == '[')
        {
            if (str[2] == 's') /* push position */
            {
                m_pcx = m_cx;
                m_pcy = m_cy;
				str++;
            }
            else if (str[2] == 'u') /* pop position */
            {
                m_cx = m_pcx;
                m_cy = m_pcy;
				str++;
            }
            else if (str[2] == 'K') /* clear line from to end */
            {
				for (i = m_cx; i <= m_maxx; i++)
				{
					m_vt100Buff[m_cy-1][i-1] = ' ';
				}
				str++;
            }
            else if (str[2] == '2' && str[3] == 'J') /* clear screen */
            {
                VT100ScreenClear ();
				str += 2;
            }
			else if (size >= 6)
			{
				int pos1, pos2;

				pos1 = isInChar (&str[2], ';', 3);
				if (pos1 != -1 && pos1 < 3)
				{
					pos2 = isInChar (&str[3+pos1], 'H', 3); /* ^[yy;xxH gotoxy */

					if (pos2 != -1 && pos2 < 3)
					{
						int y,x;

						str[2+pos1] = 0;
						str[3+pos1+pos2] = 0;
                        
						y = atoi (&str[2]);
						x = atoi (&str[3+pos1]);					
                        
                        if (x > 0 && x < (int)(m_maxx+1) && y > 0 && y < (int)(m_maxy+1)) // warning C4018: '<': signed/unsigned mismatch
                        {
						    m_cx = x;
						    m_cy = y;
                        }
                        
						str += pos1 + pos2 + 2;
					}
				}
			}
			str += 2;
        }
        else if (*str == 0x0A)
        {
            m_cx = 0;
            m_cy++;
            if (m_cy > m_maxy)
            {
				m_cy = m_maxy;
                Scroll ();
            }
			str++;
        }
        else if (*str == 0x0D)
        {
            m_cx = 0;
			str++;
        }
        else
        {
			m_vt100Buff[m_cy-1][m_cx-1] = *str;
			m_cx++;
			if (m_cx == m_maxx+1)
			{
				m_cx = 1;
				
				m_cy++;
                if (m_cy > m_maxy)
                {
					m_cy = m_maxy;
                    Scroll ();
                }
			}
			str++;
        }        
        size -= str - stStr;
    }

    for (i = 0; i < m_maxy; i++)
    {
        m_vt100Buff[i][m_maxx] = 0;
    }

    m_lstDisp.Invalidate (FALSE);
}

void CDlgVT100::OnBtnClear() 
{
	VT100ScreenClear();
	m_lstDisp.Invalidate (FALSE);	
}


void CDlgVT100::OnClose() 
{
	// TODO: Add your message handler code here and/or call default
	
	CDialog::OnClose();
}

void CDlgVT100::OnDestroy() 
{
	CDialog::OnDestroy();	
#if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
	GetWindowRect (&pMainDlg->m_wndPosReport);
#endif
}

void CDlgVT100::ReSize (void)
{
    CRect rc1, rc2;
    CWnd  *pCtl;        
    
    GetClientRect (&rc1);

    pCtl = GetDlgItem (IDC_LIST_DISP);

    rc1.top += 30;
    pCtl->MoveWindow (&rc1);

    rc1.top -= 30;
    rc1.top += 2;

    pCtl = GetDlgItem (IDC_BTN_CLEAR);
    rc2.left = rc1.right-65;
    rc2.right = rc2.left + 60;
    rc2.top = rc1.top + 2;
    rc2.bottom = rc2.top + 25;
    
    pCtl->MoveWindow (&rc2);
}

void CDlgVT100::OnSize(UINT nType, int cx, int cy) 
{
	CDialog::OnSize(nType, cx, cy);
	
    if (!IsWindowVisible())
    {
        return;
    }
    
    ReSize ();
}

void CDlgVT100::SetVT100Size (UINT32 maxx, UINT32 maxy)
{
    m_maxx = maxx;
    m_maxy = maxy;

    if (m_maxx > VT100_MAXX)
    {
        m_maxx = VT100_MAXX;
    }
    else if (m_maxx == 0)
    {
        m_maxx = VT100_DEF_MAXX;
    }

    if (m_maxy > VT100_MAXY)
    {
        m_maxy = VT100_MAXY;
    }    
    else if (m_maxy == 0)
    {
        m_maxy = VT100_DEF_MAXY;
    }    
    
    VT100ScreenClear ();
}

void CDlgVT100::GetVT100Size (UINT32 *maxx, UINT32 *maxy)
{
    *maxx = m_maxx;
    *maxy = m_maxy;
}



void CDlgVT100::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == 1)
    {
        ReSize ();
        KillTimer (1);
    }
        
	CDialog::OnTimer(nIDEvent);
}

