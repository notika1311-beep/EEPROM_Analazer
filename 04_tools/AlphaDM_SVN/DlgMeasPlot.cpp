// DlgMeasPlot.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgMeasPlot.h"
#include "R2DDlg.h"

#if defined(PSASN1) //ASN.1 For PS
#if !defined(PSLIGHT)

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define ID_CTRL_LINE_PLOT (WM_USER+1001)

/////////////////////////////////////////////////////////////////////////////
// CDlgMeasPlot dialog
extern CR2DDlg *pMainDlg;

CDlgMeasPlot::CDlgMeasPlot(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgMeasPlot::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgMeasPlot)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}

void CDlgMeasPlot::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgMeasPlot)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CDlgMeasPlot, CDialog)
	//{{AFX_MSG_MAP(CDlgMeasPlot)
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
    ON_BN_CLICKED(IDC_RDO_PARAM2, OnRdoParam2)
    ON_BN_CLICKED(IDC_RDO_PARAM3, OnRdoParam3)
    ON_BN_CLICKED(IDC_RDO_PARAM4, OnRdoParam4)
    ON_BN_CLICKED(IDC_RDO_FIRST_12, OnRdoFirst12)
    ON_BN_CLICKED(IDC_RDO_LAST_12, OnRdoLast12)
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
// CDlgMeasPlot message handlers

BOOL CDlgMeasPlot::OnInitDialog() 
{
    CDialog::OnInitDialog();

    m_pThread = NULL;
    m_bThreadRun = FALSE;
    m_colorIdx = 0;

    SET_ITEM (IDC_RDO_ZOOM, 1);
    SET_TEXT (IDC_EDIT_RANGE1, "0");
    SET_TEXT (IDC_EDIT_RANGE2, "0");    
    m_LinePlot.Create (CRect(0, 0, 1, 1), WS_CHILD | WS_VISIBLE, this, ID_CTRL_LINE_PLOT);
    m_LinePlot.SetEnableCursor (TRUE);
    m_LinePlot.SetEnableZoom (TRUE);

    UINT uiXPrecision = 0;
    UINT uiYPrecision = 0;
    if (X_BY_TIME_OFFSET == pMainDlg->m_plotXType)
    {
        uiXPrecision = 3;
    }
    else
    {
        uiXPrecision = 0;
    }
    m_LinePlot.SetXPrecision (uiXPrecision);
    m_LinePlot.SetYPrecision (uiYPrecision);

    m_YParamIdx = 1; // the 2nd Parameter
    SET_ITEM (IDC_RDO_PARAM2, 1);

    m_displayOrder = DISPLAY_FIRST_12;
    SET_ITEM (IDC_RDO_FIRST_12, 1);

    Sizing ();

    return TRUE;  // return TRUE unless you set the focus to a control
                    // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgMeasPlot::Sizing (void)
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

void CDlgMeasPlot::OnSize(UINT nType, int cx, int cy) 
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
    RGB (0, 128, 0),    // green
    RGB (128, 0, 0),    // maroon
    RGB (0, 0, 128),    // navy
    RGB (128, 128, 0),  // olive
    RGB (128, 0, 128),  // purple
    RGB (0, 128, 128),  // teal

    RGB (127, 255, 0),  // chartreuse
    RGB (255, 0, 0),    // red
    RGB (0, 0, 255),    // blue
    RGB (255, 140, 0),  // dark orange
    RGB (255, 0, 255),  // magenta
    RGB (0, 255, 255)   // cyan
};

static const int plotVisibleCntlList[] = 
{ 
    IDC_CHK_PLOT1, IDC_CHK_PLOT2, IDC_CHK_PLOT3, IDC_CHK_PLOT4, IDC_CHK_PLOT5, IDC_CHK_PLOT6, 
    IDC_CHK_PLOT7, IDC_CHK_PLOT8, IDC_CHK_PLOT9, IDC_CHK_PLOT10, IDC_CHK_PLOT11, IDC_CHK_PLOT12
};

