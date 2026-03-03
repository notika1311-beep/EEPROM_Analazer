// DlgFilter.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgFilter.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgFilter dialog


CDlgFilter::CDlgFilter(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgFilter::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgFilter)
	//}}AFX_DATA_INIT
}


void CDlgFilter::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgFilter)
	DDX_Control(pDX, IDC_CBO_EDIT_FILTER_STRING2, m_cboFilterString2);
	DDX_Control(pDX, IDC_CBO_EDIT_FILTER_STRING, m_cboFilterString);
	DDX_Control(pDX, IDC_FILTER_PROGRESS, m_filterProgress);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgFilter, CDialog)
	//{{AFX_MSG_MAP(CDlgFilter)
	ON_BN_CLICKED(IDC_CHK_FILTER_ACTIVE, OnChkFilterActive)
	ON_BN_CLICKED(IDC_CHK_FILTER_MDP, OnChkFilterMdp)
#if defined(INC_LIST_FDP) // [LV]FDP
	ON_BN_CLICKED(IDC_CHK_FILTER_FDP, OnChkFilterFdp)
#endif
	ON_BN_CLICKED(IDC_BTN_NOW_FILTER, OnBtnNowFilter)
	ON_BN_CLICKED(IDC_CHK_MATCH_WORD, OnChkMatchWord)
	ON_WM_TIMER()
	ON_WM_DESTROY()
	ON_BN_CLICKED(IDC_CHK_FILTER_AND_MODE, OnChkFilterAndMode)
	ON_BN_CLICKED(IDC_CHK_FILTER_INDEX_MEMORY, OnChkFilterIndexMemory)
	//}}AFX_MSG_MAP
	ON_COMMAND(IDCLOSE, &CDlgFilter::OnIdclose)
	ON_UPDATE_COMMAND_UI(IDCLOSE, &CDlgFilter::OnUpdateIdclose)
	ON_WM_SYSCOMMAND()
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgFilter message handlers

extern CR2DDlg *pMainDlg;

void CDlgFilter::UpdateFilterCombo (UINT32 idx)
{
    UINT32  i;
    CComboBox *pCbo[2] = {&m_cboFilterString, &m_cboFilterString2};
    
    UpdateData (TRUE);
    pCbo[idx]->ResetContent ();

    for (i = 0; i < m_filterLineListCnt[idx] && i < MAX_FILTER_LINE_LIST; i++)
    {
        pCbo[idx]->AddString (m_filterLineList[idx][i]);
    }
    pCbo[idx]->SetCurSel (0);
        
    UpdateData (FALSE);
}

void CDlgFilter::InsertFilterLineString (UINT32 idx, char *fitStr)
{
    UINT32  i;

    if (fitStr[0] == 0) return;
    
    for (i = 0; i < m_filterLineListCnt[idx] && i < MAX_FILTER_LINE_LIST; i++)
    {
        if (!strcmp (fitStr, m_filterLineList[idx][i]))
        {
            memmove (m_filterLineList[idx][1], m_filterLineList[idx][0], i*FILTER_LINE_SIZE);
            strcpy (m_filterLineList[idx][0], fitStr);
            UpdateFilterCombo (idx);
            return;
        }
    }
    if (m_filterLineListCnt[idx] < MAX_FILTER_LINE_LIST)
    {
        m_filterLineListCnt[idx]++; 
    }

    memmove (m_filterLineList[idx][1], m_filterLineList[idx][0], (MAX_FILTER_LINE_LIST-1)*FILTER_LINE_SIZE);
    strcpy (m_filterLineList[idx][0], fitStr);

    UpdateFilterCombo (idx);
}

