// ListCtrlEx.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "ListCtrlEx.h"
#include "r2ddlg.h"
#include "dlgmacro.h"

#if defined(PSASN1) //ASN.1 For PS
#include "./PS/pslogapi.h"
#endif

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define MAX_LINE        99999999

/////////////////////////////////////////////////////////////////////////////
// CListCtrlEx
extern CR2DDlg *pMainDlg;

CListCtrlEx::CListCtrlEx()
{
    m_mode = LM_MDP;
    m_scrollMode = 0;
#if defined(INC_MACRO) // [LV]MACRO
    m_pMacroWnd = NULL;
#endif
}

CListCtrlEx::~CListCtrlEx()
{
}

void CListCtrlEx::SetColorMode (LIST_MODE mode, void *pWnd)
{
    m_mode = mode;
#if defined(INC_MACRO) // [LV]MACRO
    if (pWnd)
    {
        m_pMacroWnd = pWnd;
    }
#else
    (void)pWnd;
#endif
}

void CListCtrlEx::SetItemCount (int nItems)
{
    if (nItems <= MAX_LINE)
    {
        CListCtrl::SetItemCount (nItems);
    }
    else
    {
        CListCtrl::SetItemCount (MAX_LINE);
    }
}

BEGIN_MESSAGE_MAP(CListCtrlEx, CListCtrl)
	//{{AFX_MSG_MAP(CListCtrlEx)
		//ON_NOTIFY_REFLECT(NM_CUSTOMDRAW, OnCustomDrawList)
		ON_WM_DRAWITEM()
		ON_WM_VSCROLL()
		ON_WM_ERASEBKGND()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CListCtrlEx message handlers

void CListCtrlEx::OnCustomDrawList (NMHDR* pNMHDR, LRESULT* pResult)
{
	NMLVCUSTOMDRAW* pLVCD = reinterpret_cast<NMLVCUSTOMDRAW*>(pNMHDR);

	// Take the default processing unless we set this to something else below.
	*pResult = 0;

    /* use Drawitem, so just return*/
    return;    

	// First thing - check the draw stage. If it's the control's prepaint
	// stage, then tell Windows we want messages for every item.
	if (CDDS_PREPAINT == pLVCD->nmcd.dwDrawStage)
	{
		*pResult = CDRF_NOTIFYITEMDRAW;
	}
	else if (CDDS_ITEMPREPAINT == pLVCD->nmcd.dwDrawStage)
	{
		// This is the prepaint stage for an item. Here's where we set the
		// item's text color. Our return value will tell Windows to draw the
		// item itself, but it will use the new color we set here.
		// We'll cycle the colors through red, green, and light blue.
		COLORREF crText;
		COLORREF crTextBk;

		char str[128];

		//GetItemText (pLVCD->nmcd.dwItemSpec, 0, str, sizeof(str));
        
		crText = RGB(0, 0, 0);
		crTextBk = RGB(255, 255, 255);

        switch (m_mode)
        {
        case LM_MDP:
            if (pMainDlg)
            {
                pMainDlg->GetMdpString (pLVCD->nmcd.dwItemSpec, str, 16);
            }            
    		if (str[10] == ':')
    		{
    			if (str[9] == 'T')		{crTextBk = RGB(214, 232, 255); }
				else if (str[9] == 'E')	{crText = RGB(255, 255, 255); crTextBk = RGB(255, 0, 0); }
    			else if (str[9] == 'W')	{crTextBk = RGB(112, 224, 255); }				
    			else if (str[9] == 'I')	{crTextBk = RGB(141, 255, 128);}
    			else if (str[9] == 'N')	{crTextBk = RGB(255, 250, 153);}
    		}
            break;
            
        case LM_FDP:
            if (pMainDlg)
            {
                pMainDlg->GetFdpString (pLVCD->nmcd.dwItemSpec, str, 16);
            }       

			if (str[9] == '~')		{crTextBk = RGB(214, 232, 255); }
			else if (str[9] == '!')	{crText = RGB(255, 255, 255); crTextBk = RGB(255, 0, 0);}			
			else if (str[9] == '*')	{crTextBk = RGB(112, 224, 255); }
			else if (str[9] == '@')	{crTextBk = RGB(141, 255, 128);}
			else if (str[9] == '-')	{crTextBk = RGB(255, 250, 153);}
			else if (str[9] == '#') { crTextBk = RGB(192, 192, 192); }
			else if (str[9] == '&') { crTextBk = RGB(0xD4, 0xAF, 0x37); }

			break;

        case LM_PSP:
#if defined(PSASN1) //ASN.1 For PS
            if (pMainDlg)
            {
                pMainDlg->GetPsLogString(pLVCD->nmcd.dwItemSpec, str, 16);
            }

            switch (str[9])
            {
            default:
            case PSLOG_TYPE_ERROR:
                crText = RGB(255, 255, 255); crTextBk = RGB(255, 0, 0);
                break;
            case PSLOG_TYPE_MESSAGE:
                break;
            case PSLOG_TYPE_TRACE:
                crTextBk = RGB(214, 232, 255);
                break;
            case PSLOG_TYPE_RRC:
                crTextBk = RGB(255, 192, 192);
                break;
            case PSLOG_TYPE_NAS:
                crTextBk = RGB(112, 224, 255);
                break;
            case PSLOG_TYPE_IP:
                crTextBk = RGB(141, 255, 128);
                break;
            case PSLOG_TYPE_USIM:
                crTextBk = RGB(192, 192, 192);
                break;
            }
#endif
            break;
        }
		
		// Store the color back in the NMLVCUSTOMDRAW struct.
		pLVCD->clrText = crText;
		pLVCD->clrTextBk = crTextBk;

		// Tell Windows to paint the control itself.
		*pResult = CDRF_DODEFAULT;
	}
}

