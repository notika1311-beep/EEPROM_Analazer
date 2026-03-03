// DlgGraph.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "r2ddlg.h"
#include "DlgGraph.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define RGBCOLOR_BLACK      RGB(0, 0, 0)
#define RGBCOLOR_YELLOW     RGB(255, 255, 0)
#define RGBCOLOR_RED        RGB(255, 0, 0)
#define RGBCOLOR_GREEN      RGB(0, 255, 0)
#define RGBCOLOR_BLUE       RGB(0, 0, 255)
#define RGBCOLOR_AQUA       RGB(0, 255, 255)
#define RGBCOLOR_SILVER     RGB(192, 192, 192)

extern CR2DDlg *pMainDlg;

/////////////////////////////////////////////////////////////////////////////
// CDlgGraph dialog

CDlgGraph::CDlgGraph(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgGraph::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgGraph)
	m_fdpSymbol = _T("GRAPHx");
	//}}AFX_DATA_INIT
    m_bAutoload = FALSE;
}


void CDlgGraph::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgGraph)
	DDX_Control(pDX, IDC_SLD_POST_SPEED, m_sldPostSpeed);
	DDX_Text(pDX, IDC_EDIT_FDP_SYMBOL, m_fdpSymbol);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgGraph, CDialog)
	//{{AFX_MSG_MAP(CDlgGraph)
	ON_BN_CLICKED(IDC_CHK_REALTIME, OnChkRealtime)
	ON_WM_DESTROY()
	ON_WM_TIMER()
	ON_BN_CLICKED(IDC_BTN_CLEAR, OnBtnClear)
	ON_WM_SIZE()
	ON_BN_CLICKED(IDC_CHK_GRID, OnChkGrid)
	ON_BN_CLICKED(IDC_CHK_PARAM1, OnChkParam1)
	ON_BN_CLICKED(IDC_CHK_PARAM2, OnChkParam2)
	ON_BN_CLICKED(IDC_CHK_PARAM3, OnChkParam3)
	ON_BN_CLICKED(IDC_CHK_PARAM4, OnChkParam4)
	ON_BN_CLICKED(IDC_CHK_POST_PROC, OnChkPostProc)
	ON_BN_CLICKED(IDC_CHK_POST_PROC_PAUSE, OnChkPostProcPause)
	ON_BN_CLICKED(IDC_CHK_AUTOSCALE, OnChkAutoscale)
	ON_WM_CLOSE()
	ON_BN_CLICKED(IDC_CHK_LPF_ON, OnChkLpfOn)
	ON_BN_CLICKED(IDC_BTN_LOAD, OnBtnLoad)
	ON_BN_CLICKED(IDC_BTN_SAVE, OnBtnSave)
    ON_EN_CHANGE(IDC_EDIT_FDP_SYMBOL, &CDlgGraph::OnChangeEditFdpSymbol)
    ON_WM_CTLCOLOR()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgGraph message handlers

void CDlgGraph::GetArrayFromString (char *in, float *out)
{
    char    *tok;
    UINT32  idx = 0;
    
    if (!in || !out)
    {        
        return;
    }

    out[0] = 1;
    out[1] = 1;
    out[2] = 1;
    out[3] = 1;
    
    tok = strtok (in, ",");
    
    while (tok && *tok != 0)
    {
        out[idx] = (float)atof (tok); // warning C4244: '=': conversion from 'double' to 'float', possible loss of data
        tok = strtok (NULL, ",");
        idx++;
    }
}