void CDlgFilter::ParseFilterString (void)
{
    char filter[FILTER_LINE_SIZE], *ptr;
    CComboBox *pCbo[2] = {&m_cboFilterString, &m_cboFilterString2};
    int idcList[2] = { IDC_CBO_EDIT_FILTER_STRING, IDC_CBO_EDIT_FILTER_STRING2}, i;

    for (i = 0; i < 2; i++)
    {
        if (pCbo[i]->GetCurSel () >= 0)
        {
            pCbo[i]->GetLBText (pCbo[i]->GetCurSel (), filter);
            InsertFilterLineString (i, filter);
        }
        else
        {
            GetDlgItemText (idcList[i], filter, sizeof (filter)-1);
            InsertFilterLineString (i, filter);
        }

        ptr = strtok (filter, "; ");
        m_fltStrCnt[i] = 0;

        while (ptr)
        {
            strcpy_s (m_fltStrList[i][m_fltStrCnt[i]], ptr);
            m_fltStrCnt[i]++;
            ptr = strtok (NULL, "; ");
            if (MAX_FILTER_STR_LIST <= m_fltStrCnt[i])
            {
                if (NULL != ptr)
                {
                    AfxMessageBox ("Too many strings !! The surplus will be ignored.");
                }
                break;
            }
        }
    }
}

void CDlgFilter::ActiveConvert(void)
{
	UpdateData(TRUE);
	BOOL bActive = GET_ITEM(IDC_CHK_FILTER_ACTIVE) == 1;

	SET_ITEM(IDC_CHK_FILTER_ACTIVE, !bActive);

	UpdateData(FALSE);
}

void CDlgFilter::ControlEnable (BOOL bEnable)
{
    SET_ITEM_ENA (IDC_CHK_FILTER_MDP, bEnable);
#if defined(INC_LIST_FDP) // [LV]FDP
    SET_ITEM_ENA (IDC_CHK_FILTER_FDP, bEnable);
#endif
    SET_ITEM_ENA (IDC_CHK_MATCH_WORD, bEnable);
    SET_ITEM_ENA (IDC_CBO_EDIT_FILTER_STRING, bEnable);
    SET_ITEM_ENA (IDC_CHK_FILTER_AND_MODE, bEnable);
    SET_ITEM_ENA (IDC_CHK_FILTER_INDEX_MEMORY, bEnable);
}