void CListCtrlEx::DrawItem (LPDRAWITEMSTRUCT lpDrawItemStruct)
{
    CDC*    pDC = CDC::FromHandle (lpDrawItemStruct->hDC);
    CRect   rcItem (lpDrawItemStruct->rcItem);
    int     nItem = lpDrawItemStruct->itemID;
    LV_ITEM lvi;    
    int     nSavedDC = pDC->SaveDC();
    BOOL    bHighlight;
    CRect   rcBounds, rcLabel, rcIcon;
    CRect   rcHighlight;
    CRect   rcWnd; 
    int     offset;
    CRgn    rgn;
    CString sLabel;
    LV_COLUMN lvc;

    COLORREF crText;
    COLORREF crTextBk; 
    char    str[128];

    typedef enum
    {
        DBGC_CLEAR,
        DBGC_ERR,
        DBGC_WARN,
        DBGC_TRACE,
        DBGC_INFO,
        DBGC_NONE,
        DBGC_ADD1,
        DBGC_ADD2,
        DBGC_ADD3,
        DBGC_NO
    }
    DGBLVL_COLOR;
    static const COLORREF colorTheme[2][DBGC_NO][2] = 
    {
#if 0
        {
            {RGB(0, 0, 0),          RGB(255, 255, 255)},
            {RGB(255, 255, 255),    RGB(255, 0, 0)},
            {RGB(0, 0, 0),          RGB(112, 224, 255)},
            {RGB(0, 0, 0),          RGB(214, 232, 255)},
            {RGB(0, 0, 0),          RGB(141, 255, 128)},
            {RGB(0, 0, 0),          RGB(255, 250, 153)},
            {RGB(0, 0, 0),          RGB(192, 192, 192)},
            {RGB(0, 0, 0),          RGB(212, 175, 55)},
            {RGB(0, 0, 0),          RGB(255, 192, 192)}
        }
        ,
        {
            {RGB(255, 255, 255),    RGB(0, 0, 0)},
            {RGB(255, 0, 0),        RGB(0, 0, 0)},
            {RGB(255, 0, 255),      RGB(0, 0, 0)},
            {RGB(0, 255, 255),      RGB(0, 0, 0)},
            {RGB(0, 200, 0),        RGB(0, 0, 0)},
            {RGB(200, 200, 0),      RGB(0, 0, 0)},
            {RGB(0, 0, 0),          RGB(192, 192, 192)},
            {RGB(0, 0, 0),          RGB(212, 175, 55)},
            {RGB(255, 255, 0),      RGB(0, 0, 0)}
        }
#else
		{
			{RGB(0, 0, 0),          RGB(255, 255, 255)},
			{RGB(255, 255, 255),    RGB(255, 0, 0)},
			{RGB(0, 0, 0),          RGB(112, 224, 255)},
			{RGB(0, 0, 0),          RGB(214, 232, 255)},
			{RGB(0, 0, 0),          RGB(141, 255, 128)},
			{RGB(0, 0, 0),          RGB(255, 250, 153)},
			{RGB(0, 0, 0),          RGB(192, 192, 192)},
			{RGB(0, 0, 0),          RGB(212, 175, 55)},
			{RGB(0, 0, 0),          RGB(255, 192, 192)}
		}
		,
		{
			{RGB(255, 255, 255),    RGB(0, 0, 0)},
			{RGB(255, 0, 0),        RGB(0, 0, 0)},
			{RGB(255, 0, 255),      RGB(0, 0, 0)},
			{RGB(0, 255, 255),      RGB(0, 0, 0)},
			{RGB(0, 200, 0),        RGB(0, 0, 0)},
			{RGB(200, 200, 0),      RGB(0, 0, 0)},
			{RGB(0, 0, 0),          RGB(192, 192, 192)},
			{RGB(0, 0, 0),          RGB(212, 175, 55)},
			{RGB(255, 255, 0),      RGB(0, 0, 0)}
		}
#endif
    };    

    THEME   colorThmNo = pMainDlg->m_theme;
    
    /* Get item image and state info */
    lvi.mask = LVIF_IMAGE | LVIF_STATE;
    lvi.iItem = nItem;
    lvi.iSubItem = 0;
    lvi.stateMask = 0xFFFF;     /* get all state flags */
    GetItem (&lvi);
    
    bHighlight =((lvi.state & LVIS_DROPHILITED)|| 
                ((lvi.state & LVIS_SELECTED) && ((GetFocus() == this) || (GetStyle() & LVS_SHOWSELALWAYS))));
    
    /* Get rectangles for drawing */
    
    GetItemRect (nItem, rcBounds, LVIR_BOUNDS);
    GetItemRect (nItem, rcLabel, LVIR_LABEL);
    GetItemRect (nItem, rcIcon, LVIR_ICON);
    CRect rcCol ( rcBounds ); 
    
    sLabel      = GetItemText (nItem, 0);    
    offset      = 0;//pDC->GetTextExtent(_T(" "), 1 ).cx*2;
    rcHighlight = rcBounds;
    rcHighlight.left = rcLabel.left;
    
    switch (m_mode)
    {
    case LM_MDP:
        crText = colorTheme[colorThmNo][DBGC_CLEAR][0]; 
        crTextBk = colorTheme[colorThmNo][DBGC_CLEAR][1];
        
        if (pMainDlg)
        {
            pMainDlg->GetMdpString (nItem, str, 16);
        }              
		if (str[10] == ':')
		{
			if (str[9] == 'T')		{crText = colorTheme[colorThmNo][DBGC_TRACE][0]; crTextBk = colorTheme[colorThmNo][DBGC_TRACE][1]; }
			else if (str[9] == 'E')	{crText = colorTheme[colorThmNo][DBGC_ERR][0]; crTextBk = colorTheme[colorThmNo][DBGC_ERR][1]; }
			else if (str[9] == 'W')	{crText = colorTheme[colorThmNo][DBGC_WARN][0]; crTextBk = colorTheme[colorThmNo][DBGC_WARN][1]; }
			else if (str[9] == 'I')	{crText = colorTheme[colorThmNo][DBGC_INFO][0]; crTextBk = colorTheme[colorThmNo][DBGC_INFO][1]; }
			else if (str[9] == 'N')	{crText = colorTheme[colorThmNo][DBGC_NONE][0]; crTextBk = colorTheme[colorThmNo][DBGC_NONE][1]; }
		}
        break;
        
    case LM_FDP:
        crText = colorTheme[colorThmNo][DBGC_CLEAR][0]; 
        crTextBk = colorTheme[colorThmNo][DBGC_CLEAR][1];
        
        if (pMainDlg)
        {
            pMainDlg->GetFdpString (nItem, str, 16);
        }                        
		if (str[9] == '~')		{crText = colorTheme[colorThmNo][DBGC_TRACE][0]; crTextBk = colorTheme[colorThmNo][DBGC_TRACE][1]; }
		else if (str[9] == '!')	{crText = colorTheme[colorThmNo][DBGC_ERR][0]; crTextBk = colorTheme[colorThmNo][DBGC_ERR][1]; }		
		else if (str[9] == '*')	{crText = colorTheme[colorThmNo][DBGC_WARN][0]; crTextBk = colorTheme[colorThmNo][DBGC_WARN][1]; }
		else if (str[9] == '@')	{crText = colorTheme[colorThmNo][DBGC_INFO][0]; crTextBk = colorTheme[colorThmNo][DBGC_INFO][1]; }
		else if (str[9] == '-')	{crText = colorTheme[colorThmNo][DBGC_NONE][0]; crTextBk = colorTheme[colorThmNo][DBGC_NONE][1]; }
		else if (str[9] == '#') { crText = colorTheme[colorThmNo][DBGC_ADD1][0]; crTextBk = colorTheme[colorThmNo][DBGC_ADD1][1]; }
		else if (str[9] == '&') { crText = colorTheme[colorThmNo][DBGC_ADD2][0]; crTextBk = colorTheme[colorThmNo][DBGC_ADD2][1]; }
        break;
        
    case LM_PSP:
#if defined(PSASN1) //ASN.1 For PS
        if (pMainDlg)
        {
            pMainDlg->GetPsLogString(nItem, str, 16);
        }

        switch (str[9])
        {
        default:
        case PSLOG_TYPE_ERROR:
            crText = colorTheme[colorThmNo][DBGC_ERR][0];
            crTextBk = colorTheme[colorThmNo][DBGC_ERR][1];
            break;
        case PSLOG_TYPE_MESSAGE:
            crText = colorTheme[colorThmNo][DBGC_CLEAR][0];
            crTextBk = colorTheme[colorThmNo][DBGC_CLEAR][1];
            break;
        case PSLOG_TYPE_TRACE:
            crText = colorTheme[colorThmNo][DBGC_TRACE][0];
            crTextBk = colorTheme[colorThmNo][DBGC_TRACE][1];
            break;
        case PSLOG_TYPE_RRC:
            crText = colorTheme[colorThmNo][DBGC_ADD3][0];
            crTextBk = colorTheme[colorThmNo][DBGC_ADD3][1];
            break;
        case PSLOG_TYPE_NAS:
            crText = colorTheme[colorThmNo][DBGC_WARN][0];
            crTextBk = colorTheme[colorThmNo][DBGC_WARN][1];
            break;
        case PSLOG_TYPE_IP:
            crText = colorTheme[colorThmNo][DBGC_INFO][0];
            crTextBk = colorTheme[colorThmNo][DBGC_INFO][1];
            break;
        case PSLOG_TYPE_USIM:
            crText = colorTheme[colorThmNo][DBGC_ADD1][0];
            crTextBk = colorTheme[colorThmNo][DBGC_ADD1][1];
            break;
        }
#endif
        break;
        
    case LM_STRIPE:
        crText = colorTheme[THM_WHITE][DBGC_CLEAR][0]; 
        crTextBk = colorTheme[THM_WHITE][DBGC_CLEAR][1];
        
#if defined(INC_MACRO) // [LV]MACRO
        if (m_pMacroWnd)
        {
            CDlgMacro *pMacWnd = (CDlgMacro*)m_pMacroWnd;
            
            if (pMacWnd->m_curMacroNo == nItem)
            {
                if (pMacWnd->m_curMacroColor)
                {
                    crText = RGB(255, 255, 255); crTextBk = RGB(255, 0, 0);
                }
            }
            else if (nItem & 1)
            {
                crText = RGB(0, 0, 0); crTextBk = RGB(220, 240, 255);
            }                
        }
#endif
        break;
        
    default:
        crText = colorTheme[THM_WHITE][DBGC_CLEAR][0]; 
        crTextBk = colorTheme[THM_WHITE][DBGC_CLEAR][1];
        break;
    }
    
	if (bHighlight)
	{
        if (m_mode < LM_RESERVE && colorThmNo == THM_BLACK)
        {
            crTextBk |= 0x003F3F3F;
        }
        else 
        {            
    		crTextBk &= 0xFFFEFEFE;
    		crTextBk >>= 1;
            crText = RGB(255, 255, 255);            
        }

		pDC->SetBkColor (crTextBk); 		
	}
	else
	{			
		pDC->SetBkColor (crTextBk); 
	}
	pDC->SetTextColor (crText);
    pDC->FillRect (rcHighlight, &CBrush (crTextBk));
    
    /* Set clip region */
    rcCol.right = rcCol.left + GetColumnWidth (0);
    
    rgn.CreateRectRgnIndirect (&rcCol);
    pDC->SelectClipRgn (&rgn);
    rgn.DeleteObject ();

    /* Draw item label - Column 0 */
    rcLabel.left += offset/2;
    rcLabel.right -= offset;
    
    pDC->DrawText(sLabel,-1,rcLabel, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX | DT_NOCLIP | DT_VCENTER | DT_END_ELLIPSIS);

    /* Draw labels for remaining columns */
    lvc.mask = LVCF_FMT | LVCF_WIDTH;
    
    rcBounds.right = rcHighlight.right > rcBounds.right ? rcHighlight.right :
    rcBounds.right;
    rgn.CreateRectRgnIndirect (&rcBounds);
    pDC->SelectClipRgn (&rgn);
    
    for (int nColumn = 1; GetColumn (nColumn, &lvc); nColumn++)
    {
        rcCol.left = rcCol.right;
        rcCol.right += lvc.cx;
                
        sLabel = GetItemText (nItem, nColumn);
        if (sLabel.GetLength () == 0)
            continue;
        
        /* Get the text justification */
        UINT nJustify = DT_LEFT;
        
        switch (lvc.fmt & LVCFMT_JUSTIFYMASK)
        {
        case LVCFMT_RIGHT:
            nJustify = DT_RIGHT;
            break;
            
        case LVCFMT_CENTER:
            nJustify = DT_CENTER;
            break;
            
        default:
            break;
        }
        
        rcLabel = rcCol;
        rcLabel.left += offset;
        rcLabel.right -= offset;
        
        pDC->DrawText (sLabel, -1, rcLabel, nJustify | DT_SINGLELINE | DT_NOPREFIX | DT_VCENTER | DT_END_ELLIPSIS);
    }
    
    /* Draw focus rectangle if item has focus */
    if (lvi.state & LVIS_FOCUSED && (GetFocus() == this))
    {
        pDC->DrawFocusRect(rcHighlight);
    }
    
    pDC->RestoreDC( nSavedDC );

}

