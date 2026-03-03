// DlgPlot.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgPlot.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define ID_CTRL_LINE_PLOT (WM_USER+1001)

/////////////////////////////////////////////////////////////////////////////
// CDlgPlot dialog
extern CR2DDlg *pMainDlg;

CDlgPlot::CDlgPlot(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgPlot::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgPlot)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CDlgPlot::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgPlot)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgPlot, CDialog)
	//{{AFX_MSG_MAP(CDlgPlot)
	ON_WM_SIZE()
	ON_WM_CLOSE()
	ON_BN_CLICKED(IDC_RDO_ZOOM, OnRdoZoom)
	ON_BN_CLICKED(IDC_RDO_PAN, OnRdoPan)
	ON_BN_CLICKED(IDC_BTN_ADD_PLOT, OnBtnAddPlot)
	ON_BN_CLICKED(IDC_BTN_CLEAR_PLOT, OnBtnClearPlot)
	ON_BN_CLICKED(IDC_BTN_X_ZOOM_IN, OnBtnXZoomIn)
	ON_BN_CLICKED(IDC_BTN_X_ZOOM_OUT, OnBtnXZoomOut)
	ON_BN_CLICKED(IDC_BTN_Y_ZOOM_IN, OnBtnYZoomIn)
	ON_BN_CLICKED(IDC_BTN_Y_ZOOM_OUT, OnBtnYZoomOut)
	ON_BN_CLICKED(IDC_BTN_AUTOSCALE, OnBtnAutoscale)
	ON_BN_CLICKED(IDC_CHK_USE_PARA1_FOR_X, OnChkUsePara1ForX)
	ON_BN_CLICKED(IDC_CHK_PLOT1, OnChkPlot1)
	ON_BN_CLICKED(IDC_CHK_PLOT2, OnChkPlot2)
	ON_BN_CLICKED(IDC_CHK_PLOT3, OnChkPlot3)
	ON_BN_CLICKED(IDC_CHK_PLOT4, OnChkPlot4)
	ON_BN_CLICKED(IDC_CHK_PLOT5, OnChkPlot5)
	ON_BN_CLICKED(IDC_CHK_PLOT6, OnChkPlot6)
	ON_BN_CLICKED(IDC_CHK_PLOT7, OnChkPlot7)
	ON_BN_CLICKED(IDC_CHK_PLOT8, OnChkPlot8)
	ON_BN_CLICKED(IDC_CHK_PLOT9, OnChkPlot9)
	ON_BN_CLICKED(IDC_CHK_PLOT10, OnChkPlot10)
	ON_BN_CLICKED(IDC_CHK_PLOT11, OnChkPlot11)
	ON_BN_CLICKED(IDC_CHK_PLOT12, OnChkPlot12)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgPlot message handlers

