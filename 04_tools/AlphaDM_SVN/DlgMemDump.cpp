// DlgMemDump.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgMemDump.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgMemDump dialog
extern CR2DDlg *pMainDlg;

static const int chkList[] = {IDC_CHK_USE1, IDC_CHK_USE2, IDC_CHK_USE3, IDC_CHK_USE4, IDC_CHK_USE5,
    IDC_CHK_USE6, IDC_CHK_USE7, IDC_CHK_USE8, IDC_CHK_USE9, IDC_CHK_USE10};
static const int editAddrList[] = {IDC_EDIT_ADDR1, IDC_EDIT_ADDR2, IDC_EDIT_ADDR3, IDC_EDIT_ADDR4, IDC_EDIT_ADDR5,
    IDC_EDIT_ADDR6, IDC_EDIT_ADDR7, IDC_EDIT_ADDR8, IDC_EDIT_ADDR9, IDC_EDIT_ADDR10};

CDlgMemDump::CDlgMemDump(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgMemDump::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgMemDump)
	m_period = 1;
	m_dumpSize = 128;
	m_startAddr = _T("840b0120");
	m_writeAddr = _T("840b0120");
	m_writeData = _T("00000000");
	//}}AFX_DATA_INIT
}


void CDlgMemDump::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgMemDump)
	DDX_Control(pDX, IDC_CBO_BITS, m_cboBits);
	DDX_Text(pDX, IDC_EDIT_PERIOD, m_period);
	DDX_Text(pDX, IDC_EDIT_DUMP_SIZE, m_dumpSize);
	DDX_Text(pDX, IDC_EDIT_START_ADDR, m_startAddr);
	DDX_Text(pDX, IDC_EDIT_WRITE_ADDR, m_writeAddr);
	DDX_Text(pDX, IDC_EDIT_WRITE_DATA, m_writeData);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgMemDump, CDialog)
	//{{AFX_MSG_MAP(CDlgMemDump)
	ON_BN_CLICKED(IDC_BTN_DUMP_DO, OnBtnDumpDo)
	ON_BN_CLICKED(IDC_BTN_CGET_DO, OnBtnCgetDo)
	ON_BN_CLICKED(IDC_BTN_WRITE_DO, OnBtnWriteDo)
	ON_WM_DESTROY()
	ON_BN_CLICKED(IDC_BTN_LOAD, OnBtnLoad)
	ON_BN_CLICKED(IDC_BTN_SAVE, OnBtnSave)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgMemDump message handlers

void CDlgMemDump::SetAddress (UINT32 *addr, UINT32 size, BOOL ena)
{
    char   buff[128];
    UINT32 i;

    for (i = 0; i < size; i++)
    {
#if defined(INC_MEM_DUMP) // [LV]DUMP
        pMainDlg->m_memAddrList[i] = addr[i];
#endif
        sprintf (buff, "%X", addr[i]);
        SET_TEXT (editAddrList[i], buff);
        SET_ITEM (chkList[i], ena);
    }
}

