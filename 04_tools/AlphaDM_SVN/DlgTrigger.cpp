// DlgTrigger.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgTrigger.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgTrigger dialog
extern CR2DDlg *pMainDlg;

CDlgTrigger::CDlgTrigger(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgTrigger::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgTrigger)
	m_trigString = _T("");
	//}}AFX_DATA_INIT
}


void CDlgTrigger::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgTrigger)
	DDX_Text(pDX, IDC_EDIT_TRIGGER_STRING, m_trigString);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgTrigger, CDialog)
	//{{AFX_MSG_MAP(CDlgTrigger)
	ON_BN_CLICKED(IDC_CHK_TRIGGER_ACTIVE, OnChkTriggerActive)
	ON_BN_CLICKED(IDC_CHK_TRIGGER_MDP, OnChkTriggerMdp)
#if defined(INC_LIST_FDP) // [LV]FDP
	ON_BN_CLICKED(IDC_CHK_TRIGGER_FDP, OnChkTriggerFdp)
#endif
	ON_BN_CLICKED(IDC_CHK_MATCH_WHOLE_WORD, OnChkMatchWholeWord)
	ON_BN_CLICKED(IDC_CHK_STOP_LOGGING, OnChkMatchStopLogging)
	ON_BN_CLICKED(IDC_CHK_MODEM_ASSERT, OnChkModemAssert)
	ON_WM_DESTROY()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgTrigger message handlers
void CDlgTrigger::TriggerDeavtivate (void)
{
    m_bActive = FALSE;
    GetDlgItem (IDC_EDIT_TRIGGER_STRING)->EnableWindow (!m_bActive);
}

void CDlgTrigger::OnChkTriggerActive() 
{
	ParseFilterString ();
	m_bActive = GET_ITEM (IDC_CHK_TRIGGER_ACTIVE) ==  1;
    m_bSoundAlarm = GET_ITEM (IDC_CHK_SOUND_ALARM) == 1;
	GetDlgItem (IDC_EDIT_TRIGGER_STRING)->EnableWindow (!m_bActive);	

    if (m_bActive)
    {
        pMainDlg->m_bAutoScroll = TRUE;
        pMainDlg->SET_TB_ITEM (ID_TB_AUTOSCROLL, pMainDlg->m_bAutoScroll);
    }
}

void CDlgTrigger::OnChkTriggerMdp() 
{
	m_bMdpFilter = GET_ITEM (IDC_CHK_TRIGGER_MDP) == 1;		
}

#if defined(INC_LIST_FDP) // [LV]FDP
void CDlgTrigger::OnChkTriggerFdp() 
{
	m_bFdpFilter = GET_ITEM (IDC_CHK_TRIGGER_FDP) == 1;	
}
#endif

BOOL CDlgTrigger::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	m_bMdpFilter = TRUE;
	m_bFdpFilter = TRUE;
	m_bActive = FALSE;
    m_bSoundAlarm = FALSE;
    m_bMatchWord = FALSE;
	
	SET_ITEM (IDC_CHK_TRIGGER_MDP, m_bMdpFilter);
#if defined(INC_LIST_FDP) // [LV]FDP
	SET_ITEM (IDC_CHK_TRIGGER_FDP, m_bFdpFilter);
#else
	GetDlgItem(IDC_CHK_TRIGGER_FDP)->ShowWindow(FALSE);
#endif
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgTrigger::ParseFilterString (void)
{
	char filter[256], *ptr;
	
    UpdateData (TRUE);
	
	strcpy (filter, (LPCTSTR)m_trigString);
    ptr = strtok (filter, "; ");
	m_trigStrCnt = 0;
	
	while (ptr)
	{
		strcpy (m_trigStrList[m_trigStrCnt], ptr);
		m_trigStrCnt++;
		ptr = strtok (NULL, "; ");
	}    
}

void CDlgTrigger::OnChkMatchWholeWord() 
{
    m_bMatchWord = GET_ITEM (IDC_CHK_MATCH_WHOLE_WORD) == 1;
}


void CDlgTrigger::OnChkMatchStopLogging() 
{
	m_bStopLogging = GET_ITEM (IDC_CHK_STOP_LOGGING) == 1;	
}


void CDlgTrigger::OnChkModemAssert() 
{
    m_bModemAssert = GET_ITEM (IDC_CHK_MODEM_ASSERT) == 1;		
}


void CDlgTrigger::OnDestroy() 
{
	CDialog::OnDestroy();
#if defined(INC_TRIGGER) // [LV]TRIGGER
	GetWindowRect (&pMainDlg->m_wndPosTrigger);
#endif
}