void CListCtrlEx::Scroll (const int iRows, const bool bUp)
{
	CRect rcItem;
    
	GetItemRect (0, rcItem, LVIR_BOUNDS);
    
	int y = iRows * rcItem.Height ();
    
	if (bUp) 
    {
		y *= -1;
	}
    
	CListCtrl::Scroll (CPoint(0, y));
}

BOOL CListCtrlEx::EnsureVisible (int nItem, BOOL bPartialOK)
{
	BOOL retval = CListCtrl::EnsureVisible (nItem, bPartialOK);
 
	if ((GetStyle() & LVS_REPORT) == LVS_REPORT) 
    { 
		int top = GetTopIndex();
		int count = GetCountPerPage();
        
		/* if the item is the top visible item or bottom visible item */
		if (nItem == top || nItem+1 == top + count) 
        {
			if (nItem == top) /* if it's the top item, scroll down */
			{
				Scroll((count / 2), true);
			} 
            else 
            {
				Scroll((count / 2), false);
			}
		}
	}
	return retval;
}

BOOL CListCtrlEx::EnsureVisibleTop (int nItem, BOOL bPartialOK)
{
	BOOL retval = CListCtrl::EnsureVisible (nItem, bPartialOK);
 
	if ((GetStyle() & LVS_REPORT) == LVS_REPORT) 
    { 
		int top = GetTopIndex();
		int count = GetCountPerPage();
        
		/* if the item is the top visible item or bottom visible item */
		if (nItem != top)
        {
    		Scroll(nItem-top, false);
		}
	}
	return retval;
}