UINT FilterThread (LPVOID lparam)
{
    CDlgFilter *pDlg = (CDlgFilter*)lparam;

    POSITION        pos;
    int             midx = -1, fidx = -1, i;
    MDP_MSG_INFO    mdpInfo, tmpMdp;
    FDP_MSG_INFO    fdpInfo, tmpFdp;    

    //EnterCriticalSection (&pMainDlg->m_csMdpMsgList);
    //EnterCriticalSection (&pMainDlg->m_csFdpMsgList);
    EnterCriticalSection (&pMainDlg->m_csFilter);

    if (pDlg->m_bTempActive)
    {
        if (pDlg->m_bMdpFilter && pMainDlg->m_lstMdp.GetSelectedCount () == 1)
        {
            pos = pMainDlg->m_lstMdp.GetFirstSelectedItemPosition ();       
            if (pos)
            {
                midx = pMainDlg->m_lstMdp.GetNextSelectedItem (pos);
                pMainDlg->m_mdpMsgInfoList.get (&mdpInfo, midx);
            }
        }

        if (pDlg->m_bFdpFilter && pMainDlg->m_lstFdp.GetSelectedCount () == 1)
        {
            pos = pMainDlg->m_lstFdp.GetFirstSelectedItemPosition ();       
            if (pos)
            {
                fidx = pMainDlg->m_lstFdp.GetNextSelectedItem (pos);
                pMainDlg->m_fdpMsgInfoList.get (&fdpInfo, fidx);
            }
        }   

        pMainDlg->DoNowFiltering ();     
        pDlg->m_bActive = TRUE;

        if (midx >= 0)
        {
            for (i = 0; pDlg->m_bRunThread && i < (int)(pMainDlg->m_mdpMsgInfoList.size()); i++) // warning C4018: '<': signed/unsigned mismatch
            {
                pMainDlg->GetMdpData (&tmpMdp, i);
                
                if (!strcmp (tmpMdp.str, mdpInfo.str))
                {
                    midx = i;
                    break;
                }
            }
        }

        if (fidx >= 0)
        {
            for (i = 0; pDlg->m_bRunThread && i < (int)(pMainDlg->m_fdpMsgInfoList.size()); i++) // warning C4018: '<': signed/unsigned mismatch
            {
                pMainDlg->GetFdpData (&tmpFdp, i);
                
                if (!strcmp (tmpFdp.str, fdpInfo.str))
                {
                    fidx = i;
                    break;
                }
            }
        }
        pMainDlg->m_filterProgress = 100;
    }
    else
    {
        if (pDlg->m_bMdpFilter && pMainDlg->m_lstMdp.GetSelectedCount () == 1)
        {
            pos = pMainDlg->m_lstMdp.GetFirstSelectedItemPosition ();       
            if (pos)
            {
                midx = pMainDlg->m_lstMdp.GetNextSelectedItem (pos);

                pMainDlg->GetMdpData (&mdpInfo, midx);

                for (i = 0; i < (int)(pMainDlg->m_mdpMsgInfoBkList.size()); i++) // warning C4018: '<': signed/unsigned mismatch
                {
                    pMainDlg->m_mdpMsgInfoBkList.get (&tmpMdp, i);
                    
                    if (tmpMdp.time == mdpInfo.time && !strcmp (tmpMdp.str, mdpInfo.str))
                    {
                        midx = i;
                        break;
                    }
                }
            }
        }
        
        if (pDlg->m_bFdpFilter && pMainDlg->m_lstFdp.GetSelectedCount () == 1)
        {
            pos = pMainDlg->m_lstFdp.GetFirstSelectedItemPosition ();       
            if (pos)
            {
                fidx = pMainDlg->m_lstFdp.GetNextSelectedItem (pos);

                pMainDlg->GetFdpData (&fdpInfo, fidx);

                for (i = 0; i < (int)(pMainDlg->m_fdpMsgInfoBkList.size()); i++) // warning C4018: '<': signed/unsigned mismatch
                {
                    pMainDlg->m_fdpMsgInfoBkList.get (&tmpFdp, i);
                    if (tmpFdp.time == fdpInfo.time && !strcmp (tmpFdp.str, fdpInfo.str))
                    {
                        fidx = i;
                        break;
                    }
                }
            }
        }   
        if (pDlg->m_bMdpFilter)
        {
            pMainDlg->m_mdpMsgInfoList.close ();
            //pMainDlg->m_mdpMsgInfoList = pMainDlg->m_mdpMsgInfoBkList;
            pMainDlg->m_mdpMsgInfoBkList.self_duplicate (&pMainDlg->m_mdpMsgInfoList);
            memset (&pMainDlg->m_mdpMsgInfoBkList, 0x00, sizeof (pMainDlg->m_mdpMsgInfoBkList));
        }
        if (pDlg->m_bFdpFilter)
        {
            pMainDlg->m_fdpMsgInfoList.close ();
            //pMainDlg->m_fdpMsgInfoList = pMainDlg->m_fdpMsgInfoBkList;
            pMainDlg->m_fdpMsgInfoBkList.self_duplicate (&pMainDlg->m_fdpMsgInfoList);
            memset (&pMainDlg->m_fdpMsgInfoBkList, 0x00, sizeof (pMainDlg->m_fdpMsgInfoBkList));
        }

        pDlg->m_bActive = FALSE;     
        pMainDlg->m_filterProgress = 0;
    }

    pMainDlg->m_lstMdp.SetItemCount (pMainDlg->m_mdpMsgInfoList.size());
    pMainDlg->m_lstFdp.SetItemCount (pMainDlg->m_fdpMsgInfoList.size());

    if (midx >= 0)
    {
        pMainDlg->m_lstMdp.SetItemState (midx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        pMainDlg->m_lstMdp.EnsureVisible (midx, TRUE);
    }
    else
    {
        midx = pMainDlg->m_lstMdp.GetItemCount () - 1;
        pMainDlg->m_lstMdp.EnsureVisible (midx, TRUE);        
    }

    if (fidx >= 0)
    {
        pMainDlg->m_lstFdp.SetItemState (fidx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        pMainDlg->m_lstFdp.EnsureVisible (fidx, TRUE);
    }
    else
    {
        fidx = pMainDlg->m_lstFdp.GetItemCount () - 1;
        pMainDlg->m_lstFdp.EnsureVisible (fidx, TRUE); 
    }

    //LeaveCriticalSection (&pMainDlg->m_csMdpMsgList);
    //LeaveCriticalSection (&pMainDlg->m_csFdpMsgList);      
    LeaveCriticalSection (&pMainDlg->m_csFilter);

    pDlg->m_hFilterThread = NULL;  
    pDlg->m_filterProgress.SetPos (pMainDlg->m_filterProgress);  
    pDlg->m_bRunThread = FALSE;
    pDlg->KillTimer (1);
    return 0;
}

void CDlgFilter::OnChkFilterActive() 
{   
    BOOL bActive = GET_ITEM (IDC_CHK_FILTER_ACTIVE) ==  1;
    
    pMainDlg->m_filterProgress = 0;
    m_filterProgress.SetPos (0);

    if (m_hFilterThread)
    {
        m_bRunThread = FALSE;
        KillTimer (1);                
        SET_ITEM (IDC_CHK_FILTER_ACTIVE, !bActive);
        return;        
    }

    if (bActive)
    {
	    ParseFilterString ();
		//AfxMessageBox("[Filter] bActive");
    }
	m_bTempActive = bActive;
	GetDlgItem (IDC_CBO_EDIT_FILTER_STRING)->EnableWindow (!m_bTempActive);
	GetDlgItem (IDC_CBO_EDIT_FILTER_STRING2)->EnableWindow (!m_bTempActive);    
    ControlEnable (!m_bTempActive);    

    if (m_bTempActive)
    {        
        m_bRunThread = TRUE;
        SetTimer (1, 500, NULL);                
    }    

    m_hFilterThread = AfxBeginThread (FilterThread, this, THREAD_PRIORITY_NORMAL);
}

BOOL CDlgFilter::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	m_bMdpFilter = TRUE;
	m_bFdpFilter = TRUE;
	m_bActive = FALSE;
	m_bTempActive = FALSE;
    m_bMatchWord = FALSE;
    m_bRunThread = FALSE;
    m_hFilterThread = NULL;
    m_bAndMode = FALSE;
    m_bIndexMemory = FALSE;

    m_filterProgress.SetRange (0, 100);

	SET_ITEM (IDC_CHK_FILTER_MDP, m_bMdpFilter);
#if defined(INC_LIST_FDP) // [LV]FDP
	SET_ITEM (IDC_CHK_FILTER_FDP, m_bFdpFilter);
#else
    GetDlgItem(IDC_CHK_FILTER_FDP)->ShowWindow(FALSE);
#endif
    
    UpdateFilterCombo (0);
    UpdateFilterCombo (1);
    
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgFilter::OnChkFilterMdp() 
{
	m_bMdpFilter = GET_ITEM (IDC_CHK_FILTER_MDP) == 1;	
}

#if defined(INC_LIST_FDP) // [LV]FDP
void CDlgFilter::OnChkFilterFdp() 
{
	m_bFdpFilter = GET_ITEM (IDC_CHK_FILTER_FDP) == 1;
}
#endif

void CDlgFilter::OnBtnNowFilter() 
{
	ParseFilterString ();
	pMainDlg->DoNowFiltering ();	
}

void CDlgFilter::OnChkMatchWord() 
{
    m_bMatchWord = GET_ITEM (IDC_CHK_MATCH_WORD) == 1;	
}


void CDlgFilter::OnTimer(UINT nIDEvent) 
{
    if (nIDEvent == 1)
    {
        m_filterProgress.SetPos (pMainDlg->m_filterProgress);
        if (pMainDlg->m_filterProgress == 100)
        {
            m_filterProgress.SetPos (pMainDlg->m_filterProgress);
            KillTimer (1);
        }            
    }
	
	CDialog::OnTimer(nIDEvent);
}

void CDlgFilter::OnDestroy() 
{
	CDialog::OnDestroy();
	//AfxMessageBox("[Filter] OnDestroy");
    GetWindowRect (&pMainDlg->m_wndPosFilter);	

    if (m_bRunThread)
    {
        m_bRunThread = FALSE;
        Sleep (1000);
    }
	
}

void CDlgFilter::OnChkFilterAndMode() 
{
    m_bAndMode = GET_ITEM (IDC_CHK_FILTER_AND_MODE);
}

void CDlgFilter::OnChkFilterIndexMemory()
{
    m_bIndexMemory = GET_ITEM (IDC_CHK_FILTER_INDEX_MEMORY);
}


void CDlgFilter::OnIdclose()
{
	// TODO: 여기에 명령 처리기 코드를 추가합니다.
	//AfxMessageBox("[Filter] OnIdclose");
}


void CDlgFilter::OnUpdateIdclose(CCmdUI *pCmdUI)
{
	// TODO: 여기에 명령 업데이트 UI 처리기 코드를 추가합니다.
	//AfxMessageBox("[Filter] OnUpdateIdclose");
}


void CDlgFilter::OnSysCommand(UINT nID, LPARAM lParam)
{
	// TODO: 여기에 메시지 처리기 코드를 추가 및/또는 기본값을 호출합니다.
	if (nID == SC_CLOSE)
	{
		extern CR2DDlg *pMainDlg;
		pMainDlg->ClickStateClear();
		//종료버튼 눌릴 시
		//AfxMessageBox("[Filter] SC_CLOSE");
	}
	else if (nID == SC_MAXIMIZE)
	{
		//최대화 버튼 눌릴 시
		//AfxMessageBox("[Filter] SC_MAXIMIZE");
	}
	else if (nID == SC_MINIMIZE)
	{
		//최소화 버튼 눌릴 시
		//AfxMessageBox("[Filter] SC_MINIMIZE");
	}
	else if (nID == SC_RESTORE)
	{
		//복원 상황에서
		//AfxMessageBox("[Filter] SC_RESTORE");
	}

	CDialog::OnSysCommand(nID, lParam);

}


BOOL CDlgFilter::PreTranslateMessage(MSG* pMsg)
{
	// TODO: 여기에 특수화된 코드를 추가 및/또는 기본 클래스를 호출합니다.
	switch (pMsg->message)
	{
	case WM_KEYDOWN:
		if (pMsg->wParam == 0x0D)
		{
			//BOOL bActive = GET_ITEM(IDC_CHK_FILTER_ACTIVE) == 1;
			//SET_ITEM(IDC_CHK_FILTER_ACTIVE, !bActive);
			if (((CButton *)GetDlgItem(IDC_CHK_FILTER_ACTIVE))->GetCheck() == BST_CHECKED)
			{	
				((CButton*)GetDlgItem(IDC_CHK_FILTER_ACTIVE))->SetCheck(0);  //체크->체크 해제
			}
			else
			{
				((CButton*)GetDlgItem(IDC_CHK_FILTER_ACTIVE))->SetCheck(1);//체크 해제->체크
			}

			CDlgFilter::OnChkFilterActive();
			return TRUE;
		}
		break;
#if 0
	case WM_KEYUP:
		if (pMsg->wParam == VK_RETURN)
		{
			return TRUE;
		}
		break;
#endif	
	}

	return CDialog::PreTranslateMessage(pMsg);
}
