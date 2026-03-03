// DlgSaveLine.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgSaveLine.h"
#include "r2ddlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgSaveLine dialog
extern CR2DDlg *pMainDlg;

CDlgSaveLine::CDlgSaveLine(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgSaveLine::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgSaveLine)
	m_maxFileSize = 10;
	m_lineFromFdp = 0;
	m_lineFromMdp = 0;
	m_lineToFdp = 100;
	m_lineToMdp = 100;
	m_lineFromPsp = 0;
	m_lineToPsp = 100;
	//}}AFX_DATA_INIT
}


void CDlgSaveLine::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgSaveLine)
	DDX_Text(pDX, IDC_EDIT_MAX_FILE_SIZE, m_maxFileSize);
	DDX_Text(pDX, IDC_EDIT_LINE_FROM_FDP, m_lineFromFdp);
	DDX_Text(pDX, IDC_EDIT_LINE_FROM_MDP, m_lineFromMdp);
	DDX_Text(pDX, IDC_EDIT_LINE_TO_FDP, m_lineToFdp);
	DDX_Text(pDX, IDC_EDIT_LINE_TO_MDP, m_lineToMdp);
	DDX_Text(pDX, IDC_EDIT_LINE_FROM_PSP, m_lineFromPsp);
	DDX_Text(pDX, IDC_EDIT_LINE_TO_PSP, m_lineToPsp);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgSaveLine, CDialog)
	//{{AFX_MSG_MAP(CDlgSaveLine)
	ON_WM_SHOWWINDOW()
	ON_BN_CLICKED(IDC_BTN_SAVE, OnBtnSave)
	ON_WM_DESTROY()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgSaveLine message handlers

