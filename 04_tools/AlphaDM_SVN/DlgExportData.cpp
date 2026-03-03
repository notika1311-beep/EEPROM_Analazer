// DlgExportData.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgExportData.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern CR2DDlg *pMainDlg;

/////////////////////////////////////////////////////////////////////////////
// CDlgExportData dialog


CDlgExportData::CDlgExportData(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgExportData::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgExportData)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CDlgExportData::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgExportData)
	DDX_Control(pDX, IDC_PROGRESS, m_progress);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgExportData, CDialog)
	//{{AFX_MSG_MAP(CDlgExportData)
	ON_BN_CLICKED(IDC_BTN_SAVE_TEXT, OnBtnSaveText)
	ON_BN_CLICKED(IDC_BTN_TO_EXCEL, OnBtnToExcel)
	ON_WM_DESTROY()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgExportData message handlers

void CDlgExportData::OnBtnSaveText() 
{
    char    temp[256];
    char    *str;
    int     val;
    FILE    *fp;

    UINT32  i, j;
    UINT32  max;
    UINT32  timeStamp, baseTimeStamp;
    BOOL    bParam[4];
    BOOL    bParamDec;
    BOOL    bParamNan;
    BOOL    bFdpSymb;
    BOOL    bMdpLog;
    BOOL    bTsDec;
    BOOL    bNo;
    BOOL    bTs;
    BOOL    bZeroBase;
    UINT32  prePer = 0, curPer;
    CString saveFile;

    bNo       = GET_ITEM (IDC_CHK_ITEM_NO) == 1;
    bTs       = GET_ITEM (IDC_CHK_ITEM_TIME) == 1;
    bTsDec    = GET_ITEM (IDC_CHK_TIME_DECIMAL) == 1;
    bParam[0] = GET_ITEM (IDC_CHK_ITEM_PARAM1) == 1;
    bParam[1] = GET_ITEM (IDC_CHK_ITEM_PARAM2) == 1;
    bParam[2] = GET_ITEM (IDC_CHK_ITEM_PARAM3) == 1;
    bParam[3] = GET_ITEM (IDC_CHK_ITEM_PARAM4) == 1;
    bParamDec = GET_ITEM (IDC_CHK_PARAM_DECIMAL) == 1;
    bParamNan = GET_ITEM (IDC_CHK_PARAM_NAN) == 1;
    bFdpSymb  = GET_ITEM (IDC_CHK_ITEM_FDP_SYMBOL) == 1;
    bMdpLog   = GET_ITEM (IDC_CHK_ITEM_MDP_LOG) == 1;
    bZeroBase = GET_ITEM (IDC_CHK_ZERO_BASE) == 1;

    m_progress.SetPos (0);

    if (bZeroBase)
    {
        bZeroBase++;
    }
        
    if (!bNo && !bTs && 
        ((!m_bMdpSel && !bParam[0] && !bParam[1] && !bParam[2] && !bParam[3] && !bFdpSymb) ||
         (m_bMdpSel && !bMdpLog)))
    {
        AfxMessageBox ("No item is selected !!\n");
        return;
    }

    char szFilter[] = "AlphaDM Log Export file (*.txt)|*.txt||";

    CTime ti = CTime::GetCurrentTime();
    saveFile.Format ("%sexport_%02d%02d_%02d%02d%02d.txt", 
		pMainDlg->m_appPath, ti.GetMonth(), ti.GetDay(), ti.GetHour(), ti.GetMinute(),ti.GetSecond());
    
    CFileDialog fileDlg (FALSE, "txt", saveFile, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

    if (IDOK == fileDlg.DoModal ())
    {
        saveFile = fileDlg.GetPathName ();        
    }
    else
    {
        return;
    }

    fp = fopen (saveFile, "w");
    if (!fp)
    {
        AfxMessageBox ("File open error !");
        return;
    }
    
    max = (m_bMdpSel) ? pMainDlg->m_mdpMsgInfoList.size () : pMainDlg->m_fdpMsgInfoList.size ();

    for (i = 0; i < max; i++)
    {
        curPer = i * 100 / max;
        
        if (prePer != curPer)
        {
            m_progress.SetPos (curPer);
            prePer = curPer;
        }
        
        if (m_bMdpSel)
        {
            pMainDlg->GetMdpData (temp, i);
        }
        else
        {
            pMainDlg->GetFdpData (temp, i);
        }

        do 
        {
            /* time stamp */
            str = strtok (temp, " ");
            if (!str) break;

            timeStamp = pMainDlg->StrToHex (str);

            if (bZeroBase == 2)
            {
                baseTimeStamp = timeStamp;
                bZeroBase--;
            }

            if (bNo)
            {
                fprintf (fp, "%d,", i);
            }
            
            if (bTs)
            {
                fprintf (fp, bTsDec?"%d,":"%08X,", bZeroBase ? timeStamp-baseTimeStamp : timeStamp);
            }

            if (m_bMdpSel)
            {
                /* string */
                str = strtok (NULL, "\n");
                if (!str) break;
                
                if (bMdpLog)
                {
                    fprintf (fp, "\"%s\"", str);
                }
            }
            else
            {            
                /* string */
                str += 8 + 1;
                if (!str[0]) break;

                str[8] = '\0';
                if (bFdpSymb)
                {
                    for (j = 7; 0 < j; j--)
                    {
                        if (' ' == str[j])
                        {
                            str[j] = '\0';
                        }
                        else
                        {
                            break;
                        }
                    }
                    fprintf (fp, "\"%s\",", str);
                }

                /* parameters */
                str += 8 + 1;
                for (j = 0; j < 4; j++)
                {
                    str = strtok ((0 == j) ? str : NULL, " ");
                    if (!str || (str[0] < '0' && str[0] !='-'))
                    {
                        if (bParam[j])
                        {
                            fprintf (fp, bParamNan?"NaN,":",");
                        }
                        continue;
                    }

                    if (!bParam[j])
                    {
                        continue;
                    }

                    switch (temp[FDP_MSG_SIZE - 1])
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

                    fprintf (fp, bParamDec?"%d,":"%08X,", val);
                }
            }            
        }
        while (0);
        
        fprintf (fp, "\n");
    }

    fclose (fp);

    m_progress.SetPos (100);
    AfxMessageBox ("Save Complete !!");
}

void CDlgExportData::OnBtnToExcel() 
{

    // TODO: Add your control notification handler code here
	
}

BOOL CDlgExportData::OnInitDialog() 
{
	CDialog::OnInitDialog();

    m_progress.SetRange (0, 100);
    m_progress.SetPos (0);
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgExportData::SetControlEnableForMDP (BOOL ena)
{
    m_bMdpSel = ena;
    
    SET_ITEM_ENA (IDC_CHK_ITEM_PARAM1, !ena);
    SET_ITEM_ENA (IDC_CHK_ITEM_PARAM2, !ena);
    SET_ITEM_ENA (IDC_CHK_ITEM_PARAM3, !ena);
    SET_ITEM_ENA (IDC_CHK_ITEM_PARAM4, !ena);
    SET_ITEM_ENA (IDC_CHK_PARAM_DECIMAL, !ena);
    SET_ITEM_ENA (IDC_CHK_PARAM_NAN, !ena);
    SET_ITEM_ENA (IDC_CHK_ITEM_FDP_SYMBOL, !ena);                
    SET_ITEM_ENA (IDC_CHK_ITEM_MDP_LOG, ena);
}

void CDlgExportData::OnDestroy() 
{
	CDialog::OnDestroy();
#if defined(INC_EXCEL) // [LV]Excel
	GetWindowRect (&pMainDlg->m_wndPosExportData);
#endif
}