BOOL CDlgGraph::OnInitDialog() 
{
	CDialog::OnInitDialog();

    CRect   rect;
    CString str;

#if defined(INC_GRAPH) // [LV]GRAPH
    m_yMin  = pMainDlg->m_grpYMin;
    m_yMax  = pMainDlg->m_grpYMax;  
    m_preMin = m_yMin-1;
    m_preMax = m_yMax-1;
    
    m_bGrid = pMainDlg->m_grpGrid;
    m_fdpSymbol = pMainDlg->m_grpFdpSymbol;
    m_xInterval = pMainDlg->m_xInterval;
#endif

    m_bRealtime = FALSE;
    m_bParam[0] = TRUE;
    m_bParam[1] = TRUE;
    m_bParam[2] = TRUE;
    m_bParam[3] = TRUE;
    m_bDoPostProc = FALSE;
    m_bDoPostProcPause = FALSE;
    m_curTimeStamp = 0;
    m_bAutoscale = FALSE; 
    m_bLpfOn = FALSE;
    m_sldPostSpeed.SetRange (1, 100);
	
    str.Format ("%d", m_xInterval);
    SET_TEXT (IDC_EDIT_X_INTERVAL, str);

#if defined(INC_GRAPH) // [LV]GRAPH
    SET_TEXT (IDC_EDIT_MUL, pMainDlg->m_grpMul);
    SET_TEXT (IDC_EDIT_DIV, pMainDlg->m_grpDiv);
    SET_TEXT (IDC_EDIT_LPF_K, pMainDlg->m_grpLPF);
    
    GetArrayFromString (pMainDlg->m_grpMul, m_mul);
    GetArrayFromString (pMainDlg->m_grpDiv, m_div);
#endif

    m_graph.CreateFromStatic (IDC_GRAPH, this);
    m_graph.ModifyStyle (0, WS_THICKFRAME);

    m_graph.AddLine(0, RGBCOLOR_YELLOW);
    m_graph.AddLine(1, RGBCOLOR_RED);
    m_graph.AddLine(2, RGBCOLOR_GREEN);
    m_graph.AddLine(3, RGBCOLOR_SILVER);

    m_graph.SetInterval (m_xInterval);
    m_graph.ShowGrid (TRUE);
    m_graph.ShowLabels (TRUE);
    m_graph.SetPeekRange (0, 65535);

    m_hThread = 0;
    m_bDlgClosing = FALSE;
    
    UpdateData (FALSE);

    UpdateParam ();
    ChangeYAxis ();
    
    rect = m_graph.getClientRect ();
    m_graph.SetGridSize ((unsigned short)((rect.bottom - rect.top)/10)); // warning C4244: 'argument': conversion from 'LONG' to 'unsigned short', possible loss of data

    GraphResize (TRUE);

    SET_ITEM (IDC_CHK_GRID, m_bGrid);
    SET_ITEM (IDC_CHK_PARAM1, m_bParam[0]);
    SET_ITEM (IDC_CHK_PARAM2, m_bParam[1]);
    SET_ITEM (IDC_CHK_PARAM3, m_bParam[2]);
    SET_ITEM (IDC_CHK_PARAM4, m_bParam[3]);

    ::SetWindowTheme(GetDlgItem(IDC_CHK_PARAM1)->m_hWnd, L"", L"");
    ::SetWindowTheme(GetDlgItem(IDC_CHK_PARAM2)->m_hWnd, L"", L"");
    ::SetWindowTheme(GetDlgItem(IDC_CHK_PARAM3)->m_hWnd, L"", L"");
    ::SetWindowTheme(GetDlgItem(IDC_CHK_PARAM4)->m_hWnd, L"", L"");

    return TRUE;  // return TRUE unless you set the focus to a control
                    // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgGraph::ChangeYAxis (void)
{
    CString str;

    if (m_preMin != m_yMin)
    {
        m_preMin = m_yMin;
        str.Format ("%.1f", m_yMin);
        SET_TEXT (IDC_EDIT_YMIN, str);
        m_graph.SetLabelForMin (str);
    }

    if (m_preMax != m_yMax)
    {
        m_preMax = m_yMax;
        str.Format ("%.1f", m_yMax);
        SET_TEXT (IDC_EDIT_YMAX, str);
        m_graph.SetLabelForMax (str);
    }
}

BOOL CDlgGraph::UpdateParam (void)
{    
    char    buff[128];
    UINT32  i;
    
    UpdateData (TRUE);

    GET_TEXT (IDC_EDIT_MUL, buff);
    GetArrayFromString (buff, m_mul);
    //DPRINT ("%f, %f, %f, %f\n", m_mul[0], m_mul[1], m_mul[2], m_mul[3]);
    
    GET_TEXT (IDC_EDIT_DIV, buff);
    GetArrayFromString (buff, m_div);
    //DPRINT ("%f, %f, %f, %f\n", m_div[0], m_div[1], m_div[2], m_div[3]);   

    GET_TEXT (IDC_EDIT_X_INTERVAL, buff);
    m_xInterval = atoi (buff);

    if (m_xInterval == 0 || m_xInterval > 10)
    {
        AfxMessageBox ("X interval must be in the range of 0 to 10 !\n");
        return FALSE;
    }

    for (i = 0; i < 4; i++)
    {
        if (m_div[i] == 0.0f)
        {
            AfxMessageBox ("div value must not be zero !!");
            SET_ITEM (IDC_CHK_REALTIME, 0);
            return FALSE;
        }
        if (m_mul[i] == 0.0f)
        {
            AfxMessageBox ("mul value must not be zero !!");
            SET_ITEM (IDC_CHK_REALTIME, 0);
            return FALSE;
        }   
    }
    
    m_fdpSBlen = m_fdpSymbol.GetLength ();
    m_graph.ShowGrid (m_bGrid == TRUE);
    m_graph.SetInterval (m_xInterval);

    UpdateData (FALSE);
        
    return TRUE;
}

void CDlgGraph::GetYAxisValue (void)
{
    CString str;

    GetDlgItem(IDC_EDIT_YMIN)->GetWindowText (str);
    m_yMin = (float)atof (str); // warning C4244: '=': conversion from 'double' to 'float', possible loss of data

    GetDlgItem(IDC_EDIT_YMAX)->GetWindowText (str);
    m_yMax = (float)atof (str); // warning C4244: '=': conversion from 'double' to 'float', possible loss of data
}

void CDlgGraph::OnChkRealtime() 
{
    BOOL temp;
    
    temp = GET_ITEM (IDC_CHK_REALTIME) == 1;	    
    
    if (temp)
    {
        if (m_bAutoscale)
        {
            m_yMin = -1;
            m_yMax = 1;
        }      
        else
        {
            GetYAxisValue ();
        }
        
        SET_ITEM_ENA (IDC_CHK_POST_PROC, FALSE);
        
        if (!UpdateParam ())
        {
            SET_ITEM (IDC_CHK_REALTIME, 0);
        }
        ChangeYAxis ();
        SetTimer (0, 100, NULL);
    }
    else
    {
        KillTimer (0);
    }

    m_bRealtime = temp;   
    SetControlEnable (!m_bRealtime);
}

BOOL CDlgGraph::CheckAndDraw (FDP_MSG_INFO *pFdpInfo)
{
    char temp[FDP_MSG_SIZE+4];
    char *str;
    int  val;
    float nv;
    UINT32 i;
    CArray<int, int> aNV;

    strncpy (temp, pFdpInfo->str, FDP_MSG_SIZE-1);

    do 
    {
        /* time stamp */
        str = strtok (temp, " ");
        if (!str) break;

        m_curTimeStamp = pMainDlg->StrToHex (str);

        /* string */
        str += 8 + 1;
        if (!str[0]) break;

        str[8] = '\0';
        for (i = 7; 0 < i; i--)
        {
            if (' ' == str[i])
            {
                str[i] = '\0';
            }
            else
            {
                break;
            }
        }

        if (strncmp (str, m_fdpSymbol, m_fdpSBlen))
        {
            break;
        }

        /* parameters */
        str += 8 + 1;
        for (i = 0; i < 4; i++)
        {
            str = strtok ((0 == i) ? str : NULL, " ");
            if (!str || (str[0] < '0' && str[0] !='-'))
            {
                for (; i < 4; i++)
                    aNV.Add (INT_MIN);
                break;
            }

            if (!m_bParam[i])
            {
                aNV.Add (INT_MIN);
                continue;
            }

            switch (pFdpInfo->str[FDP_MSG_SIZE - 1])
            {
            case FDP_NUM_DEC:
                val = strtol (str, NULL, 10);
                break;
            case FDP_NUM_HEX:
                val = (int) strtoul (str, NULL, 16);
                break;
            default:
                if (pMainDlg->m_numViewMode)
                {
                    val = atoi (str);
                }
                else
                {
                    val = pMainDlg->StrToHex (str);
                }
                break;
            }
            nv = m_mul[i] * (float)val / m_div[i];

            if (m_bLpfOn )
            {
                nv = nv * m_lpf_k[i] + m_lpf_pre[i] * (1.0f - m_lpf_k[i]);
                m_lpf_pre[i] = nv;
            }

            if (m_bParam[i] && m_bAutoscale)
            {
                if (m_yMin > nv)
                {
                    m_yMin = nv;
                }
                else if (m_yMax < nv)
                {
                    m_yMax = nv;
                }
            }
            
            nv = (nv - m_yMin) / ((m_yMax - m_yMin) / 65536.0f);
            aNV.Add ((int)nv); // warning C4244: 'argument': conversion from 'float' to 'int', possible loss of data
        }
        m_graph.Push (aNV);
        return TRUE;
    }
    while (0);
    
    return FALSE;
}


void CDlgGraph::OnDestroy() 
{
    CString dlgFdpStr;
    
    UpdateData (TRUE);

    GetDlgItem (IDC_EDIT_FDP_SYMBOL)->GetWindowText (dlgFdpStr);

#if defined(INC_SCRIPT) // [LV]SCRIPT
    if (dlgFdpStr == "<SCRIPT>")
    {
        pMainDlg->m_interp.bViewGraph = FALSE;
    }
#endif

#if defined(INC_GRAPH) // [LV]GRAPH
    sprintf (pMainDlg->m_grpDiv, "%.1f,%.1f,%.1f,%.1f", m_div[0],m_div[1],m_div[2],m_div[3]);
    sprintf (pMainDlg->m_grpMul, "%.1f,%.1f,%.1f,%.1f", m_mul[0],m_mul[1],m_mul[2],m_mul[3]);    
    GET_TEXT (IDC_EDIT_LPF_K, pMainDlg->m_grpLPF);
    pMainDlg->m_grpYMin = m_yMin;
    pMainDlg->m_grpYMax = m_yMax;
    pMainDlg->m_grpFdpSymbol = m_fdpSymbol;   
    pMainDlg->m_grpGrid = m_bGrid;
    pMainDlg->m_xInterval = m_xInterval;
#endif

	CDialog::OnDestroy();	
}

void CDlgGraph::OnTimer(UINT nIDEvent) 
{
    if (m_bRealtime || m_bDoPostProc)
    {
        char str[10];

        if (m_bAutoscale)
        {
            ChangeYAxis ();
        }
        m_graph.Update ();

        sprintf (str, "%08X", m_curTimeStamp);
        SET_TEXT (IDC_LB_TIME_STAMP, str);
    }
	
	CDialog::OnTimer(nIDEvent);
}

void CDlgGraph::OnBtnClear() 
{
 	m_graph.Clear (0);
    m_graph.Clear (1);
    m_graph.Clear (2);
    m_graph.Clear (3);
}

void CDlgGraph::GraphResize (BOOL bForce)
{
    if (!bForce && !IsWindowVisible())
    {
        return;
    }
    
    RECT    rt;
    GetClientRect (&rt);    
    
    rt.top += 70;
    rt.left -= 5;
    
    rt.bottom += 5;
    rt.right += 5;    
    
    GetDlgItem(IDC_GRAPH)->MoveWindow (&rt); 

    CRect rect;
    rect = m_graph.getClientRect ();
    m_graph.SetGridSize ((unsigned short)((rect.bottom - rect.top)/10)); // warning C4244: 'argument': conversion from 'LONG' to 'unsigned short', possible loss of data
}

void CDlgGraph::OnSize(UINT nType, int cx, int cy) 
{
	CDialog::OnSize(nType, cx, cy);

    GraphResize (FALSE);	
}

void CDlgGraph::OnChkGrid() 
{
    m_bGrid = GET_ITEM (IDC_CHK_GRID) == 1;
    m_graph.ShowGrid (m_bGrid == TRUE);
    m_graph.Update ();
	
}

void CDlgGraph::OnChkParam1() 
{
    m_bParam[0] = GET_ITEM (IDC_CHK_PARAM1) == 1;    
    m_graph.ShowLine (0, m_bParam[0] == TRUE);
    m_graph.Update ();
}

void CDlgGraph::OnChkParam2() 
{
    m_bParam[1] = GET_ITEM (IDC_CHK_PARAM2) == 1;    
    m_graph.ShowLine (1, m_bParam[1] == TRUE);
    m_graph.Update ();
}

void CDlgGraph::OnChkParam3() 
{
    m_bParam[2] = GET_ITEM (IDC_CHK_PARAM3) == 1;    	
    m_graph.ShowLine (2, m_bParam[2] == TRUE);
    m_graph.Update ();
}

void CDlgGraph::OnChkParam4() 
{
    m_bParam[3] = GET_ITEM (IDC_CHK_PARAM4) == 1;    
    m_graph.ShowLine (3, m_bParam[3] == TRUE);
    m_graph.Update ();
}

void CDlgGraph::SetControlEnable (BOOL bEna)
{    
    SET_ITEM_ENA (IDC_EDIT_FDP_SYMBOL, bEna);     
    SET_ITEM_ENA (IDC_EDIT_YMIN, bEna);
    SET_ITEM_ENA (IDC_EDIT_YMAX, bEna);
    SET_ITEM_ENA (IDC_EDIT_MUL, bEna);
    SET_ITEM_ENA (IDC_EDIT_DIV, bEna); 

    if (bEna)
    {
        SET_ITEM_ENA (IDC_CHK_REALTIME, TRUE);
        SET_ITEM_ENA (IDC_CHK_POST_PROC, TRUE);
        SET_ITEM_ENA (IDC_CHK_POST_PROC_PAUSE, FALSE);

        SET_ITEM (IDC_CHK_REALTIME, FALSE);
        SET_ITEM (IDC_CHK_POST_PROC, FALSE);        
    }
}

BOOL CDlgGraph::PreTranslateMessage(MSG* pMsg) 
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

UINT GraphPostProcessing (LPVOID param)
{
    UINT32      size = pMainDlg->m_fdpMsgInfoList.size ();
    UINT32      i = 0;
    CDlgGraph   *pDlg = (CDlgGraph*)param;
    UINT32      timInt = pDlg->m_sldPostSpeed.GetPos();
    FDP_MSG_INFO fdp;

    if (size)
    {               
        while (pDlg->m_bDoPostProc && i < size && i < pMainDlg->m_fdpMsgInfoList.size ())
        {    
            if (pDlg->m_bDoPostProcPause)
            {
                Sleep (10);
                continue;
            }

            pMainDlg->GetFdpData (&fdp, i);
            if (pDlg->CheckAndDraw (&fdp))
            {
                timInt--;
                if (!timInt)
                {
                    //timInt = pDlg->m_procSpeed;              
                    timInt = pDlg->m_sldPostSpeed.GetPos();
                    Sleep (1);
                }

            }
            i++;
        }
    }

    if (!pDlg->m_bDlgClosing)
    {
        pDlg->SetControlEnable (TRUE);

        if (pDlg->IsWindowVisible())
        {
            AfxMessageBox ("Graph Post Processing complete !!");
        }
    }

    pDlg->m_hThread = 0;

    return 0;
}


void CDlgGraph::OnChkPostProc() 
{
    m_bDoPostProc = GET_ITEM (IDC_CHK_POST_PROC) == 1;

    SET_ITEM_ENA (IDC_CHK_POST_PROC_PAUSE, m_bDoPostProc);

    if (m_bDoPostProc)
    {
        if (m_bAutoscale)
        {
            m_yMin = -1;
            m_yMax = 1;
        }    
        else
        {
            GetYAxisValue ();
        }
        if (!UpdateParam ())
        {
            SET_ITEM (IDC_CHK_REALTIME, 0);
        }
        ChangeYAxis ();        
        SET_ITEM_ENA (IDC_CHK_REALTIME, FALSE);
        
        m_hThread = AfxBeginThread (GraphPostProcessing, this, THREAD_PRIORITY_NORMAL);

        SetTimer (0, 100, NULL);
    }	
    else
    {
        KillTimer (0);
    }

    SetControlEnable (!m_bDoPostProc);
}

void CDlgGraph::OnChkPostProcPause() 
{
    m_bDoPostProcPause = GET_ITEM (IDC_CHK_POST_PROC_PAUSE) == 1;	
}

void CDlgGraph::OnChkAutoscale() 
{
    m_bAutoscale = GET_ITEM (IDC_CHK_AUTOSCALE) == 1;	
    
    if (m_bAutoscale)
    {
        m_yMin = -1;
        m_yMax = 1;
    }    
}

void CDlgGraph::OnClose() 
{
    m_bDoPostProc = FALSE;
    m_bDlgClosing = TRUE;

    if (m_hThread)
    {
        WaitForSingleObject (m_hThread->m_hThread, 2000);
    }
    
 	pMainDlg->PostMessage (WM_CLOSE_GRAPH, 0, (long)this);
    
	CDialog::OnClose();
}


void CDlgGraph::OnChkLpfOn() 
{
    char    buff[128];

    m_bLpfOn = GET_ITEM (IDC_CHK_LPF_ON) == 1;

    if (m_bLpfOn)
    {
        GET_TEXT (IDC_EDIT_LPF_K, buff);
        GetArrayFromString (buff, m_lpf_k);
        memset (m_lpf_pre, 0x00, sizeof(m_lpf_pre));    
    }
}

void CDlgGraph::LoadGraphInfo (GRAPH_SET_INFO *pGrpInfo)
{
    if (NULL == pGrpInfo)
    {
        return;
    }

    char    buff[128];

    m_fdpSymbol = pGrpInfo->fdpSymbol;

    sprintf (buff, "%.3f", pGrpInfo->ymin);
    SET_TEXT(IDC_EDIT_YMIN, buff);

    sprintf (buff, "%.3f", pGrpInfo->ymax);
    SET_TEXT(IDC_EDIT_YMAX, buff);

    sprintf (buff, "%.3f,%.3f,%.3f,%.3f", pGrpInfo->mul[0],pGrpInfo->mul[1],pGrpInfo->mul[2],pGrpInfo->mul[3]);
    SET_TEXT (IDC_EDIT_MUL, buff);

    sprintf (buff, "%.3f,%.3f,%.3f,%.3f", pGrpInfo->div[0],pGrpInfo->div[1],pGrpInfo->div[2],pGrpInfo->div[3]);
    SET_TEXT (IDC_EDIT_DIV, buff);

    SET_ITEM (IDC_CHK_PARAM1, pGrpInfo->bUseParam[0]);
    SET_ITEM (IDC_CHK_PARAM2, pGrpInfo->bUseParam[1]);
    SET_ITEM (IDC_CHK_PARAM3, pGrpInfo->bUseParam[2]);
    SET_ITEM (IDC_CHK_PARAM4, pGrpInfo->bUseParam[3]);
    SET_ITEM (IDC_CHK_AUTOSCALE, pGrpInfo->bUseAutoScale);
    SET_ITEM (IDC_CHK_LPF_ON, pGrpInfo->buseLpf);
    SET_ITEM (IDC_CHK_GRID, pGrpInfo->bShowGrid);    
        
    sprintf (buff, "%d", pGrpInfo->interval);
    SET_TEXT (IDC_EDIT_X_INTERVAL, buff);

    sprintf (buff, "%.3f,%.3f,%.3f,%.3f", pGrpInfo->lpf_k[0],pGrpInfo->lpf_k[1],pGrpInfo->lpf_k[2],pGrpInfo->lpf_k[3]);
    SET_TEXT (IDC_EDIT_LPF_K, buff);

    UpdateData (FALSE);	

    OnChkGrid ();
    OnChkParam1 ();
    OnChkParam2 ();
    OnChkParam3 ();
    OnChkParam4 ();
    OnChkLpfOn ();
}

void CDlgGraph::OnBtnLoad() 
{
    CString file;
    char szFilter[] = "AlphaDM Graph Setting file (*.ags)|*.ags||";
    
    file.Format ("%sgraph\\*.ags", pMainDlg->m_appPath);  
    
    CFileDialog fileDlg (TRUE, "ags", file, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

    if (IDOK == fileDlg.DoModal ())
    {
        file = fileDlg.GetPathName ();        
    }
    else
    {
        return;
    }

    FILE    *fp = fopen (file, "rb");
    GRAPH_SET_INFO grpInfo;
    
    if (!fp)
    {
        AfxMessageBox ("File open error !\n");
        return;
    }

    fread (&grpInfo, sizeof(grpInfo), 1, fp);
    fclose (fp);

    LoadGraphInfo (&grpInfo);
}

void CDlgGraph::OnBtnSave() 
{
    CString file;
    char szFilter[] = "AlphaDM Graph Setting file (*.ags)|*.ags||";
    
    file.Format ("%sgraph\\graph_set.ags", pMainDlg->m_appPath);  
    
    CFileDialog fileDlg (FALSE, NULL, file, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

    if (IDOK == fileDlg.DoModal ())
    {
        file = fileDlg.GetPathName ();        
    }
    else
    {
        return;
    }

    FILE    *fp = fopen (file, "wb");
    char    buff[128];
    GRAPH_SET_INFO grpInfo;
    
    if (!fp)
    {
        AfxMessageBox ("File open error !\n");
        return;
    }    
    UpdateData (TRUE);
    
    sprintf (grpInfo.fdpSymbol, "%s", (LPCTSTR)m_fdpSymbol);

    GET_TEXT(IDC_EDIT_YMIN, buff);
    grpInfo.ymin = (float)atof (buff); // warning C4244: '=': conversion from 'double' to 'float', possible loss of data
    
    GET_TEXT(IDC_EDIT_YMAX, buff);
    grpInfo.ymax = (float)atof (buff); // warning C4244: '=': conversion from 'double' to 'float', possible loss of data

    GET_TEXT (IDC_EDIT_MUL, buff);
    GetArrayFromString (buff, grpInfo.mul);

    GET_TEXT (IDC_EDIT_DIV, buff);
    GetArrayFromString (buff, grpInfo.div);

    grpInfo.bUseParam[0] = GET_ITEM (IDC_CHK_PARAM1) == 1;
    grpInfo.bUseParam[1] = GET_ITEM (IDC_CHK_PARAM2) == 1;
    grpInfo.bUseParam[2] = GET_ITEM (IDC_CHK_PARAM3) == 1;
    grpInfo.bUseParam[3] = GET_ITEM (IDC_CHK_PARAM4) == 1;    
    grpInfo.bUseAutoScale = GET_ITEM (IDC_CHK_AUTOSCALE);
    grpInfo.buseLpf = GET_ITEM (IDC_CHK_LPF_ON);
    grpInfo.bShowGrid = GET_ITEM (IDC_CHK_GRID);

    GET_TEXT (IDC_EDIT_X_INTERVAL, buff);
    grpInfo.interval = atoi (buff);

    GET_TEXT (IDC_EDIT_LPF_K, buff);
    GetArrayFromString (buff, grpInfo.lpf_k);

    fwrite (&grpInfo, sizeof(grpInfo), 1, fp);

    fclose (fp);	
}

void CDlgGraph::OnChangeEditFdpSymbol()
{
    if (!m_bAutoload)
    {
        m_bAutoload = TRUE;
        UpdateData (TRUE); // update m_fdpSymbol

        CString fileAll;
        CFileFind finder;
        BOOL bWorking;
        CTime tmpAccess;
        CTime lastAccess;
        CString tmpSymbol;
        CString filePath;
        FILE *fp;
        GRAPH_SET_INFO tmpInfo;
        GRAPH_SET_INFO grpInfo;

        // find from graph\*.ags
        fileAll.Format (_T("%sgraph\\*.ags"), pMainDlg->m_appPath);
        bWorking = finder.FindFile (fileAll);
        while (bWorking)
        {
            bWorking = finder.FindNextFile ();
            fp = fopen ((LPCTSTR)finder.GetFilePath (), "rb");
            if (NULL == fp)
            {
                continue;
            }
            fread (&tmpInfo, sizeof (tmpInfo), 1, fp);
            fclose (fp);

            tmpSymbol = tmpInfo.fdpSymbol;
            if (tmpSymbol == m_fdpSymbol) // same symbol
            {
                if (0 == filePath.GetLength ()) // first match
                {
                    filePath = finder.GetFilePath ();
                    memcpy (&grpInfo, &tmpInfo, sizeof (grpInfo));
                    if (!finder.GetLastAccessTime (lastAccess))
                    {
                        lastAccess = 0;
                    }
                }
                else // another match
                {
                    if (!finder.GetLastAccessTime (tmpAccess))
                    {
                        tmpAccess = 0;
                    }
                    if (lastAccess < tmpAccess) // use the latest
                    {
                        filePath = finder.GetFilePath ();
                        memcpy (&grpInfo, &tmpInfo, sizeof (grpInfo));
                        lastAccess = tmpAccess;
                    }
                }
            }
        }

        if (0 < filePath.GetLength ())
        {
            LoadGraphInfo (&grpInfo);
        }
    }
}

HBRUSH CDlgGraph::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);

    if (pWnd->GetDlgCtrlID() == IDC_CHK_PARAM1)
    {
        pDC->SetTextColor(m_graph.GetLineColor(0));
        pDC->SetBkColor(m_graph.GetBGColor());
    }
    else if (pWnd->GetDlgCtrlID() == IDC_CHK_PARAM2)
    {
        pDC->SetTextColor(m_graph.GetLineColor(1));
        pDC->SetBkColor(m_graph.GetBGColor());
    }
    else if (pWnd->GetDlgCtrlID() == IDC_CHK_PARAM3)
    {
        pDC->SetTextColor(m_graph.GetLineColor(2));
        pDC->SetBkColor(m_graph.GetBGColor());
    }
    else if (pWnd->GetDlgCtrlID() == IDC_CHK_PARAM4)
    {
        pDC->SetTextColor(m_graph.GetLineColor(3));
        pDC->SetBkColor(m_graph.GetBGColor());
    }

    return hbr;
}