BOOL CDlgSaveLine::OnInitDialog() 
{
	CDialog::OnInitDialog();

    m_bSaveWithLine = TRUE;
    SET_ITEM (IDC_RDO_SAVE_OPTION1, m_bSaveWithLine);

#if !defined(PSASN1) //ASN.1 For PS
    GetDlgItem(IDC_STATIC_FROM_PSP)->ShowWindow(FALSE);
    GetDlgItem(IDC_EDIT_LINE_FROM_PSP)->ShowWindow(FALSE);
    GetDlgItem(IDC_STATIC_TO_PSP)->ShowWindow(FALSE);
    GetDlgItem(IDC_EDIT_LINE_TO_PSP)->ShowWindow(FALSE);
#endif

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgSaveLine::OnShowWindow(BOOL bShow, UINT nStatus) 
{
	CDialog::OnShowWindow(bShow, nStatus);

	m_lineFromFdp = 0;
	m_lineFromMdp = 0;
	m_lineToFdp = pMainDlg->m_fdpMsgInfoList.size () ? pMainDlg->m_fdpMsgInfoList.size () - 1 : 0;
	m_lineToMdp = pMainDlg->m_mdpMsgInfoList.size () ? pMainDlg->m_mdpMsgInfoList.size () - 1 : 0;

#if defined(PSASN1) //ASN.1 For PS
    m_lineFromPsp = 0;
    m_lineToPsp = pMainDlg->m_psLogInfoList.size () ? pMainDlg->m_psLogInfoList.size () - 1 : 0;
#endif

    UpdateData (FALSE);
}


BOOL CDlgSaveLine::PreTranslateMessage(MSG* pMsg) 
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

void CDlgSaveLine::OnBtnSave() 
{
    char    szFilter[] = "AlphaDM Log file(*.mdp)|*.mdp||";
    CString newFileName;
    CFileDialog fileDlg (FALSE, NULL, pMainDlg->m_saveFileName, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);    
    
    UpdateData (TRUE);
    
    m_bSaveWithLine = GET_ITEM (IDC_RDO_SAVE_OPTION1); 

    if (m_bSaveWithLine)    /* line */
    {
        if (m_lineFromFdp > m_lineToFdp || m_lineFromMdp > m_lineToMdp || m_lineFromPsp > m_lineToPsp)
        {
            AfxMessageBox ("LineTo must be greater than LineFrom");
            return;
        }
    }
    else     /* file size */
    {
        if (m_maxFileSize == 0 || m_maxFileSize >= 200)
        {
            AfxMessageBox ("Invalid File Size !! (1 ~ 200 MB)");
            return;
        }
    }
    
    if (pMainDlg->m_saveFileName == "" || pMainDlg->m_saveFileName == "*.mdp")
    {
        CString appPath;
        CTime ti = CTime::GetCurrentTime();
        pMainDlg->m_saveFileName.Format ("%salpha_%02d%02d_%02d%02d%02d", 
            pMainDlg->m_appPath, ti.GetMonth(), ti.GetDay(), ti.GetHour(), ti.GetMinute(),ti.GetSecond()); 
    }       

    if (IDOK == fileDlg.DoModal ())
    {
        pMainDlg->m_saveFileName = fileDlg.GetPathName ();
    }
    else
    {
        return;
    }

    if (m_bSaveWithLine)    /* line */
    {
        newFileName = pMainDlg->m_saveFileName + ".mdp";
        pMainDlg->m_mdpMsgInfoList.save_option ((char*)(LPCTSTR)newFileName, m_lineFromMdp, m_lineToMdp, 0);
        newFileName = pMainDlg->m_saveFileName + ".fdp";
        pMainDlg->m_fdpMsgInfoList.save_option ((char*)(LPCTSTR)newFileName, m_lineFromFdp, m_lineToFdp, 0);

#if defined(PSASN1) //ASN.1 For PS
        if (0 < pMainDlg->m_psLogInfoList.size ())
        {
            newFileName = pMainDlg->m_saveFileName + ".psp";
            pMainDlg->m_psLogInfoList.save_option ((char*)(LPCTSTR)newFileName, m_lineFromPsp, m_lineToPsp, 0);

            if (NULL != pMainDlg->m_psLogDataFile)
            {
                PSLOG_PART_TYPE partInfo;
                PSP_MSG_INFO firstPsp;
                PSP_MSG_INFO lastPsp;

                partInfo.hdrSize = sizeof (firstPsp.hdr);
                partInfo.ftrSize = sizeof (firstPsp.ftr);
                if (pMainDlg->m_psLogInfoList.get (&firstPsp, m_lineFromPsp))
                {
                    partInfo.firstHdr = firstPsp.hdr;
                    partInfo.firstFtr = firstPsp.ftr;
                }
                else
                {
                    partInfo.firstHdr = NULL;
                    partInfo.firstFtr = NULL;
                }
                if (pMainDlg->m_psLogInfoList.get (&lastPsp, m_lineToPsp))
                {
                    partInfo.lastHdr = lastPsp.hdr;
                    partInfo.lastFtr = lastPsp.ftr;
                }
                else
                {
                    partInfo.lastHdr = NULL;
                    partInfo.lastFtr = NULL;
                }

                newFileName = pMainDlg->m_saveFileName + ".db3";
                pMainDlg->m_psLogDataFile->SavePart ((LPCTSTR)newFileName, &partInfo);
            }
        }
#endif // defined(PSASN1)
    }
    else     /* file size */
    {
        newFileName = pMainDlg->m_saveFileName + ".mdp";
        pMainDlg->m_mdpMsgInfoList.save_option ((char*)(LPCTSTR)newFileName, 0, 0, m_maxFileSize * 1024*1024);
        newFileName = pMainDlg->m_saveFileName + ".fdp";
        pMainDlg->m_fdpMsgInfoList.save_option ((char*)(LPCTSTR)newFileName, 0, 0, m_maxFileSize * 1024*1024);

#if defined(PSASN1) //ASN.1 For PS
        if (0 < pMainDlg->m_psLogInfoList.size ())
        {
            newFileName = pMainDlg->m_saveFileName + ".psp";
            pMainDlg->m_psLogInfoList.save_option ((char*)(LPCTSTR)newFileName, 0, 0, m_maxFileSize * 1024*1024);

            if (NULL != pMainDlg->m_psLogDataFile)
            {
                PSLOG_PART_TYPE partInfo;
                PSP_MSG_INFO firstPsp;
                PSP_MSG_INFO lastPsp;

                UINT32 fileSize;
                UINT32 logCount;
                UINT32 unitSize;
                UINT32 totalSize;
                UINT32 firstIdx;

                fileSize = m_maxFileSize * 1024*1024;
                logCount = pMainDlg->m_psLogInfoList.m_size;
                unitSize = pMainDlg->m_psLogInfoList.m_unitSize;
                totalSize = logCount * unitSize;
                if (totalSize < fileSize)
                {
                    fileSize = totalSize;
                }
                firstIdx = logCount - fileSize / unitSize;

                partInfo.hdrSize = sizeof (firstPsp.hdr);
                partInfo.ftrSize = sizeof (firstPsp.ftr);
                if (pMainDlg->m_psLogInfoList.get (&firstPsp, firstIdx))
                {
                    partInfo.firstHdr = firstPsp.hdr;
                    partInfo.firstFtr = firstPsp.ftr;
                }
                else
                {
                    partInfo.firstHdr = NULL;
                    partInfo.firstFtr = NULL;
                }
                if (pMainDlg->m_psLogInfoList.get (&lastPsp, logCount - 1))
                {
                    partInfo.lastHdr = lastPsp.hdr;
                    partInfo.lastFtr = lastPsp.ftr;
                }
                else
                {
                    partInfo.lastHdr = NULL;
                    partInfo.lastFtr = NULL;
                }

                newFileName = pMainDlg->m_saveFileName + ".db3";
                pMainDlg->m_psLogDataFile->SavePart ((LPCTSTR)newFileName, &partInfo);
            }
        }
#endif // defined(PSASN1)
    }

#if defined(INC_TERMINAL) // [LV]TERMINAL
    if (0 < pMainDlg->m_dlgTerm.m_termMsgList.size ())
    {
        FILE    *fp;
        UINT32  size1;

        fp = fopen (pMainDlg->m_saveFileName + ".trm", "wb");
        
        if (!fp)
        {
            AfxMessageBox ("temporary file creation failed");
            return;
        }
        
        size1 = pMainDlg->m_dlgTerm.m_termMsgList.size ();
        if (size1)
        {
            fwrite (&size1, 1, 4, fp);
            fwrite (&pMainDlg->m_dlgTerm.m_termMsgList[0], size1, sizeof(TRM_MSG_INFO), fp);
        }
        
        fclose (fp);
    }
#endif

    AfxMessageBox ("Save Complete");
}


void CDlgSaveLine::OnDestroy() 
{
	CDialog::OnDestroy();
#if defined(INC_SAVE_LINE) // [LV]SAVE_LINE
	GetWindowRect (&pMainDlg->m_wndPosSaveLine);
#endif
}
