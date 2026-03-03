// DlgWaitOk.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgWaitOk.h"
#include "mmsystem.h"
#include "r2ddlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgWaitOk dialog

extern CR2DDlg *pMainDlg;

CDlgWaitOk::CDlgWaitOk(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgWaitOk::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgWaitOk)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CDlgWaitOk::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgWaitOk)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgWaitOk, CDialog)
	//{{AFX_MSG_MAP(CDlgWaitOk)
	ON_WM_TIMER()
	ON_WM_CLOSE()
	ON_WM_DESTROY()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgWaitOk message handlers

void CDlgWaitOk::PlayAlarm (void)
{
    SetTimer (1, 1000, NULL);
}

void CDlgWaitOk::OnTimer(UINT nIDEvent) 
{    
	switch (nIDEvent)
	{
    case 1:
        CString str;
        str = pMainDlg->m_appPath + "alarm.wav";
        
        //PlaySound ((LPCTSTR)SND_ALIAS_SYSTEMASTERISK, NULL, SND_ALIAS_ID | SND_ASYNC); 
        PlaySound ((LPCTSTR)str, NULL, SND_FILENAME | SND_ASYNC); 
        break;
	}
	
	CDialog::OnTimer(nIDEvent);
}

void CDlgWaitOk::OnOK() 
{
	KillTimer (1);
	
	CDialog::OnOK();
}


void CDlgWaitOk::OnClose() 
{
	KillTimer (1);
	
	CDialog::OnClose();
}


void CDlgWaitOk::OnDestroy() 
{
	CDialog::OnDestroy();
#if defined(INC_TRIGGER) // [LV]TRIGGER
	GetWindowRect (&pMainDlg->m_wndPosWaitOk);
#endif
}