void CDlgMeasPlot::EnablePlotVisibleControl (void)
{
    int i;
    for (i = 0; i < 12; i++)
    {
        GetDlgItem(plotVisibleCntlList[i])->EnableWindow (i < m_LinePlot.Count ());
    }
}

void CDlgMeasPlot::SetNameAndCheck (int idx, CString name)
{
    SET_TEXT (plotVisibleCntlList[idx], name);
    SET_ITEM (plotVisibleCntlList[idx], 1);
}

void CDlgMeasPlot::AddPlotForFDP (void)
{
    char        symbol[16];
    FLOATPOINT  *data[12], *ptr[12];
    UINT32      i, from, to, total, param = 0, j;
    char        buff[128], *tok;
    CString     name;
    FDP_MSG_INFO fdp;
    UINT32      cmpLen;
    UINT32      curPos = 0, prePos = 0;
    UINT32      ln;
    int         id[12], idx;
    BOOL        morethan12 = FALSE;
    time_t      startTime;
    time_t      timeOffset[12];
    UINT32      baseUs[12];

    if (!pMainDlg->m_fdpMsgInfoList.size ())
    {
        AfxMessageBox ("There is no log data !");
        return;
    }

    if (m_LinePlot.Count () >= 12)
    {
        AfxMessageBox ("Too many plots ! (Limited 12 plots)");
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

    for (ln = 0; ln < 12; ln++)
    {
        data[ln] = NULL;
        id[ln] = -1;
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
                if (param <= m_YParamIdx)
                {
                    AfxMessageBox ("No. of Parameters are not enough!");
                    goto fail;
                }
                /* get start time in order to calculate time offset */
                if (X_BY_TIME_OFFSET == pMainDlg->m_plotXType)
                {
                    startTime = pMainDlg->Time2EpochTime(fdp.time);
                    baseUs[0] = strtoul (fdp.str, NULL, 16);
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
    for (ln = 0; ln < 12; ln++)
    {
        data[ln] = (FLOATPOINT *)malloc (sizeof (FLOATPOINT)*total);
        if (!data[ln])
        {
            AfxMessageBox ("Memory is not enough !");
            goto fail;
        }
        else
        {
            if (m_displayOrder == DISPLAY_FIRST_12)
            {
                ptr[ln] = data[ln];
            }
            else // DISPLAY_LAST_12
            {
                ptr[ln] = data[ln] + total - 1;
            }
            timeOffset[ln] = 0;
            if (0 != ln)
            {
                baseUs[ln] = baseUs[0];
            }
        }
    }

    if (m_displayOrder == DISPLAY_LAST_12)
    {
        UINT32 temp = from;
        from = to;
        to = temp;
    }

    i = from;
    while (1)
    {
        if (m_displayOrder == DISPLAY_FIRST_12)
        {
            if (!(i <= to && m_bThreadRun && i < pMainDlg->m_fdpMsgInfoList.size ()))
            {
                break;
            }
        }
        else // DISPLAY_LAST_12
        {
            if (!(to <= i && m_bThreadRun && 0 <= i))
            {
                break;
            }
        }

        if (m_displayOrder == DISPLAY_FIRST_12)
        {
            curPos = 50 + (i - from)*50 / (to-from);
        }
        else // DISPLAY_LAST_12
        {
            curPos = 50 + (from - i)*50 / (from-to);
        }
        if (prePos != curPos)
        {
            prePos = curPos;
            pMainDlg->m_dlgProgress.m_progress.SetPos (curPos);
        }

        pMainDlg->GetFdpData (&fdp, i);
        if (!strncmp (symbol, &fdp.str[9], cmpLen))
        { 
            tok = strtok (&fdp.str[18], " ");
            if (!tok) goto cont_2nd;

            /* the 1st parameter as ID */
            switch (fdp.str[FDP_MSG_SIZE - 1])
            {
            case FDP_NUM_DEC:
                idx = (int)strtol (tok, NULL, 10);
                break;
            case FDP_NUM_HEX:
                idx = (int)strtoul (tok, NULL, 16);
                break;
            default:
                if (!pMainDlg->m_numViewMode)
                {
                    idx = (int)pMainDlg->StrToHex (tok);
                }
                else
                {
                    idx = atoi (tok);
                }
                break;
            }

            for (ln = 0; ln < 12; ln++)
            {
                if (idx == id[ln])
                {
                    break;
                }
            }
            if (12 <= ln)
            {
                for (ln = 0; ln < 12; ln++)
                {
                    if (id[ln] < 0)
                    {
                        id[ln] = idx;
                        break;
                    }
                }
                if (12 <= ln)
                {
                    morethan12 = TRUE;
                    goto cont_2nd; // ignore not matched and not acceptable
                }
            }

            /* other paramters */
            for (j = 1; j < param; j++)
            {
                tok = strtok (NULL, " ");
                if (!tok) goto cont_2nd;

                if (j == m_YParamIdx)
                {
                    if (X_BY_TIME_OFFSET == pMainDlg->m_plotXType)
                    {
                        time_t tt = pMainDlg->Time2EpochTime(fdp.time) - startTime;
                        if (timeOffset[ln] != tt)
                        {
                            ptr[ln]->x = (float)tt;
                            timeOffset[ln] = tt;
                            baseUs[ln] = strtoul (fdp.str, NULL, 16);
                        }
                        else
                        {
                            if (m_displayOrder == DISPLAY_FIRST_12)
                            {
                                ptr[ln]->x = (float)tt + (float)(strtoul (fdp.str, NULL, 16) - baseUs[ln]) / 1000000.0f;
                            }
                            else // DISPLAY_LAST_12
                            {
                                ptr[ln]->x = (float)tt - (float)(baseUs[ln] - strtoul (fdp.str, NULL, 16)) / 1000000.0f;
                            }
                        }
                    }
                    else // X_BY_LINE_NUMBER
                    {
                        ptr[ln]->x = (float)i;
                    }
                    switch (fdp.str[FDP_MSG_SIZE - 1])
                    {
                    case FDP_NUM_DEC:
                        ptr[ln]->y = (float)strtol (tok, NULL, 10);
                        break;
                    case FDP_NUM_HEX:
                        ptr[ln]->y = (float)((long)strtoul (tok, NULL, 16));
                        break;
                    default:
                        if (!pMainDlg->m_numViewMode)
                        {
                            ptr[ln]->y = (float)((long)pMainDlg->StrToHex (tok));
                        }
                        else
                        {
                            ptr[ln]->y = (float)atoi (tok);
                        }
                        break;
                    }
                    if (m_displayOrder == DISPLAY_FIRST_12)
                    {
                        ptr[ln]++;
                    }
                    else // DISPLAY_LAST_12
                    {
                        ptr[ln]--;
                    }
                }
            }
        }

cont_2nd:
        if (m_displayOrder == DISPLAY_FIRST_12)
        {
            i++;
        }
        else // DISPLAY_LAST_12
        {
            if (0 == i || to == i)
            {
                break;
            }
            else
            {
                i--;
            }
        }

        if (!m_bThreadRun)
        {
            goto fail;
        }
    }

    for (ln = 0; ln < 12; ln++)
    {
        if (0 <= id[ln])
        {
            name.Format ("%d", id[ln]);
            if (m_displayOrder == DISPLAY_FIRST_12)
            {
                if (!(data[ln] < ptr[ln]))
                {
                    continue;
                }
                m_LinePlot.Add (name, color[m_colorIdx], CLinePlot::LpLine, data[ln],
                        ((UINT32)ptr[ln] - (UINT32)data[ln]) / sizeof(FLOATPOINT));
            }
            else // DISPLAY_LAST_12
            {
                if (!(ptr[ln] + 1 < data[ln] + total))
                {
                    continue;
                }
                m_LinePlot.Add (name, color[m_colorIdx], CLinePlot::LpLine, ptr[ln] + 1,
                        ((UINT32)(data[ln] + total) - (UINT32)(ptr[ln] + 1)) / sizeof(FLOATPOINT));
            }
            m_colorIdx = (m_colorIdx+1) % 12;
            GetDlgItem(plotVisibleCntlList[ln])->EnableWindow (TRUE);
            SetNameAndCheck (m_LinePlot.Count ()-1, name);
        }
    }

    if (morethan12)
    {
        AfxMessageBox ("Too many plots ! (Limited 12 plots)");
        goto complete;
    }

complete:    
    m_LinePlot.SetAutoscale ();

fail:
    for (ln = 0; ln < 12; ln++)
    {
        if (data[ln])
        {
            free (data[ln]);
        }
    }

    pMainDlg->m_dlgProgress.ShowWindow (SW_HIDE);
}

void CDlgMeasPlot::OnClose() 
{
    m_bThreadRun = FALSE; 
    pMainDlg->PostMessage (WM_CLOSE_MEAS_PLOT, 0, (long)this);
    CDialog::OnClose();
}

void CDlgMeasPlot::OnRdoZoom() 
{
    m_LinePlot.SetEnableZoom (TRUE);
}

void CDlgMeasPlot::OnRdoPan() 
{
    m_LinePlot.SetEnablePan (TRUE);
}

UINT MeasPlotThread (void *lpParam)
{
    CDlgMeasPlot *pDlg = (CDlgMeasPlot*)lpParam;
    pDlg->AddPlotForFDP ();
    pDlg->m_bThreadRun = FALSE;
    pDlg->m_pThread = NULL;
    return 0;
}

void CDlgMeasPlot::OnBtnAddPlot() 
{
    if (!m_bThreadRun && !m_pThread)
    {
        m_bThreadRun = TRUE;
        m_pThread = AfxBeginThread (MeasPlotThread, this, THREAD_PRIORITY_NORMAL);
    }
    else
    {
        AfxMessageBox ("Now Processing.. Please wait for moment !");
    }
}

void CDlgMeasPlot::AddPlotForInterpreter (char *windowName, char *plotName, double *x, double *y, UINT32 total)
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

void CDlgMeasPlot::OnBtnClearPlot() 
{
    m_LinePlot.Clear ();	
    EnablePlotVisibleControl ();
}

void CDlgMeasPlot::OnBtnXZoomIn() 
{
    float d = (float)((m_LinePlot.GetXMax() - m_LinePlot.GetXMin()) * 0.05); // warning C4244: 'initializing': conversion from 'double' to 'float', possible loss of data

    m_LinePlot.SetXMin (m_LinePlot.GetXMin() + d);
    m_LinePlot.SetXMax (m_LinePlot.GetXMax() - d);
    m_LinePlot.Refresh (); 
}

void CDlgMeasPlot::OnBtnXZoomOut() 
{
    float d = (float)((m_LinePlot.GetXMax() - m_LinePlot.GetXMin()) * 0.05); // warning C4244: 'initializing': conversion from 'double' to 'float', possible loss of data

    m_LinePlot.SetXMin (m_LinePlot.GetXMin() - d);
    m_LinePlot.SetXMax (m_LinePlot.GetXMax() + d);	
    m_LinePlot.Refresh (); 	    
}

void CDlgMeasPlot::OnBtnYZoomIn() 
{
    float d = (float)((m_LinePlot.GetYMax() - m_LinePlot.GetYMin()) * 0.05); // warning C4244: 'initializing': conversion from 'double' to 'float', possible loss of data
    m_LinePlot.SetYMin (m_LinePlot.GetYMin() + d);
    m_LinePlot.SetYMax (m_LinePlot.GetYMax() - d);    	
    m_LinePlot.Refresh ();    
}

void CDlgMeasPlot::OnBtnYZoomOut() 
{
    float d = (float)((m_LinePlot.GetYMax() - m_LinePlot.GetYMin()) * 0.05); // warning C4244: 'initializing': conversion from 'double' to 'float', possible loss of data
    m_LinePlot.SetYMin (m_LinePlot.GetYMin() - d);
    m_LinePlot.SetYMax (m_LinePlot.GetYMax() + d);   	
    m_LinePlot.Refresh ();    
}

void CDlgMeasPlot::OnBtnAutoscale() 
{
    m_LinePlot.SetAutoscale ();	
}

BOOL CDlgMeasPlot::PreTranslateMessage(MSG* pMsg) 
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

void CDlgMeasPlot::OnRdoParam2() 
{
    if (m_YParamIdx != 1)
    {
        m_YParamIdx = 1;
        OnBtnClearPlot();
        OnBtnAddPlot();
    }
}

void CDlgMeasPlot::OnRdoParam3() 
{
    if (m_YParamIdx != 2)
    {
        m_YParamIdx = 2;
        OnBtnClearPlot();
        OnBtnAddPlot();
    }
}

void CDlgMeasPlot::OnRdoParam4() 
{
    if (m_YParamIdx != 3)
    {
        m_YParamIdx = 3;
        OnBtnClearPlot();
        OnBtnAddPlot();
    }
}

void CDlgMeasPlot::OnRdoFirst12() 
{
    if (m_displayOrder != DISPLAY_FIRST_12)
    {
        m_displayOrder = DISPLAY_FIRST_12;
        OnBtnClearPlot();
        OnBtnAddPlot();
    }
}

void CDlgMeasPlot::OnRdoLast12() 
{
    if (m_displayOrder != DISPLAY_LAST_12)
    {
        m_displayOrder = DISPLAY_LAST_12;
        OnBtnClearPlot();
        OnBtnAddPlot();
    }
}

void CDlgMeasPlot::OnChkPlot1() 
{
	m_LinePlot.SetVisible (0, GET_ITEM (plotVisibleCntlList[0]));	
}

void CDlgMeasPlot::OnChkPlot2() 
{
	m_LinePlot.SetVisible (1, GET_ITEM (plotVisibleCntlList[1]));	
}

void CDlgMeasPlot::OnChkPlot3() 
{
	m_LinePlot.SetVisible (2, GET_ITEM (plotVisibleCntlList[2]));	
}

void CDlgMeasPlot::OnChkPlot4() 
{
	m_LinePlot.SetVisible (3, GET_ITEM (plotVisibleCntlList[3]));	
}

void CDlgMeasPlot::OnChkPlot5() 
{
	m_LinePlot.SetVisible (4, GET_ITEM (plotVisibleCntlList[4]));	
}

void CDlgMeasPlot::OnChkPlot6() 
{
	m_LinePlot.SetVisible (5, GET_ITEM (plotVisibleCntlList[5]));	
}

void CDlgMeasPlot::OnChkPlot7() 
{
	m_LinePlot.SetVisible (6, GET_ITEM (plotVisibleCntlList[6]));	
}

void CDlgMeasPlot::OnChkPlot8() 
{
	m_LinePlot.SetVisible (7, GET_ITEM (plotVisibleCntlList[7]));	
}

void CDlgMeasPlot::OnChkPlot9() 
{
	m_LinePlot.SetVisible (8, GET_ITEM (plotVisibleCntlList[8]));	
}

void CDlgMeasPlot::OnChkPlot10() 
{
	m_LinePlot.SetVisible (9, GET_ITEM (plotVisibleCntlList[9]));	
}

void CDlgMeasPlot::OnChkPlot11() 
{
	m_LinePlot.SetVisible (10, GET_ITEM (plotVisibleCntlList[10]));	
}

void CDlgMeasPlot::OnChkPlot12() 
{
	m_LinePlot.SetVisible (11, GET_ITEM (plotVisibleCntlList[11]));	
}

#endif // !defined(PSLIGHT)
#endif // defined(PSASN1)
