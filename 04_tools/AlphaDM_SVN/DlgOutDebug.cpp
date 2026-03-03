// DlgOutDebug.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgOutDebug.h"
#include "r2ddlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgOutDebug dialog

extern CR2DDlg *pMainDlg;

CDlgOutDebug::CDlgOutDebug(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgOutDebug::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgOutDebug)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CDlgOutDebug::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgOutDebug)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgOutDebug, CDialog)
	//{{AFX_MSG_MAP(CDlgOutDebug)
	ON_BN_CLICKED(IDC_CHK_MDP, OnChkMdp)
#if defined(INC_LIST_FDP) // [LV]FDP
	ON_BN_CLICKED(IDC_CHK_FDP, OnChkFdp)
#endif
#if defined(INC_TERMINAL) // [LV]TERMINAL
	ON_BN_CLICKED(IDC_CHK_TERM, OnChkTerm)
#endif
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgOutDebug message handlers

void CDlgOutDebug::OnChkMdp() 
{
#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
	pMainDlg->m_bOutDebugType[0] = GET_ITEM (IDC_CHK_MDP);
#endif
}

#if defined(INC_LIST_FDP) // [LV]FDP
void CDlgOutDebug::OnChkFdp() 
{
#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
    pMainDlg->m_bOutDebugType[1] = GET_ITEM (IDC_CHK_FDP);
#endif
}
#endif

#if defined(INC_TERMINAL) // [LV]TERMINAL
void CDlgOutDebug::OnChkTerm() 
{
#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
    pMainDlg->m_bOutDebugType[2] = GET_ITEM (IDC_CHK_TERM);
#endif
}
#endif

BOOL CDlgOutDebug::OnInitDialog() 
{
	CDialog::OnInitDialog();

#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
	SET_ITEM(IDC_CHK_MDP, pMainDlg->m_bOutDebugType[0]);
#if defined(INC_LIST_FDP) // [LV]FDP
    SET_ITEM(IDC_CHK_FDP, pMainDlg->m_bOutDebugType[1]);
#endif
#if defined(INC_TERMINAL) // [LV]TERMINAL
    SET_ITEM(IDC_CHK_TERM, pMainDlg->m_bOutDebugType[2]);
#endif
#endif

#if !defined(INC_LIST_FDP) // [LV]FDP
    GetDlgItem(IDC_CHK_FDP)->ShowWindow(FALSE);
#endif
#if !defined(INC_TERMINAL) // [LV]TERMINAL
    GetDlgItem(IDC_CHK_TERM)->ShowWindow(FALSE);
#endif

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

BOOL CDlgOutDebug::PreTranslateMessage(MSG* pMsg) 
{
    switch (pMsg->message)
    {
    case WM_KEYDOWN:        
        if (pMsg->wParam == VK_RETURN)
        {
            return TRUE;      
        }        
        break;
        
    case WM_KEYUP:
        if (pMsg->wParam == VK_RETURN)
        {
            return TRUE;
        }
        break;
    } 
	
	return CDialog::PreTranslateMessage(pMsg);
}