BOOL CDlgMemDump::OnInitDialog() 
{
	CDialog::OnInitDialog();
    
	m_cboBits.AddString ("8");
    m_cboBits.AddString ("16");
    m_cboBits.AddString ("32");    

#if defined(INC_MEM_DUMP) // [LV]DUMP
    m_cboBits.SetCurSel (pMainDlg->m_memBits);

    m_startAddr.Format ("%X", pMainDlg->m_memStAddr);
    m_dumpSize = pMainDlg->m_memSize;
    m_period = pMainDlg->m_memPeriod;
    m_writeAddr.Format ("%X", pMainDlg->m_memWrAddr);
    m_writeData.Format ("%X", pMainDlg->m_memWrData);
    
    SetAddress (pMainDlg->m_memAddrList, 10, 0);
#endif

#if !defined(INC_GRAPH) // [LV]GRAPH
    GetDlgItem(IDC_CHK_VIEW_GRAPH)->ShowWindow(FALSE);
#endif

    UpdateData (FALSE);
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgMemDump::OnBtnDumpDo() 
{
    CString bits, temp;

	UpdateData (TRUE);
	m_cboBits.GetWindowText (bits);

    temp.Format ("mem dump %s %d %s", m_startAddr, m_dumpSize, bits);

    pMainDlg->SendString ((char*)(LPCTSTR)temp, temp.GetLength ());
}

void CDlgMemDump::OnBtnCgetDo() 
{
    CString bits, temp, str;
    char    fdp[32];
    UINT32  i, first = TRUE;
    BOOL    bViewGraph;

	UpdateData (TRUE);
    m_cboBits.GetWindowText (bits);
    bViewGraph = GET_ITEM (IDC_CHK_VIEW_GRAPH) == 1;

    pMainDlg->m_bDumpView = m_period > 0;

    if (m_period)
    {
        temp = "";
        for (i = 0; i < 10; i++)
        {            
            if (GET_ITEM (chkList[i]) == 1)
            {
                if (bViewGraph)
                {
                    sprintf (fdp, "GRAPH%d", i);
                    if (pMainDlg->FindGraphFromFdpStr (fdp) < 0)
                    {
#if defined(INC_GRAPH) // [LV]GRAPH
                        pMainDlg->CreateGraph (fdp, TRUE);
#endif
                    }
                }
                if (!first)
                {
                    temp += ",";                
                }
                first = FALSE;
                
                ((CButton*)GetDlgItem(editAddrList[i]))->GetWindowText(str);            
                temp += str;
            }
        }

        if (temp == "")
        {
            m_period = 0;
            temp = "0";
            UpdateData (FALSE);
        }
    }
    else
    {
        temp = "0";
    }        

    str.Format ("mem cget %s %s %d", temp, bits, m_period);
    pMainDlg->SendString ((char*)(LPCTSTR)str, str.GetLength ());
}


void CDlgMemDump::OnBtnWriteDo() 
{
    CString bits, temp;

	UpdateData (TRUE);
	m_cboBits.GetWindowText (bits);

    temp.Format ("mem set %s %s %s", m_writeAddr, m_writeData, bits);

    pMainDlg->SendString ((char*)(LPCTSTR)temp, temp.GetLength ());
}

void CDlgMemDump::OnDestroy() 
{
    UpdateData (TRUE);
    
	CDialog::OnDestroy();

#if defined(INC_MEM_DUMP) // [LV]DUMP
    UINT32 i;
    char   buff[128];

    GetWindowRect (&pMainDlg->m_wndPosMemDump);

    pMainDlg->m_memBits = m_cboBits.GetCurSel ();

    pMainDlg->m_memStAddr = pMainDlg->StrToHex ((char*)(LPCTSTR)m_startAddr);
    pMainDlg->m_memSize = m_dumpSize;
    pMainDlg->m_memPeriod = m_period;
    pMainDlg->m_memWrAddr = pMainDlg->StrToHex ((char*)(LPCTSTR)m_writeAddr);
    pMainDlg->m_memWrData = pMainDlg->StrToHex ((char*)(LPCTSTR)m_writeData);
    
    for (i = 0; i < 10; i++)
    {
        GET_TEXT (editAddrList[i], buff);
        pMainDlg->m_memAddrList[i] = pMainDlg->StrToHex (buff);
    }
#endif
}

typedef struct 
{
    UINT32 bits;
    UINT32 startAddr;
    UINT32 dumpSize;
    UINT32 period;
    UINT32 bViewGraph;
    UINT32 addrList[10];
    UINT32 bUseAddrList[10];
    UINT32 wrAddr;
    UINT32 wrData;
}
MEM_DUMP_INFO;
    

void CDlgMemDump::OnBtnLoad() 
{
    CString file;
    char szFilter[] = "AlphaDM Memory Dump Setting file (*.amd)|*.amd||";
    
    file.Format ("%sdump\\*.amd", pMainDlg->m_appPath);  
    
    CFileDialog fileDlg (TRUE, "amd", file, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

    if (IDOK == fileDlg.DoModal ())
    {
        file = fileDlg.GetPathName ();        
    }
    else
    {
        return;
    }

    FILE    *fp = fopen (file, "rb");
    UINT32  i;
    char    buff[128];
    MEM_DUMP_INFO memInfo;
    
    if (!fp)
    {
        AfxMessageBox ("File open error !\n");
        return;
    }

    fread (&memInfo, sizeof(memInfo), 1, fp);

    m_cboBits.SetCurSel (memInfo.bits);
    m_startAddr.Format ("%X", memInfo.startAddr);
    m_dumpSize = memInfo.dumpSize;
    m_period = memInfo.period;
    SET_ITEM (IDC_CHK_VIEW_GRAPH, memInfo.bViewGraph);
    m_writeAddr.Format ("%X", memInfo.wrAddr);
    m_writeData.Format ("%X", memInfo.wrData);    
    
    for (i = 0; i < 10; i++)
    {
        sprintf (buff, "%X", memInfo.addrList[i]);
        SET_TEXT (editAddrList[i], buff);
        SET_ITEM (chkList[i], memInfo.bUseAddrList[i]);
    }    

    fclose (fp);

    UpdateData (FALSE);
}

void CDlgMemDump::OnBtnSave() 
{
	CString file;
    char szFilter[] = "AlphaDM Memory Dump Setting file (*.amd)|*.amd||";
    
    file.Format ("%sdump\\mem.amd", pMainDlg->m_appPath);  
    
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
    UINT32  i;
    char    buff[128];
    MEM_DUMP_INFO memInfo;
    
    if (!fp)
    {
        AfxMessageBox ("File open error !\n");
        return;
    }    
    UpdateData (TRUE);
    memInfo.bits = m_cboBits.GetCurSel ();
    memInfo.startAddr = pMainDlg->StrToHex ((char*)(LPCTSTR)m_startAddr);
    memInfo.dumpSize = m_dumpSize;
    memInfo.period = m_period;
    memInfo.wrAddr = pMainDlg->StrToHex ((char*)(LPCTSTR)m_writeAddr);
    memInfo.wrData = pMainDlg->StrToHex ((char*)(LPCTSTR)m_writeData);

    memInfo.bViewGraph = GET_ITEM (IDC_CHK_VIEW_GRAPH) == 1;
    
    for (i = 0; i < 10; i++)
    {
        GET_TEXT (editAddrList[i], buff);
        memInfo.addrList[i] = pMainDlg->StrToHex (buff);        
        memInfo.bUseAddrList[i] = GET_ITEM (chkList[i]) == 1;
    }    

    fwrite (&memInfo, sizeof(memInfo), 1, fp);

    fclose (fp);	
}

