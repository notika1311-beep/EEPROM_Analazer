// Find.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "Find.h"
#include "r2ddlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CFind dialog

extern CR2DDlg *pMainDlg;

CFind::CFind(CWnd* pParent /*=NULL*/)
	: CDialog(CFind::IDD, pParent)
{
	//{{AFX_DATA_INIT(CFind)
	m_findStr = _T("");
	//}}AFX_DATA_INIT
}


void CFind::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CFind)
	DDX_Text(pDX, IDC_EDIT_FIND_STR, m_findStr);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CFind, CDialog)
	//{{AFX_MSG_MAP(CFind)
	ON_BN_CLICKED(IDC_BTN_FIND_NEXT, OnBtnFindNext)
	ON_BN_CLICKED(IDC_RDO_UP, OnRdoUp)
	ON_BN_CLICKED(IDC_RDO_DOWN, OnRdoDown)
	ON_WM_DESTROY()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CFind message handlers

BOOL CFind::PreTranslateMessage(MSG* pMsg) 
{
	switch (pMsg->message)
    {
    case WM_KEYDOWN:    
        if (pMsg->wParam == VK_RETURN)
        {
            OnBtnFindNext ();
            return FALSE;      
        }
        break;
    }
	
	return CDialog::PreTranslateMessage(pMsg);
}

void CFind::CaptionChange (BOOL bCancel)
{
    if (bCancel)
    {
        SET_TEXT (IDC_BTN_FIND_NEXT, "Find Stop");
    }
    else
    {
        SET_TEXT (IDC_BTN_FIND_NEXT, "Find Next");
    }
}

UINT FindThread (LPVOID lparam)
{
    CFind   *pDlg = (CFind*)lparam;
    char    findStrList[16][128];
    UINT32  findStrNo;
    char    filter[256], *ptr;
        
    strcpy (filter, (LPCTSTR)pDlg->m_findStr);
    ptr = strtok (filter, ";");
    findStrNo = 0;

    while (ptr)
    {
        strcpy (findStrList[findStrNo], ptr);
        findStrNo++;
        ptr = strtok (NULL, ";");
    }    

    pMainDlg->Find (pDlg->m_dir, findStrList, findStrNo);
    pMainDlg->m_bFindRun = FALSE;
    pDlg->CaptionChange (FALSE);

    return 0;
}

void CFind::OnBtnFindNext() 
{
    if (pMainDlg->m_bFindRun)
    {
        CaptionChange (FALSE);
        pMainDlg->m_bFindRun = FALSE;
        AfxMessageBox ("Find Canceled..");
    }
    else
    {
        CaptionChange (TRUE);
        pMainDlg->m_bFindRun = TRUE;
        UpdateData (TRUE);
        AfxBeginThread (FindThread, this, THREAD_PRIORITY_NORMAL);
    }
}

BOOL CFind::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	m_dir = 1;
	SET_ITEM (IDC_RDO_DOWN, 1);
	GetDlgItem(IDC_EDIT_FIND_STR)->SetFocus ();
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CFind::OnRdoUp() 
{
	m_dir = 0;	
}

void CFind::OnRdoDown() 
{
	m_dir = 1;	
}

void CFind::OnCancel() 
{
    pMainDlg->m_bFindRun = FALSE;
	
	CDialog::OnCancel();
}

void CFind::OnDestroy() 
{
    GetWindowRect (&pMainDlg->m_wndPosFind);	
    CDialog::OnDestroy();
}