BOOL CDlgPlot::OnInitDialog() 
{
	CDialog::OnInitDialog();

    m_pThread = NULL;
    m_bThreadRun = FALSE;
    m_colorIdx = 0;
    m_bUseP1AsX = FALSE;

    SET_ITEM (IDC_RDO_ZOOM, 1);
    SET_TEXT (IDC_EDIT_RANGE1, "0");
    SET_TEXT (IDC_EDIT_RANGE2, "0");    
	m_LinePlot.Create (CRect(0, 0, 1, 1), WS_CHILD | WS_VISIBLE, this, ID_CTRL_LINE_PLOT);
    m_LinePlot.SetEnableCursor (TRUE);
    m_LinePlot.SetEnableZoom (TRUE);
    SET_ITEM (IDC_RDO_ZOOM, 1);
    
	Sizing ();
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgPlot::Sizing (void)
{
    CRect rc1, rc2;
    CWnd  *pFmeControl = NULL;
    
    GetClientRect (&rc1);

    pFmeControl = GetDlgItem (IDC_FME_CONTROL);
    pFmeControl->GetClientRect (&rc2);

    if (m_LinePlot.m_hWnd != NULL)
    {
        m_LinePlot.MoveWindow (rc2.Width()+10, 0, rc1.Width()-rc2.Width()-10, rc1.Height());    
    }
}


void CDlgPlot::OnSize(UINT nType, int cx, int cy) 
{
	CDialog::OnSize(nType, cx, cy);

    if (!IsWindowVisible())
    {
        return;
    }
    Sizing ();	
}

static COLORREF color[] = 
{
    RGB (0, 128, 0), 
    RGB (128, 0, 0), 
    RGB (0, 0, 128),
    RGB (128, 128, 0),
    RGB (128, 0, 128),
    RGB (0, 128, 128),

    RGB (0, 255, 0), 
    RGB (255, 0, 0), 
    RGB (0, 0, 255),
    RGB (255, 255, 0),
    RGB (255, 0, 255),
    RGB (0, 255, 255)
};

static const int plotVisibleCntlList[] = 
{ 
    IDC_CHK_PLOT1, IDC_CHK_PLOT2, IDC_CHK_PLOT3, IDC_CHK_PLOT4, IDC_CHK_PLOT5, IDC_CHK_PLOT6, 
    IDC_CHK_PLOT7, IDC_CHK_PLOT8, IDC_CHK_PLOT9, IDC_CHK_PLOT10, IDC_CHK_PLOT11, IDC_CHK_PLOT12
};

void CDlgPlot::EnablePlotVisibleControl (void)
{
    int i;
    for (i = 0; i < 12; i++)
    {
        GetDlgItem(plotVisibleCntlList[i])->EnableWindow (i < m_LinePlot.Count ());
    }
}

void CDlgPlot::SetNameAndCheck (int idx, CString name)
{
    SET_TEXT (plotVisibleCntlList[idx], name);
    SET_ITEM (plotVisibleCntlList[idx], 1);
}

void CDlgPlot::AddPlotForFDP (void)
{
    char        symbol[16];
    FLOATPOINT  *data, *ptr;
    UINT32      i, from, to, total, param = 0, j;
    char        buff[128], *tok;
    CString     name;
    FDP_MSG_INFO fdp;
    UINT32      k;
    UINT32      cmpLen;
    UINT32      curPos = 0, prePos = 0;
    UINT32      base;
    time_t      startTime;
    time_t      timeOffset = 0;
    UINT32      baseUs = 0;

    if (!pMainDlg->m_fdpMsgInfoList.size ())
    {
        AfxMessageBox ("There is no log data !");
        return;
    }
    
    GET_TEXT (IDC_EDIT_SYMBOL, symbol);
    GET_TEXT (IDC_EDIT_RANGE1, buff);
    from = atoi (buff);
    GET_TEXT (IDC_EDIT_RANGE2, buff);
    to = atoi (buff);
    
    cmpLen = strlen (symbol);
    if (!cmpLen || cmpLen > 8)
    {
        AfxMessageBox ("Invalid Symbol !");
        return;
    }

    if (from==to || !to)
    {
        to = pMainDlg->m_fdpMsgInfoList.size () - 1;
    }

    if (from > to)
    {
        UINT32 temp = from;
        from = to;
        to = temp;
    }

    pMainDlg->m_dlgProgress.ShowWindow (SW_SHOW);
    pMainDlg->m_dlgProgress.m_progress.SetPos (0);

    /* count total number of logs */
    total = 0;
    for (i = from; i <= to && m_bThreadRun && i < pMainDlg->m_fdpMsgInfoList.size (); i++)
    {
        curPos = (i - from)*50 / (to-from);
        if (prePos != curPos)
        {
            prePos = curPos;
            pMainDlg->m_dlgProgress.m_progress.SetPos (curPos);
        }
        
        pMainDlg->GetFdpData (&fdp, i);
        if (!strncmp (symbol, &fdp.str[9], cmpLen))
        {
            /* count number of parameters per log */
            if (!total)
            {   //         123456789123456789A  
                //0123456789012345678901234567890123456789012345678901234567890123456789
                //46F7BEE0 RBUFBM2           0          0          0          0
                tok = strtok (&fdp.str[18], " ");
                for (j = 0; j < 4; j++)
                {
                    if (tok && tok[0])
                    {
                        param++;
                        tok = strtok (NULL, " ");
                    }
                }
                if (m_bUseP1AsX && param < 2)
                {
                    AfxMessageBox ("No. of Parameters are must be equal or over 2!");
                    goto fail;
                }
                else if (!m_bUseP1AsX && param < 1)
                {
                    AfxMessageBox ("No. of Parameters are must be equal or over 1!");
                    goto fail;
                }
                /* get start time in order to calculate time offset */
                if (X_BY_TIME_OFFSET == pMainDlg->m_plotXType)
                {
                    startTime = pMainDlg->Time2EpochTime(fdp.time);
                    baseUs = strtoul (fdp.str, NULL, 16);
                }
            }
            total++;
        }
    }

    if (!m_bThreadRun) return;

    if (!total)
    {
        AfxMessageBox ("There is no matching symbol !");
        goto fail;
    }
    data = (FLOATPOINT *)malloc (sizeof (FLOATPOINT)*total);
    if (!data)
    {
        AfxMessageBox ("Memory is not enough !");
        goto fail;
    }

    if (m_bUseP1AsX)
    {
        param--;
    }

    base = param * (to-from);
    
    for (j = 0; j < param; j++)
    {
        if (m_LinePlot.Count () >= 12)
        {
            AfxMessageBox ("Too many plots ! (Limited 12 plots)");
            goto complete;
        }
        
        ptr = data;
        
        for (i = from; i <= to && m_bThreadRun && i < pMainDlg->m_fdpMsgInfoList.size (); i++)
        {
            curPos = ((to-from) * j + (i - from)) * 50 / base + 50;
            
            if (prePos != curPos)
            {
                prePos = curPos;
                pMainDlg->m_dlgProgress.m_progress.SetPos (curPos);
            }

            pMainDlg->GetFdpData (&fdp, i);
            if (!strncmp (symbol, &fdp.str[9], cmpLen))
            {
                tok = strtok (&fdp.str[18], " ");
                if (!tok) continue;

                for (k = 0; k < j; k++)
                {
                    tok = strtok (NULL, " ");
                    if (!tok) break;
                }
                if (!tok) continue;
                
                if (m_bUseP1AsX) 
                {
                    if (j == 0)
                    {
                        switch (fdp.str[FDP_MSG_SIZE - 1])
                        {
                        case FDP_NUM_DEC:
                            ptr->x = (float) strtol (tok, NULL, 10);
                            break;
                        case FDP_NUM_HEX:
                            ptr->x = (float)((int) strtoul (tok, NULL, 16));
                            break;
                        default:
                            if (!pMainDlg->m_numViewMode)
                            {
                                ptr->x = (float)pMainDlg->StrToHex (tok); // warning C4244: '=': conversion from 'UINT32' to 'float', possible loss of data
                            }
                            else
                            {
                                ptr->x = (float)atoi (tok); // warning C4244: '=': conversion from 'int' to 'float', possible loss of data
                            }
                            break;
                        }
                        tok = strtok (NULL, " ");
                        if (!tok) continue;
                    }
                }
                else
                {
                    if (X_BY_TIME_OFFSET == pMainDlg->m_plotXType)
                    {
                        time_t tt = pMainDlg->Time2EpochTime(fdp.time) - startTime;
                        if (timeOffset != tt)
                        {
                            ptr->x = (float)tt;
                            timeOffset = tt;
                            baseUs = strtoul (fdp.str, NULL, 16);
                        }
                        else
                        {
                            ptr->x = (float)tt + (float)(strtoul (fdp.str, NULL, 16) - baseUs) / 1000000.0f;
                        }
                    }
                    else // X_BY_LINE_NUMBER
                    {
                        ptr->x = (float)i; // warning C4244: '=': conversion from 'UINT32' to 'float', possible loss of data
                    }
                }
                switch (fdp.str[FDP_MSG_SIZE - 1])
                {
                case FDP_NUM_DEC:
                    ptr->y = (float) strtol (tok, NULL, 10);
                    break;
                case FDP_NUM_HEX:
                    ptr->y = (float)((int) strtoul (tok, NULL, 16));
                    break;
                default:
                    if (!pMainDlg->m_numViewMode)
                    {
                        ptr->y = (float)pMainDlg->StrToHex (tok); // warning C4244: '=': conversion from 'UINT32' to 'float', possible loss of data
                    }
                    else
                    {
                        ptr->y = (float)atoi (tok); // warning C4244: '=': conversion from 'int' to 'float', possible loss of data
                    }
                    break;
                }
                ptr++;
            }
        }
        
        if (!m_bThreadRun)
        {
            free (data);
            return;
        }

        name.Format ("%s-p%d", symbol, j+(m_bUseP1AsX?2:1));
        m_LinePlot.Add (name, color[m_colorIdx], CLinePlot::LpLine, data, total);
        m_colorIdx = (m_colorIdx+1) % 12;
        EnablePlotVisibleControl ();
        SetNameAndCheck (m_LinePlot.Count ()-1, name);
    }

complete:
    m_LinePlot.SetAutoscale ();
 
    free (data);

fail:
    pMainDlg->m_dlgProgress.ShowWindow (SW_HIDE);
}


void CDlgPlot::OnClose() 
{
    m_bThreadRun = FALSE; 
    pMainDlg->PostMessage (WM_CLOSE_PLOT, 0, (long)this);
	CDialog::OnClose();
}

void CDlgPlot::OnRdoZoom() 
{
    m_LinePlot.SetEnableZoom (TRUE);
}

void CDlgPlot::OnRdoPan() 
{
    m_LinePlot.SetEnablePan (TRUE);
}

UINT PlotThread (void *lpParam)
{
    CDlgPlot *pDlg = (CDlgPlot*)lpParam;
    pDlg->AddPlotForFDP ();
    pDlg->m_bThreadRun = FALSE;
    pDlg->m_pThread = NULL;
    return 0;
}
void CDlgPlot::OnBtnAddPlot() 
{    
    if (!m_bThreadRun && !m_pThread)
    {
        m_bThreadRun = TRUE;
        m_pThread = AfxBeginThread (PlotThread, this, THREAD_PRIORITY_NORMAL);
    }
    else
    {
        AfxMessageBox ("Now Processing.. Please wait for moment !");
    }
}

void CDlgPlot::AddPlotForInterpreter (char *windowName, char *plotName, double *x, double *y, UINT32 total)
{
    FLOATPOINT  *data;
    UINT32      i;

    if (m_LinePlot.Count () >= 12)
    {
        AfxMessageBox ("Too many plots !");
        return;
    }

    if (!total)
    {
        AfxMessageBox ("Size must be over zero !");
        return;
    }    
    
    data = (FLOATPOINT *)malloc (sizeof (FLOATPOINT)*total);

    if (!data)
    {
        AfxMessageBox ("Memory is not enough !");
        return;
    }

    for (i = 0; i < total; i++)
    {
        data[i].x = (float)x[i]; // warning C4244: '=': conversion from 'double' to 'float', possible loss of data
        data[i].y = (float)y[i]; // warning C4244: '=': conversion from 'double' to 'float', possible loss of data
    }
  
    m_LinePlot.Add (plotName, color[m_colorIdx], CLinePlot::LpLine, data, total);   
    m_colorIdx = (m_colorIdx+1) % 12;

    m_LinePlot.SetAutoscale ();

    free (data);

    SET_TEXT (IDC_EDIT_SYMBOL, windowName);
    GetDlgItem (IDC_CHK_USE_PARA1_FOR_X)->EnableWindow (FALSE);
    GetDlgItem (IDC_EDIT_RANGE1)->EnableWindow (FALSE);    
    GetDlgItem (IDC_EDIT_RANGE2)->EnableWindow (FALSE);    
    
    EnablePlotVisibleControl ();
    SetNameAndCheck (m_LinePlot.Count ()-1, plotName);
}


void CDlgPlot::OnBtnClearPlot() 
{
    m_LinePlot.Clear ();	
    EnablePlotVisibleControl ();
}

void CDlgPlot::OnBtnXZoomIn() 
{
    float d = (float)((m_LinePlot.GetXMax() - m_LinePlot.GetXMin()) * 0.05); // warning C4244: 'initializing': conversion from 'double' to 'float', possible loss of data

	m_LinePlot.SetXMin (m_LinePlot.GetXMin() + d);
    m_LinePlot.SetXMax (m_LinePlot.GetXMax() - d);
    m_LinePlot.Refresh (); 
}

void CDlgPlot::OnBtnXZoomOut() 
{
    float d = (float)((m_LinePlot.GetXMax() - m_LinePlot.GetXMin()) * 0.05); // warning C4244: 'initializing': conversion from 'double' to 'float', possible loss of data

	m_LinePlot.SetXMin (m_LinePlot.GetXMin() - d);
    m_LinePlot.SetXMax (m_LinePlot.GetXMax() + d);	
    m_LinePlot.Refresh (); 	    
}

void CDlgPlot::OnBtnYZoomIn() 
{
    float d = (float)((m_LinePlot.GetYMax() - m_LinePlot.GetYMin()) * 0.05); // warning C4244: 'initializing': conversion from 'double' to 'float', possible loss of data
    m_LinePlot.SetYMin (m_LinePlot.GetYMin() + d);
    m_LinePlot.SetYMax (m_LinePlot.GetYMax() - d);    	
    m_LinePlot.Refresh ();    
}

void CDlgPlot::OnBtnYZoomOut() 
{
    float d = (float)((m_LinePlot.GetYMax() - m_LinePlot.GetYMin()) * 0.05); // warning C4244: 'initializing': conversion from 'double' to 'float', possible loss of data
    m_LinePlot.SetYMin (m_LinePlot.GetYMin() - d);
    m_LinePlot.SetYMax (m_LinePlot.GetYMax() + d);   	
    m_LinePlot.Refresh ();    
}

void CDlgPlot::OnBtnAutoscale() 
{
    m_LinePlot.SetAutoscale ();	
}

BOOL CDlgPlot::PreTranslateMessage(MSG* pMsg) 
{
	switch (pMsg->message)
    {
    case WM_KEYDOWN:        
    case WM_KEYUP:
        if (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_ESCAPE)
        {
            return FALSE;
        }
        break;
    } 
	
	return CDialog::PreTranslateMessage(pMsg);
}

void CDlgPlot::OnChkUsePara1ForX() 
{
    m_bUseP1AsX = GET_ITEM (IDC_CHK_USE_PARA1_FOR_X);	
}

void CDlgPlot::OnChkPlot1() 
{
	m_LinePlot.SetVisible (0, GET_ITEM (plotVisibleCntlList[0]));	
}

void CDlgPlot::OnChkPlot2() 
{
	m_LinePlot.SetVisible (1, GET_ITEM (plotVisibleCntlList[1]));	
}

void CDlgPlot::OnChkPlot3() 
{
	m_LinePlot.SetVisible (2, GET_ITEM (plotVisibleCntlList[2]));	
}

void CDlgPlot::OnChkPlot4() 
{
	m_LinePlot.SetVisible (3, GET_ITEM (plotVisibleCntlList[3]));	
}

void CDlgPlot::OnChkPlot5() 
{
	m_LinePlot.SetVisible (4, GET_ITEM (plotVisibleCntlList[4]));	
}

void CDlgPlot::OnChkPlot6() 
{
	m_LinePlot.SetVisible (5, GET_ITEM (plotVisibleCntlList[5]));	
}

void CDlgPlot::OnChkPlot7() 
{
	m_LinePlot.SetVisible (6, GET_ITEM (plotVisibleCntlList[6]));	
}

void CDlgPlot::OnChkPlot8() 
{
	m_LinePlot.SetVisible (7, GET_ITEM (plotVisibleCntlList[7]));	
}

void CDlgPlot::OnChkPlot9() 
{
	m_LinePlot.SetVisible (8, GET_ITEM (plotVisibleCntlList[8]));	
}

void CDlgPlot::OnChkPlot10() 
{
	m_LinePlot.SetVisible (9, GET_ITEM (plotVisibleCntlList[9]));	
}

void CDlgPlot::OnChkPlot11() 
{
	m_LinePlot.SetVisible (10, GET_ITEM (plotVisibleCntlList[10]));	
}

void CDlgPlot::OnChkPlot12() 
{
	m_LinePlot.SetVisible (11, GET_ITEM (plotVisibleCntlList[11]));	
}