void CListCtrlEx::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
    if (nSBCode != SB_ENDSCROLL)
    {
        m_scrollMode = 1;
    }
    else 
    {
        m_scrollMode = 0;
    }
    
    CListCtrl::OnVScroll(nSBCode, nPos, pScrollBar);
}

BOOL CListCtrlEx::OnEraseBkgnd(CDC* pDC) 
{
    CBrush  br;
    CRect   rcCli;
    CRect   rcItemsRect(0, 0, 0, 0);
    int     nHeadHeight = 0;
    int     nItems      = GetItemCount();

    GetClientRect(&rcCli);

    CHeaderCtrl* pHeadCtrl = GetHeaderCtrl();
    if (pHeadCtrl)
    {
        CRect  rcHead;
        pHeadCtrl->GetWindowRect(&rcHead);
        nHeadHeight = rcHead.Height();
    }
    rcCli.top += nHeadHeight;

    if (nItems > 0)
    {
        CPoint  ptItem;
        CRect   rcItem;

        GetItemRect(nItems - 1, &rcItem, LVIR_BOUNDS);
        GetItemPosition(nItems - 1, &ptItem);

        rcItemsRect.top    = rcCli.top;
        rcItemsRect.left   = ptItem.x;
        rcItemsRect.right  = rcItem.right;
        rcItemsRect.bottom = rcItem.bottom;

        if (GetExtendedStyle() & LVS_EX_CHECKBOXES)
            rcItemsRect.left -= GetSystemMetrics(SM_CXEDGE) + 16;
    }

    if (m_mode < LM_RESERVE)
    {
        br.CreateSolidBrush(pMainDlg->m_theme?RGB(0,0,0):GetBkColor());
    }
    else
    {
        br.CreateSolidBrush(GetBkColor());
    }

    if (rcItemsRect.IsRectEmpty())
        pDC->FillRect(rcCli, &br);
    else
    {
        if (rcItemsRect.left > rcCli.left)     // fill left rectangle
            pDC->FillRect(
                CRect(0, rcCli.top, rcItemsRect.left, rcCli.bottom), &br);
        if (rcItemsRect.bottom < rcCli.bottom) // fill bottom rectangle
            pDC->FillRect(
                CRect(0, rcItemsRect.bottom, rcCli.right, rcCli.bottom), &br);
        if (rcItemsRect.right < rcCli.right) // fill right rectangle
            pDC->FillRect(
                CRect(rcItemsRect.right, rcCli.top, rcCli.right, rcCli.bottom), &br);
    }

    return TRUE;
}
