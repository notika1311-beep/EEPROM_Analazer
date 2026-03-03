// R2DDlg.cpp : implementation file
//
#include "stdafx.h"
#define TEST_MODE   0

#include "Define.h"

#include "R2D.h"
#include "R2DDlg.h"
#include "mmsystem.h"
#include "afxpriv.h"
#include "unzip.h"
#include "zip.h"
#include ".\picoc\picoc.h"
#include "os_pipe.h"
#include "dlgFilter.h"
#include "EnumSerial.h"

#if defined(PSASN1) //ASN.1 For PS
#if defined(SHOWLICENSE)
#include "License.h"
#endif
#include "./PS/pslogapi.h"
#endif

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// IPV6 TCP Socket
extern SOCKET ConnSocket;
extern int m_ipv6;

// MAC Address Check
#pragma comment(lib, "iphlpapi.lib")


typedef struct _tagST_MAX_ADDR
{
	BYTE abyMac[6];
}ST_MAX_ADDR, *PST_MAX_ADDR;

typedef struct _tagST_MAX_ADDR_INFO
{
	int				nMacCnt;
	ST_MAX_ADDR		astMacInfo[32];
}ST_MAX_ADDR_INFO, *PST_MAX_ADDR_INFO;

typedef struct _tagST_STR_MAC
{
	char    acMacAddrp[32];
}ST_STR_MAC, *PST_STR_MAC;

typedef struct _tagST_STR_MAC_INFO
{
	int						nMacCnt;
	ST_STR_MAC              aMacAddr[128];
	//ST_TIME_LIMITE		limite_date;
}ST_STR_MAC_INFO, *PST_STR_MAC_INFO;

ST_MAX_ADDR_INFO	m_pstLoadMacInfo;
ST_STR_MAC_INFO		m_stStrMacInfo;

ST_MAX_ADDR*	GetMacInfoValue(int nIndex)
{
	return &m_pstLoadMacInfo.astMacInfo[nIndex];
}

typedef enum
{
    TIMER_ID_UPDATE,
    TIMER_ID_TIME_SYNC,
    TIMER_ID_DISP_FILE_SIZE
}
TIMER_ID;

#define INI_FILENAME    "alphadm.ini"
#define INI_DEFAULT     "alphadm_default.ini"

CR2DDlg *pMainDlg = NULL;
static BOOL bOpen = FALSE;
static const char *pWndItemName[] = 
{
#if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
    "Report", 
#endif
    "Find", 
    "Filter", 
#if defined(INC_FDP_MASK) // [LV]FDP
    "Fdp Mask", 
#endif
#if defined(INC_EXCEL) // [LV]Excel
    "Export", 
#endif
#if defined(INC_MEM_DUMP) // [LV]DUMP
    "Mem Dump", 
#endif
    "Progress", 
#if defined(INC_SAVE_LINE) // [LV]SAVE_LINE
    "Save Line", 
#endif
#if defined(INC_TRIGGER) // [LV]TRIGGER
    "Trigger", 
    "Wait OK", 
#endif
#if defined(INC_READ_ELF) // [LV]ELF
    "List Viewer", 
#endif
    "Goto",
#if defined(PSASN1) //ASN.1 For PS
    "AT Command",
    "UE Status",
#endif
    0
};

#if defined(INC_SCRIPT) // [LV]SCRIPT
UINT ScriptThread (LPVOID lparam);
#endif

double GetPrecisionTime(void) 
{ 
    LARGE_INTEGER lpFrequency; 
    LARGE_INTEGER lpPerformanceCount; 
    QueryPerformanceFrequency(&lpFrequency); 
    QueryPerformanceCounter(&lpPerformanceCount); 
    return (double)lpPerformanceCount.QuadPart /(double)lpFrequency.QuadPart; 
} 

void DPRINT (char *fmt,...)
{    
    //return;
	va_list             ap;
    char                str[1024];
    int                 size;
	
    va_start(ap, fmt);
	
    size = _vsnprintf(str, sizeof(str)-1, fmt, ap);
	OutputDebugString  (str);
	
	va_end (ap);
}

void MSGOUTF (char *fmt,...)
{    
    //return;
	va_list             ap;
    char                str[1024];
    int                 size;
	
    va_start(ap, fmt);
	
    size = _vsnprintf(str, sizeof(str)-1, fmt, ap);
	AfxMessageBox  (str);
	
	va_end (ap);
}

/////////////////////////////////////////////////////////////////////////////
// CAboutDlg dialog used for App About

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// Dialog Data
	//{{AFX_DATA(CAboutDlg)
	enum { IDD = IDD_ABOUTBOX };
#if defined(SHOWLICENSE)
    License *m_pLicDlg;
#endif
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAboutDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	//{{AFX_MSG(CAboutDlg)
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedOk();
	afx_msg void OnClose();
#if defined(SHOWLICENSE)
	afx_msg void OnBnClickedLicense();
#endif
	virtual BOOL OnInitDialog();
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
	//{{AFX_DATA_INIT(CAboutDlg)
#if defined(SHOWLICENSE)
    m_pLicDlg = NULL;
#endif
	//}}AFX_DATA_INIT
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAboutDlg)
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
	//{{AFX_MSG_MAP(CAboutDlg)
		// No message handlers
	//}}AFX_MSG_MAP
	//ON_WM_DEVICECHANGE()
	ON_WM_CLOSE()
	ON_BN_CLICKED(IDOK, &CAboutDlg::OnBnClickedOk)
#if defined(SHOWLICENSE)
	ON_BN_CLICKED(IDC_LICENSE, &CAboutDlg::OnBnClickedLicense)
#endif
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CR2DDlg dialog

CR2DDlg::CR2DDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CR2DDlg::IDD, pParent)
	, m_bComCheck(FALSE)
	, m_bConnCheck(FALSE)
{
	//{{AFX_DATA_INIT(CR2DDlg)
	m_shellInput = _T("");
	//}}AFX_DATA_INIT
	// Note that LoadIcon does not require a subsequent DestroyIcon in Win32
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
#if defined(INC_TERMINAL) // [LV]TERMINAL
    m_bWndOpenTerm = FALSE;
#endif
#if defined(INC_NVM_ANAL) // [LV]NVM
    m_bWndOpenNvm = FALSE;
#endif
#if defined(INC_READ_ELF) // [LV]ELF
    m_bWndOpenElf = FALSE;
#endif
    m_bXmodemRun = FALSE;
#if defined(PSASN1) //ASN.1 For PS
    m_psLogFilterMode = 0;
    m_bWndOpenPsLog = FALSE;
    m_strAtCommandToWake = "ATW";
    m_xAtCommandDelay_ms = 200;
#endif
    m_plotXType = X_BY_LINE_NUMBER;
}

#if defined(MACCHECK)
int CR2DDlg::SetLoadLicenseMacListFile()
{
	BYTE* pOutStr;
	CString strPath, str_new_path;
	CFile hFile;
	char abyDirBuff[1024];
	int nLength, nLoop, status = 1;

	memset(&m_stStrMacInfo, 0, sizeof(ST_STR_MAC_INFO));

	::GetCurrentDirectory(1024, abyDirBuff);
	strPath.Format("%s\\%s", abyDirBuff, LICENSE_FILE_NAME);
	//strPath.Format(".\%s",LICENSE_FILE_NAME);
	// LICENSE_FILE_NAME LICENSE.dat
	if (hFile.Open(strPath, CFile::modeReadWrite) == FALSE)
	{
		return -1;
	}

	nLength = (int)hFile.GetLength();
	pOutStr = new BYTE[nLength];
	hFile.Read(pOutStr, nLength);
	hFile.Close();

	nLength = sizeof(ST_STR_MAC_INFO) / ARIA_MAX_BYTE;

	BYTE* pValue = (UINT8*)&m_stStrMacInfo;
	for (nLoop = 0; nLoop < nLength; nLoop++)
	{
		aria_descrypt(&pOutStr[nLoop*ARIA_MAX_BYTE], (UINT8*)ARIA_MASTER_KEY_VALUE, (UINT8*)pValue);
		pValue += ARIA_MAX_BYTE;
	}

	delete pOutStr;

	return status;
}

void CR2DDlg::SetUpdateLicenseFile(CString str_lecese_file)
{
	CString strMac, strMsg;
	int nLoop, nLength;
	BYTE* pOutStr;
	BYTE* pValue;
	CFile hFile;

	if (hFile.Open(str_lecese_file, CFile::modeCreate | CFile::modeReadWrite) == FALSE)
	{
		return;
	}

	pOutStr = new BYTE[sizeof(ST_STR_MAC_INFO)];
	nLength = sizeof(ST_STR_MAC_INFO) / ARIA_MAX_BYTE;

	pValue = (UINT8*)&m_stStrMacInfo;
	for (nLoop = 0; nLoop < nLength; nLoop++)
	{
		aria_encrypt((UINT8*)pValue, (UINT8*)ARIA_MASTER_KEY_VALUE, &pOutStr[nLoop*ARIA_MAX_BYTE]);
		pValue += ARIA_MAX_BYTE;
	}

	hFile.Write(pOutStr, sizeof(ST_STR_MAC_INFO));
	hFile.Close();

	delete pOutStr;
}

BOOL CR2DDlg::GetNetworkInfo()
{
	
	ST_MAX_ADDR* pMacInfo;
	PFIXED_INFO pFixedInfo;
	PIP_ADAPTER_INFO pAdapterInfo, pAdapt;
	DWORD AdapterInfoSize;
	DWORD FixedInfoSize = 0;
	DWORD dwError;
	CString strResult, strTemp, strPath;

	CFile hFile;
	char abyDirBuff[1024];
	memset(&m_pstLoadMacInfo, 0, sizeof(m_pstLoadMacInfo));

	if ((dwError = GetNetworkParams(NULL, &FixedInfoSize)) != 0)
	{
		if (dwError != ERROR_BUFFER_OVERFLOW)
		{
			return FALSE;
		}
	}

	pFixedInfo = (PFIXED_INFO)GlobalAlloc(GPTR, FixedInfoSize);
	if (pFixedInfo == NULL)
	{
		return FALSE;
	}


	if ((dwError = GetNetworkParams(pFixedInfo, &FixedInfoSize)) == 0)
	{

	}
	else
	{
		return FALSE;
	}

	AdapterInfoSize = 0;
	if ((dwError = GetAdaptersInfo(NULL, &AdapterInfoSize)) != 0)
	{
		if (dwError != ERROR_BUFFER_OVERFLOW)
		{
			return FALSE;
		}
	}

	if ((pAdapterInfo = (PIP_ADAPTER_INFO)GlobalAlloc(GPTR, AdapterInfoSize)) == NULL)
	{
		return FALSE;
	}

	if ((dwError = GetAdaptersInfo(pAdapterInfo, &AdapterInfoSize)) != 0)
	{
		return FALSE;
	}

	::GetCurrentDirectory(1024, abyDirBuff);
	strPath.Format("%s\\your_mac_list.ini", abyDirBuff);
	hFile.Open(strPath, CFile::modeCreate | CFile::modeReadWrite);

	pAdapt = pAdapterInfo;
	while (pAdapt)
	{

		strResult.Empty();
		pMacInfo = &m_pstLoadMacInfo.astMacInfo[m_pstLoadMacInfo.nMacCnt++]; //  GetMacInfoValue(m_pstLoadMacInfo->nMacCnt++);
		for (UINT i = 0; i<pAdapt->AddressLength; i++)
		{
			pMacInfo->abyMac[i] = (BYTE)pAdapt->Address[i];
			if (i == (pAdapt->AddressLength - 1))
			{
				strTemp.Format("%.2X", (int)pAdapt->Address[i]);
			}
			else
			{
				strTemp.Format("%.2X-", (int)pAdapt->Address[i]);
			}
			strResult += strTemp;
		}

		strResult += "\r\n";
		hFile.Write(strResult.GetBuffer(), strResult.GetLength());
		pAdapt = pAdapt->Next;
	}
	hFile.Close();

	if (m_pstLoadMacInfo.nMacCnt)
	{
		return TRUE;
	}

	return FALSE;
}

BOOL CR2DDlg::GetYourMacAddressCheck()
{
	int nLoop, nIndex;
	CString strMac, strMsg;
	ST_MAX_ADDR* pMacInfo;
	char*		pEntryMac;

	if (GetNetworkInfo() == FALSE)
	{
		AfxMessageBox("네트워크 정보를 확인 할 수 없습니다.");
		return FALSE;
	}

	if (m_pstLoadMacInfo.nMacCnt == 0)
	{
		AfxMessageBox("네트워크 정보를 확인 할 수 없습니다.");
		return FALSE;
	}

	int get_license_file;
	get_license_file = SetLoadLicenseMacListFile();

	if (get_license_file == -1)
	{
		strMsg.Format("PC에 license 파일이 없습니다. 해당 업체에 문의 바랍니다.\r\n\r\n경기도 성남시 분당구 판교로 255번길 24 아이앤씨테크놀로지\r\n031-696-3300");
		AfxMessageBox(strMsg);
		return FALSE;
	}

	for (nLoop = 0; nLoop < m_pstLoadMacInfo.nMacCnt; nLoop++)
	{
		pMacInfo = GetMacInfoValue(nLoop);
		strMac.Format("%.2X-%.2X-%.2X-%.2X-%.2X-%.2X",
			(BYTE)pMacInfo->abyMac[0], (BYTE)pMacInfo->abyMac[1], (BYTE)pMacInfo->abyMac[2],
			(BYTE)pMacInfo->abyMac[3], (BYTE)pMacInfo->abyMac[4], (BYTE)pMacInfo->abyMac[5]);

		int nListCnt;
		ST_STR_MAC*	pMacInfo;
		nListCnt = m_stStrMacInfo.nMacCnt;

		for (nIndex = 0; nIndex < nListCnt; nIndex++)
		{
			pMacInfo = &m_stStrMacInfo.aMacAddr[nIndex];
			pEntryMac = pMacInfo->acMacAddrp;
			if (strMac.Compare(pEntryMac) == 0)
			{
				return TRUE;
			}
		}
	}

	strMsg.Format("등록되지 않는 PC 입니다. 해당 업체에 문의 바랍니다.\r\n\r\n경기도 성남시 분당구 판교로 255번길 24 아이앤씨테크놀로지\r\n031-696-3300");
	AfxMessageBox(strMsg);
	return FALSE;
}
#endif /* MACCHECK */

void CR2DDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CR2DDlg)
	DDX_Control(pDX, IDC_SPLIT_BAR, m_splitBar);
#if defined(INC_TERMINAL) // [LV]TERMINAL
	DDX_Control(pDX, IDC_CBO_TERM_PORT, m_cboTermPort);
#endif
	DDX_Control(pDX, IDC_CBO_SPEED, m_cboSpeed);
	DDX_Control(pDX, IDC_CBO_PORT, m_cboPort);
	DDX_Control(pDX, IDC_LIST_MDP, m_lstMdp);
	DDX_Control(pDX, IDC_LIST_FDP, m_lstFdp);
	DDX_Text(pDX, IDC_EDIT_INPUT, m_shellInput);
	DDV_MaxChars(pDX, m_shellInput, 128);
	//}}AFX_DATA_MAP
#if defined(INC_COM_CHECK)
	DDX_Check(pDX, IDC_COM_CHECK, m_bComCheck);
	DDX_Check(pDX, IDC_CONN_CHECK, m_bConnCheck);
	DDX_Control(pDX, IDC_CONN_CHECK, m_CConnCheck);
#endif
}

BEGIN_MESSAGE_MAP(CR2DDlg, CDialog)
	//{{AFX_MSG_MAP(CR2DDlg)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_NOTIFY(LVN_GETDISPINFO, IDC_LIST_FDP, OnGetdispinfoListFdp)
	ON_NOTIFY(LVN_GETDISPINFO, IDC_LIST_MDP, OnGetdispinfoListMdp)
	ON_EN_CHANGE(IDC_EDIT_INPUT, OnChangeEditInput)
    ON_EN_KILLFOCUS(IDC_EDIT_INPUT, &CR2DDlg::OnKillfocusEditInput)
	ON_WM_TIMER()
	ON_NOTIFY(NM_CLICK, IDC_LIST_MDP, OnClickListMdp)
	ON_NOTIFY(NM_CLICK, IDC_LIST_FDP, OnClickListFdp)
	ON_WM_SIZE()
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_MDP, OnDblclkListMdp)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_FDP, OnDblclkListFdp)
	ON_WM_DESTROY()
	ON_MESSAGE(WM_DEVICECHANGE, OnMyDeviceChange)
#if defined(INC_GRAPH) // [LV]GRAPH
    ON_MESSAGE(WM_CLOSE_GRAPH, OnCloseGraph)
    ON_MESSAGE(WM_CREATE_GRAPH, OnCreateGraph)
#endif
    ON_MESSAGE(WM_PORT_CONNECT, OnPortConnect)  
    ON_MESSAGE(WM_PORT_DISCONNECT, OnPortDisconnect)  
#if defined(INC_PLOT) // [LV]PLOT
	ON_MESSAGE(WM_ADD_PLOT, OnAddPlotFromInterp)
	ON_MESSAGE(WM_CLEAR_PLOT, OnClearPlotFromInterp)
	ON_MESSAGE(WM_CLOSE_PLOT, OnClosePlot)
#endif
#if defined(INC_MACRO) // [LV]MACRO
    ON_MESSAGE(WM_CLOSE_MACRO, OnCloseMacro)
#endif
	ON_COMMAND(ID_TB_OPEN, OnTbOpen)
#if defined(INC_OFFSET) // [LV]OFFSET
	ON_COMMAND(ID_TB_OFFSET, OnTbOffset)
#endif    
	ON_COMMAND(ID_TB_LOAD, OnTbLoad)
#if defined(INC_HEXDEC) // [LV]HEXDEC
	ON_COMMAND(ID_TB_HEXDEC, OnTbHexdec)
#endif
	ON_COMMAND(ID_TB_FIND, OnTbFind)
	ON_COMMAND(ID_TB_FILTER, OnTbFilter)
#if defined(INC_FDP_MASK) // [LV]FDP
	ON_COMMAND(ID_TB_FDPMASK, OnTbFdpmask)
#endif
#if defined(INC_FDP_DESC) // [LV]FDP
	ON_COMMAND(ID_TB_FDP_DESC, OnTbFdpDesc)
#endif
#if defined(INC_BTN_COPY) // [LV]COPY
    ON_COMMAND(ID_TB_COPY, OnTbCopy)
#endif
	ON_COMMAND(ID_TB_CLEAR, OnTbClear)
	ON_COMMAND(ID_TB_AUTOSCROLL, OnTbAutoscroll)
#if defined(INC_TRIGGER) // [LV]TRIGGER
	ON_COMMAND(ID_TB_TRIGGER, OnTbTrigger)
#endif
	ON_COMMAND(ID_TB_SAVE, OnTbSave)
#if defined(INC_REPORT) // [LV]REPORT
	ON_COMMAND(ID_TB_REPORT, OnTbReport)
#endif
	ON_COMMAND(ID_TB_PORT_SCAN, OnTbPortScan)
#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING  
	ON_COMMAND(ID_TB_OUTDBGSTRING, OnTbOutdbgstring)
#endif
#if defined(INC_OS_PROFILE) // [LV]PROFILE
	ON_COMMAND(ID_TB_OS_PROFILE, OnTbOsProfile)
#endif
#if defined(INC_TERMINAL) // [LV]TERMINAL
	ON_COMMAND(ID_TB_TERMINAL, OnTbTerminal)
#endif
	ON_WM_DROPFILES()
#if defined(INC_TIME_SYNC) // [LV]TIME_SYNC
	ON_COMMAND(ID_TB_TIME_SYNC, OnTbTimeSync)
#endif
#if defined(INC_SCRIPT) // [LV]SCRIPT
	ON_COMMAND(ID_TB_SCRIPT, OnTbScript)
#endif
#if defined(INC_GRAPH) // [LV]GRAPH
	ON_COMMAND(ID_TB_GRAPH, OnTbGraph)
#endif
	ON_NOTIFY(NM_RCLICK, IDC_LIST_FDP, OnRclickListFdp)
	ON_COMMAND(ID_MENU_TO_FIND, OnMenuToFind)
#if defined(INC_GRAPH) // [LV]GRAPH
	ON_COMMAND(ID_MENU_TO_GRAPH, OnMenuToGraph)
#endif
#if defined(INC_PLOT) // [LV]PLOT
	ON_COMMAND(ID_MENU_TO_PLOT, OnMenuToPlot)
#endif
#if defined(INC_TRIGGER) // [LV]TRIGGER
    ON_COMMAND(ID_MENU_TO_TRIGGER, OnMenuToTrigger)
#endif
	ON_COMMAND(ID_MENU_TO_FILTER, OnMenuToFilter)
#if defined(INC_OFFSET) // [LV]OFFSET
	ON_COMMAND(ID_MENU_CALC_OFFSET, OnMenuCalcOffset)
#endif
#if defined(INC_MEM_DUMP) // [LV]DUMP
	ON_COMMAND(ID_TB_DUMP, OnTbDump)
#endif
	ON_WM_CLOSE()
#if defined(INC_EXCEL) // [LV]Excel
	ON_COMMAND(ID_TB_EXCEL, OnTbExcel)
#endif
#if defined(INC_LMAC_TS) // [LV]LMAC_TIMESTAMP
	ON_COMMAND(ID_TB_LMAC_TIMESTAMP, OnTbLmacTimestamp)
#endif
#if defined(INC_EXPLORER) // [LV]FILE_EXPLORER 
	ON_COMMAND(ID_TB_FILE_EXPLORER, OnTbFileExplorer)
#endif
	ON_BN_CLICKED(IDC_CHK_HIGH_CAPA, OnChkHighCapa)
	ON_CBN_SELCHANGE(IDC_CBO_SPEED, OnSelchangeCboSpeed)
#if defined(INC_SAVE_LINE) // [LV]SAVE_LINE
	ON_COMMAND(ID_TB_SAVE_LINE, OnTbSaveLine)
#endif
	ON_COMMAND(ID_TB_SIMUL_CONNECT, OnTbSimulConnect)
	ON_COMMAND(ID_TB_FIRMWARE, OnTbFirmware)
#if defined(INC_CHK_FWUP)
	ON_BN_CLICKED(IDC_CHK_FWUP_NOPRESET, OnChkFwupNopreset)
	ON_BN_CLICKED(IDC_CHK_FWUP_LTERFIC, OnChkFwupLterfic)
#endif
    ON_MESSAGE(WM_SOCKET_CONTROL, OnSocketControl)
#if defined(INC_READ_ELF) // [LV]ELF
	ON_COMMAND(ID_TB_READ_ELF, OnTbReadElf)
#endif	
#if defined(INC_NVM_ANAL) // [LV]NVM
	ON_COMMAND(ID_TB_NVM_ANAL, OnTbNvmAnal)
#endif
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
#if defined(INC_MACRO) // [LV]MACRO
	ON_COMMAND(ID_TB_MACRO, OnTbMacro)
#endif
#if defined(INC_PLOT) // [LV]PLOT
	ON_COMMAND(ID_TB_PLOT, OnTbPlot)
#endif
	ON_BN_CLICKED(IDC_CHK_UTF8, OnChkUtf8)
	ON_COMMAND(ID_TB_TCP_CONNECT, OnTbTcpConnect)
	ON_COMMAND(ID_TB_THEME_COLOR, OnTbThemeColor)
#if defined(PSASN1) //ASN.1 For PS
    ON_COMMAND(ID_TB_PS_LOG, OnTbPsLogButton)
#if !defined(PSLIGHT)
    ON_COMMAND(ID_TB_MEAS_PLOT, OnTbMeasPlot)
    ON_COMMAND(ID_MENU_TO_MEAS_PLOT, OnMenuToMeasPlot)
    ON_MESSAGE(WM_ADD_MEAS_PLOT, OnAddMeasPlotFromInterp)
    ON_MESSAGE(WM_CLEAR_MEAS_PLOT, OnClearMeasPlotFromInterp)
    ON_MESSAGE(WM_CLOSE_MEAS_PLOT, OnCloseMeasPlot)
#endif
    ON_COMMAND(ID_TB_AT_COMMAND, OnTbAtCommand)
    ON_COMMAND(ID_TB_UE_STATUS, OnTbUeStatus)
#endif
#if defined(INC_WIRESHARK) // [LV]LMAC_WIRE
	ON_COMMAND(ID_TB_WIRESHARK, OnTbWireshark)
#endif
	ON_NOTIFY_EX_RANGE(TTN_NEEDTEXTW, 0, 0xFFFF, OnToolTipText)
    ON_NOTIFY_EX_RANGE(TTN_NEEDTEXTA, 0, 0xFFFF, OnToolTipText) 
	//}}AFX_MSG_MAP
	ON_STN_CLICKED(IDC_SPLIT_BAR, &CR2DDlg::OnStnClickedSplitBar)
#if defined(MACCHECK)
	ON_BN_CLICKED(IDC_BUTTON1, &CR2DDlg::OnBnClickedButton1)
#endif
	ON_COMMAND(ID_ACCELERATOR32828, &CR2DDlg::OnAccelerator32828)
	ON_COMMAND(ID_ACCELERATOR32831, &CR2DDlg::OnAccelerator32831)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_MDP, &CR2DDlg::OnLvnItemchangedListMdp)
	ON_COMMAND(IDR_ACCELERATOR1, &CR2DDlg::OnIdrAccelerator1)
	ON_WM_DEVMODECHANGE()
	ON_CBN_SELCHANGE(IDC_CBO_PORT, &CR2DDlg::OnCbnSelchangeCboPort)
#if defined(INC_COM_CHECK)
	ON_BN_CLICKED(IDC_COM_CHECK, &CR2DDlg::OnBnClickedComCheck)
#endif
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_FDP, &CR2DDlg::OnLvnItemchangedListFdp)
#if defined(INC_COM_CHECK)
    ON_BN_CLICKED(IDC_CONN_CHECK, &CR2DDlg::OnBnClickedConnCheck)
#endif
    ON_BN_CLICKED(IDC_CHK_LOG_FRAGMENT, &CR2DDlg::OnBnClickedChkLogFragment)
END_MESSAGE_MAP()

//ON_NOTIFY_EX_RANGE(TTN_NEEDTEXTW, 0, 0xFFFF, OnToolTipText)
//ON_NOTIFY_EX_RANGE(TTN_NEEDTEXTA, 0, 0xFFFF, OnToolTipText) 

/////////////////////////////////////////////////////////////////////////////
// CR2DDlg message handlers
#define BAUD_LIST_STRING    "9600,57600,115200,230400,460800,921600,1000000,1250000,1625000,1843200,2000000,"\
    "2500000,3000000,3250000,3686400,4000000,5000000,6000000,6500000,7000000,7372800,7500000,8000000,10000000,"\
    "12000000"

static const GUID GUID_DEVCLASS_COMPUTER = 
{ 0x4D36E966, 0xE325, 0x11CE, { 0xBF, 0xC1, 0x08, 0x00, 0x2B, 0xE1, 0x03, 0x18} };

// Copy from HKEY_LOCAL_MACHINE\SYSTEM\CurrentControlSet\Control\DeviceClasses
static const GUID GUID_DEVINTERFACE_LIST[] = 
{
	// GUID_DEVINTERFACE_USB_DEVICE
	{ 0xA5DCBF10, 0x6530, 0x11D2, { 0x90, 0x1F, 0x00, 0xC0, 0x4F, 0xB9, 0x51, 0xED } },
		
	// GUID_DEVINTERFACE_DISK
	{ 0x53f56307, 0xb6bf, 0x11d0, { 0x94, 0xf2, 0x00, 0xa0, 0xc9, 0x1e, 0xfb, 0x8b } },
	
	// GUID_DEVINTERFACE_HID, 
	{ 0x4D1E55B2, 0xF16F, 0x11CF, { 0x88, 0xCB, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30 } },
			 
	// GUID_NDIS_LAN_CLASS
	{ 0xad498944, 0x762f, 0x11d0, { 0x8d, 0xcb, 0x00, 0xc0, 0x4f, 0xc3, 0x35, 0x8c } }
	
	//// GUID_DEVINTERFACE_COMPORT
	//{ 0x86e0d1e0, 0x8089, 0x11d0, { 0x9c, 0xe4, 0x08, 0x00, 0x3e, 0x30, 0x1f, 0x73 } },
	
	//// GUID_DEVINTERFACE_SERENUM_BUS_ENUMERATOR
	//{ 0x4D36E978, 0xE325, 0x11CE, { 0xBF, 0xC1, 0x08, 0x00, 0x2B, 0xE1, 0x03, 0x18 } },
	
	//// GUID_DEVINTERFACE_PARALLEL
	//{ 0x97F76EF0, 0xF883, 0x11D0, { 0xAF, 0x1F, 0x00, 0x00, 0xF8, 0x00, 0x84, 0x5C } },
	
	//// GUID_DEVINTERFACE_PARCLASS
	//{ 0x811FC6A5, 0xF728, 0x11D0, { 0xA5, 0x37, 0x00, 0x00, 0xF8, 0x75, 0x3E, 0xD1 } }
};

void CR2DDlg::PrintfMDP (char *fmt,...)
{    
	va_list ap;
    char    str[1024];
    int     size;
	
    va_start(ap, fmt);
	
    size = _vsnprintf(str, sizeof(str)-1, fmt, ap);
	AddMdpMsg (str);
	
	va_end (ap);
}

#if 0 // obsolete
void ScanSerialPort (UINT8 portList[256])
{
    char port[32];
    int  i;
    HANDLE h;

    for (i = 0; i <= 255; i++)
    {
        sprintf (port, "\\\\.\\COM%d", i+1);
        portList[i] = 0;
        
        h = CreateFile (port, GENERIC_READ | GENERIC_WRITE,0,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
        if (h == INVALID_HANDLE_VALUE)
        {
            if (GetLastError() != ERROR_FILE_NOT_FOUND)
            {
                portList[i] = 1;
            }
        }
        else
        {
            portList[i] = 1;
            CloseHandle (h);
        }
    }
}
#else
void ScanSerialPort (UINT8 portList[256])
{
   HKEY h_CommKey;
   LONG lRegKey;
   DWORD nSize = MAX_PATH;
   char acStr[MAX_PATH];
   int nComCount = 0;

   lRegKey = RegOpenKeyEx(HKEY_LOCAL_MACHINE, "HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ | KEY_QUERY_VALUE, &h_CommKey);
   memset (portList, 0x00, 256);

   while (lRegKey == ERROR_SUCCESS)
   {
       lRegKey = RegEnumValue (h_CommKey, nComCount, acStr, &nSize, NULL, NULL, NULL, NULL);
       if (lRegKey == ERROR_SUCCESS) 
       {
           DWORD dwType, dwSize = MAX_PATH;
           char szBuffer[MAX_PATH];
           RegQueryValueEx (h_CommKey, acStr, 0, &dwType, (LPBYTE)szBuffer, &dwSize);
           portList[atoi(&szBuffer[3])-1] = 1;
           nComCount++;
       }
       nSize = MAX_PATH;
   }
   ::RegCloseKey(h_CommKey);
}
#endif

int ScanSerialCount()
{
	int nComCount = 0;
	UINT8 portList[256];
	int i = 0;

	ScanSerialPort (portList);

	nComCount = 0;
	for (i = 0; i < 256; i++)
	{
		if (portList[i])
			nComCount++;
	}

	return nComCount;
}

int OldPortNumber = 0;

BOOL CR2DDlg::FindPort (BOOL bSearchAny)
{
    UINT32 i;
    int matchNo = 0, matchNo2 = 0;
    BOOL bFind = FALSE;

    m_cboPort.ResetContent ();
#if defined(INC_TERMINAL) // [LV]TERMINAL
    m_cboTermPort.ResetContent ();
#endif

#if 1
    UINT8 portList[256];

    ScanSerialPort (portList);
    
    for (i = 0; i < 256; i++) 
    {
        if (portList[i])
        {
            char str[20];
            UINT32 portNo = i + 1;
            
            sprintf (str, "%d", portNo);
            m_cboPort.AddString (str);  
#if defined(INC_TERMINAL) // [LV]TERMINAL
            m_cboTermPort.AddString (str);
#endif

            if (bSearchAny)
            {
                bFind = TRUE;
            }
            else
            {
                if (portNo == m_port)
                {
                    matchNo = m_cboPort.GetCount() - 1;
                    bFind = TRUE;
                }
#if defined(INC_TERMINAL) // [LV]TERMINAL
                if (portNo == m_termPort)
                {
                    matchNo2 = m_cboPort.GetCount() - 1;
                }
#endif
            }
        }
    }

#else
    CArray<SSerInfo,SSerInfo&> asi;
    EnumSerialPorts (asi, FALSE);
    for (i = 0; i < asi.GetSize(); i++) 
    {
        char str[20];
        
        sprintf (str, "%d", asi[i].portNo);
        m_cboPort.AddString (str);  
#if defined(INC_TERMINAL) // [LV]TERMINAL
        m_cboTermPort.AddString (str);
#endif

        if (bSearchAny)
        {
            bFind = TRUE;
        }
        else
        {
            if (asi[i].portNo== m_port)
            {
                matchNo = m_cboPort.GetCount() - 1;
                bFind = TRUE;
            }
#if defined(INC_TERMINAL) // [LV]TERMINAL
            if (asi[i].portNo == m_termPort)
            {
                matchNo2 = m_cboPort.GetCount() - 1;
            }
#endif
        }
    }
#endif

    if (m_cboPort.GetCount())
    {
        m_cboPort.SetCurSel (matchNo);    
#if defined(INC_TERMINAL) // [LV]TERMINAL
        m_cboTermPort.SetCurSel (matchNo2);
#endif
    }

    UpdateData (FALSE);

    return bFind;
}

BOOL CR2DDlg::InitUsbNoti (void)
{
	HDEVNOTIFY						hDevNotify;
    DEV_BROADCAST_DEVICEINTERFACE	NotificationFilter;

    ZeroMemory (&NotificationFilter, sizeof(NotificationFilter));

    NotificationFilter.dbcc_size		= sizeof (DEV_BROADCAST_DEVICEINTERFACE);
    NotificationFilter.dbcc_devicetype	= DBT_DEVTYP_DEVICEINTERFACE;

	for (int i = 0; i < sizeof (GUID_DEVINTERFACE_LIST) / sizeof(GUID); i++) 
	{
		NotificationFilter.dbcc_classguid = GUID_DEVINTERFACE_LIST[i];

		hDevNotify = RegisterDeviceNotification (this->GetSafeHwnd(), &NotificationFilter, DEVICE_NOTIFY_WINDOW_HANDLE);

		if (!hDevNotify ) 
		{
			AfxMessageBox ("Can't register device notification: ", MB_ICONEXCLAMATION);
			return FALSE;
		}
	}
	return TRUE;
}

/* toolbar List 
 *  (0)open, sp, 
 *  (2)load, save, sp, 
 *  (5)find, copy, sp, 
 *  (8)filter, trigger, sp
 *  (11)clear, autoscroll, sp
 *  (14)offset, fdp mask, sp,
 *  (17)os prof, report, outputdebugstring, sp
 *  (21)hex/dec
 */

typedef enum
{
    TB_TCP_CONN,
    TB_SIMUL_CONN,
    TB_PORT_SCAN,
    TB_OPEN,
    TB_sp1,
    TB_LOAD,
    TB_SAVE,
    TB_SAVE_LINE,
    TB_EXCEL,
    TB_FILE_EXPLORER,
    TB_sp2,
    TB_FIND,
    TB_COPY,
    TB_sp3,
    TB_FILTER,
    TB_TRIGGER,
    TB_sp4,
    TB_CLEAR,
    TB_AUTOSCROLL,
    TB_TIME_SYNC,
    TB_sp5,
    TB_OFFSET,
    TB_FDP_MASK,
    TB_sp6,
    TB_OS_PROFILE,
    TB_REPORT,
    TB_LMAC_TS,
    TB_OUTDBGSTR,
    TB_sp7,
    TB_HEXDEC,
    TB_FDP_DESC,
    TB_sp8,
    TB_TERMINAL,
    TB_SCRIPT,
    TB_GRAPH,
    TB_PLOT,
    TB_WIRESHARK,
    TB_DUMP,
    TB_sp9,
    TB_FIRMWARE,
    TB_READ_ELF_SYM,
    TB_NVM_ANAL,
    TB_MACRO,
    TB_sp10,
    TB_THEME,
    TB_sp11,
    TB_PS_LOG,
    TB_MEAS_PLOT,
    TB_AT_COMMAND,
    TB_UE_STATUS,
}
TOOLBAR_ITEM;

void CR2DDlg::LoadToolBarInDialog (void)
{
    if(!m_wndToolBar.Create (this) || !m_wndToolBar.LoadToolBar (IDR_TOOLBAR_MAIN))
    {
        return;
    }
    m_wndToolBar.ShowWindow (SW_SHOW);
    m_wndToolBar.SetBarStyle(CBRS_ALIGN_TOP | CBRS_TOOLTIPS | CBRS_FLYBY);    
    RepositionBars(AFX_IDW_CONTROLBAR_FIRST, AFX_IDW_CONTROLBAR_LAST, 0);

    m_wndToolBar.SetButtonStyle (TB_TCP_CONN, TBBS_CHECKBOX);
    m_wndToolBar.SetButtonStyle (TB_SIMUL_CONN, TBBS_CHECKBOX);
    m_wndToolBar.SetButtonStyle (TB_OPEN,       TBBS_CHECKBOX);
    m_wndToolBar.SetButtonStyle (TB_AUTOSCROLL, TBBS_CHECKBOX);
#if defined(INC_TIME_SYNC) // [LV]TIME_SYNC
    m_wndToolBar.SetButtonStyle (TB_TIME_SYNC,  TBBS_CHECKBOX);
#endif
#if defined(INC_OS_PROFILE) // [LV]PROFILE
    m_wndToolBar.SetButtonStyle (TB_OS_PROFILE, TBBS_CHECKBOX);
#endif
#if defined(INC_REPORT) // [LV]REPORT
    m_wndToolBar.SetButtonStyle (TB_REPORT,     TBBS_CHECKBOX);
#endif
#if defined(INC_LMAC_TS) // [LV]LMAC_TIMESTAMP
    m_wndToolBar.SetButtonStyle (TB_LMAC_TS,    TBBS_CHECKBOX);
#endif
#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
    m_wndToolBar.SetButtonStyle (TB_OUTDBGSTR,  TBBS_CHECKBOX);
#endif
#if defined(INC_HEXDEC) // [LV]HEXDEC
    m_wndToolBar.SetButtonStyle (TB_HEXDEC,     TBBS_CHECKBOX);
#endif
#if defined(INC_FDP_DESC) // [LV]FDP
    m_wndToolBar.SetButtonStyle (TB_FDP_DESC,   TBBS_CHECKBOX);
#endif
#if defined(INC_TERMINAL) // [LV]TERMINAL
    m_wndToolBar.SetButtonStyle (TB_TERMINAL,   TBBS_CHECKBOX);
#endif
    m_wndToolBar.SetButtonStyle (TB_THEME,      TBBS_CHECKBOX);
#if defined(PSASN1) //ASN.1 For PS
    m_wndToolBar.SetButtonStyle (TB_PS_LOG,     TBBS_CHECKBOX);
    m_wndToolBar.SetButtonStyle (TB_AT_COMMAND, TBBS_CHECKBOX);
    m_wndToolBar.SetButtonStyle (TB_UE_STATUS,  TBBS_CHECKBOX);
#endif
}

void CR2DDlg::LoadHotKeyInfo (void)
{
    char temp[128], *ptr;    
    FILE *fp = fopen (m_appPath + "hotkey.inf", "r");    

    m_hotKeyMax = 0;

    if (!fp)
    {    
        return;
    }
    
    while (!feof (fp))
    {
        if (fgets (temp, sizeof (temp), fp))
        {
            ptr = trimLeft (temp);
            if (!ptr || (ptr && (!*ptr || *ptr == '#' || ptr[1] != ',') ))
            {
                continue;
            }
                        
            trimRight (ptr);

            m_hotKeyList[m_hotKeyMax].keyCode = ptr[0];
            strcpy (m_hotKeyList[m_hotKeyMax].shellCmd, &ptr[2]);
            
            m_hotKeyMax++;            

            if (m_hotKeyMax >= HOTKEY_MAX)
            {
                break;
            }            
        }
    }

    fclose (fp);
}

void CR2DDlg::DispFwInfo (char *filename)
{
    #define FW_VERSION_NUM_M        (0x00001FFF) /* 13 bit */
    #define FW_MODULE_TYPE_M        (0x00006000) /* 2 bit */
    #define FW_ANTENNA_TYPE_M       (0x00018000) /* 2 bit */
    #define FW_INTERFACE_TYPE_M     (0x00060000) /* 2 bit */
    #define FW_IF_SUB_TYPE_M        (0x00380000) /* 3 bit */
    #define FW_FW_IMAGE_LOAD_M      (0x00C00000) /* 2 bit */
    #define FW_FLASH_SIZE_M         (0x03000000) /* 2 bit */
    #define FW_FLASH_FILE_SYSTEM_M  (0x04000000) /* 1 bit */
    #define FW_FLASH_NV_SYSTEM_M    (0x08000000) /* 1 bit */
    #define FW_HW_CLOCK_TYPE_M      (0x10000000) /* 1 bit */
    #define FW_HW_POWER_SAVE_M      (0x20000000) /* 1 bit */

    #define FW_HOST_PWR_ON_MSG_M    (0x80000000) /* 1 bit */

    #define FW_CUSTOMER_NAME_M         (0x03FF) /* 10 bit */
    #define FW_CUSTOMER_RELEASE_M       (0x0C00) /* 2 bit */

    #define FW_CUSTOMER_NCON_OFFICIAL  (0x0000)
    #define FW_CUSTOMER_CON_OFFICIAL   (0x0400)
    #define FW_CUSTOMER_NCON_NOFFICIAL (0x0800)
    #define FW_CUSTOMER_CON_NOFFICIAL  (0x0C00)

    typedef struct
    {
        UINT32  signature;
        UINT32  version;
        UINT32  iram_start;
        UINT32  iram_size;
        UINT32  dram_start;
        UINT32  dram_size;
        UINT16  crc16_iram;
        UINT16  crc16_dram;
        UINT16  srom_size; // KB unit
        UINT16  custom_val;
    }
    FW_INFO;
    
    static const char *xFaceTypeString[3] = 
    {
        "GENERAL",
        "STDA",
        "STDA_TINY"
    };
    
    static const char *xFaceSubTypeString[5] = 
    {
        "NONE", 
        "UART",
        "SDIO",
        "SPI",
        "CM"
    };
    
    static const char *fwImageLoaderString[3] = 
    {
        "NONE", 
        "SF_LOADER",
        "HOST",
    };
    
    static const char *flashSizeString[3] = 
    {
        "NONE", 
        "2MB",
        "4MB",
    };
    
    static const char *moduleTypeString[3] = 
    {
        "NONE", 
        "SH201",
        "SFC201",
    };
    
    static const char *antennaTypeString[3] = 
    {
        "NONE", 
        "U_FL_TYPE",
        "CHIP_TYPE",
    };
    
    static const char *clkTypeString[2] = 
    {
        "26 MHz",
        "40 MHz",
    };
    
    static const char *enableString[2] = 
    {
        "NO",
        "YES",
    };

    const char *contractString[4] = {
        "NCON_OFFICIAL",  // non-contracted official 
        "CON_OFFICIAL",   // contracted official 
        "NCON_NOFFICIAL", // non-contracted non-official release 
        "CON_NOFFICIAL",  // contracted non-official 
    };
    
    UINT32  nVersion;
    UINT32  nContracted;
    UINT32  nXfaceType;
    UINT32  nXfaceSubtype;
    UINT32  bHostPwrOnMsg;
    UINT32  nFwImg;
    UINT32  nSfSize;
    UINT32  bFileSysEnable;
    UINT32  bNvSysEnable;
    UINT32  nModuleType;
    UINT32  nAntType;
    UINT32  nRefClk;
    UINT32  bHwPwrSaveEnable;
    UINT8   custA,custB;
    UINT32  versionValue;
    UINT16  customerValue;
    UINT8   buff[16384+sizeof (FW_INFO)];
    FILE    *fp;
    FW_INFO *pFwInf;
    BOOL    bBoot;

    fp = fopen (filename, "rb");
    if (!fp) return;
    fread (buff, 1, sizeof (buff), fp);
    fclose (fp);

    if (!strncmp ((char*)buff, "Sign", 4))
    {
        pFwInf = (FW_INFO*)buff;
        bBoot = FALSE;
    }
    else  if (!strncmp ((char*)&buff[16384], "Sign", 4))
    {
        pFwInf = (FW_INFO*)&buff[16384];
        bBoot = TRUE;
    }
    else
    {
        AfxMessageBox ("Invalid Firmware Format !!");
        return;
    }

    versionValue = pFwInf->version;
    customerValue = pFwInf->custom_val;        

    nVersion         = (versionValue & FW_VERSION_NUM_M);
    nXfaceType       = (versionValue & FW_INTERFACE_TYPE_M) >> 17;
    nXfaceSubtype    = (versionValue & FW_IF_SUB_TYPE_M) >> 19;
    bHostPwrOnMsg    = (versionValue & FW_HOST_PWR_ON_MSG_M) >> 31;
    nFwImg           = (versionValue & FW_FW_IMAGE_LOAD_M) >> 22;
    nSfSize          = (versionValue & FW_FLASH_SIZE_M) >> 24;
    bFileSysEnable   = (versionValue & FW_FLASH_FILE_SYSTEM_M) >> 26; 
    bNvSysEnable     = (versionValue & FW_FLASH_NV_SYSTEM_M) >> 27;
    nModuleType      = (versionValue & FW_MODULE_TYPE_M) >> 13;
    nAntType         = (versionValue & FW_ANTENNA_TYPE_M) >> 15;
    nRefClk          = (versionValue & FW_HW_CLOCK_TYPE_M) >> 28;
    bHwPwrSaveEnable = (versionValue & FW_HW_POWER_SAVE_M) >> 29;

    custA = 'A' + (customerValue & FW_CUSTOMER_NAME_M)/26;
    custB = 'A' + (customerValue & FW_CUSTOMER_NAME_M)%26;
    nContracted      = (customerValue & FW_CUSTOMER_RELEASE_M) >> 10;

    PrintfMDP ("=---- Firmware File Info -----=");
    PrintfMDP ("    Bootloader = %s", bBoot?"present":"empty");
    PrintfMDP ("    F/W Version : %d", nVersion); 
    PrintfMDP ("    Interface Type : %s", xFaceTypeString[nXfaceType-1]);
    PrintfMDP ("    Interface SubType : %s", xFaceSubTypeString[nXfaceSubtype]);
    PrintfMDP ("    FwImg : %s", fwImageLoaderString[nFwImg]);
    PrintfMDP ("    SfSize : %s", flashSizeString[nSfSize]);
    PrintfMDP ("    FileSysEnable : %s", enableString[bFileSysEnable]);
    PrintfMDP ("    NvSysEnable : %s", enableString[bNvSysEnable]);
    PrintfMDP ("    ModuleType : %s", moduleTypeString[nModuleType]);
    PrintfMDP ("    AntType : %s", antennaTypeString[nAntType]);
    PrintfMDP ("    RefClk : %s", clkTypeString[nRefClk]);
    PrintfMDP ("    HwPwrSaveEnable : %s", enableString[bHwPwrSaveEnable]);
    PrintfMDP ("    Customer : %c%c", custA, custB);
    PrintfMDP ("    Contracted : %s", contractString[nContracted]);
    PrintfMDP ("=-----------------------------=");
}


UINT ToolPipeReceiveThread (LPVOID lparam)
{
    CR2DDlg *pDlg = (CR2DDlg*)lparam;
    char    buff[PIPE_BUF_SIZE];
    int     len;

    pDlg->m_bToolPipeRxThread = TRUE;
    pDlg->m_bToolPipeConnected = FALSE;

    if (!os_pipe_server_create (PIPE_TOOL_PORT))
    {
        AfxMessageBox ("Tool pipe creation failed !!");
    }    
    else
    {
        pDlg->m_bToolPipeConnected = TRUE;
        pMainDlg->AddMdpMsg ("External Tool Connected");
    }    

    while (pDlg->m_bToolPipeRxThread)
    {
        len = PIPE_BUF_SIZE;
        pDlg->ToolPipeReceive (buff, &len);
        
        if (pDlg->m_bConnect && len)
        {
            //pDlg->SendString (buff, len);
            pDlg->m_comm.WriteData ((BYTE*)buff, len);
        }
    }
    
    return 0;
}

void CR2DDlg::ToolPipeInit (void)
{
    AfxBeginThread (ToolPipeReceiveThread, this, THREAD_PRIORITY_NORMAL);
}

void CR2DDlg::ToolPipeClose (void)
{
    m_bToolPipeRxThread = FALSE;
    if (m_bToolPipeConnected)
    {
        m_bToolPipeConnected = FALSE;
        os_pipe_server_close (PIPE_TOOL_PORT);        
    }
}

void CR2DDlg::ToolPipeSend (char *data, int size)
{
    if (m_bToolPipeRxThread && m_bToolPipeConnected)
    {        
        os_pipe_write (PIPE_TOOL_PORT, S_WRITE, data, size+1); /* include null character */
    }
}

void CR2DDlg::ToolPipeReceive (char *data, int *size)
{
    if (*size > PIPE_BUF_SIZE)
    {
        *size = PIPE_BUF_SIZE;
    }
    
    if (!os_pipe_read (PIPE_TOOL_PORT, S_READ, data, size))
    {
        m_bToolPipeConnected = FALSE;
        os_pipe_server_close (PIPE_TOOL_PORT);
        
        if (os_pipe_server_create (PIPE_TOOL_PORT))
        {
            m_bToolPipeConnected = TRUE;
            AfxMessageBox ("External Tool Connected");
        }
        *size = 0;        
    }   
}

void CR2DDlg::CheckAndSetWindowPos (void)
{
    RECT screen;
    UINT32 i;

    static const RECT *pWndItemRect[] = 
    {
#if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
        &m_wndPosReport,
#endif
        &m_wndPosFind,
        &m_wndPosFilter,
#if defined(INC_FDP_MASK) // [LV]FDP
        &m_wndPosFdpMask,
#endif
#if defined(INC_EXCEL) // [LV]Excel
        &m_wndPosExportData,
#endif
#if defined(INC_MEM_DUMP) // [LV]DUMP
        &m_wndPosMemDump,
#endif
        &m_wndPosProgress,
#if defined(INC_SAVE_LINE) // [LV]SAVE_LINE
        &m_wndPosSaveLine,
#endif
#if defined(INC_TRIGGER) // [LV]TRIGGER
        &m_wndPosTrigger,
        &m_wndPosWaitOk,
#endif
#if defined(INC_READ_ELF) // [LV]ELF
        &m_wndPosListViewer,
#endif
        &m_wndPosGoto,
#if defined(PSASN1) //ASN.1 For PS
        &m_wndPosAtCommand,
        &m_wndPosUeStatus,
#endif
    };

    CWnd *pDiagList[] = 
    {
#if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
        &m_dlgVT100,
#endif
        &m_dlgFind,
        &m_dlgFilter,
#if defined(INC_FDP_MASK) // [LV]FDP
        &m_dlgFdpMask,
#endif
#if defined(INC_EXCEL) // [LV]Excel
        &m_dlgExport,
#endif
#if defined(INC_MEM_DUMP) // [LV]DUMP
        &m_dlgMemDump,
#endif
        &m_dlgProgress,
#if defined(INC_SAVE_LINE) // [LV]SAVE_LINE
        &m_dlgSaveLine,
#endif
#if defined(INC_TRIGGER) // [LV]TRIGGER
        &m_dlgTrigger,
        &m_dlgWaitOk,
#endif
#if defined(INC_READ_ELF) // [LV]ELF
        &m_dlgListViewer,
#endif
        &m_dlgGoto,
#if defined(PSASN1) //ASN.1 For PS
        &m_dlgAtCommand,
        &m_dlgUeStatus,
#endif
    };

    CWnd::GetDesktopWindow ()->GetWindowRect (&screen);
    
    GetWindowRect (&m_mainWndPreRect);

    if (m_wndPosMain.left >= screen.left && 
        m_wndPosMain.right <= screen.right && 
        m_wndPosMain.top >= screen.top && 
        m_wndPosMain.bottom <= screen.bottom) 
    {
        MoveWindow (&m_wndPosMain);
    }
    PostMessage (WM_SIZE, 0, 0);    

    i = 0;
    while (pWndItemName[i])
    {
        if (pWndItemRect[i]->left >= screen.left && 
            pWndItemRect[i]->right <= screen.right && 
            pWndItemRect[i]->top >= screen.top && 
            pWndItemRect[i]->bottom <= screen.bottom) 
        {
            pDiagList[i]->MoveWindow (pWndItemRect[i]);
        }    
        i++;
    }

#if defined(INC_TERMINAL) // [LV]TERMINAL
    if (m_bWndOpenTerm)
    {
        OnTbTerminal ();
    }
#endif
#if defined(INC_NVM_ANAL) // [LV]NVM
    if (m_bWndOpenNvm)
    {
        m_dlgNvmAnal.ShowWindow (SW_SHOW);
    }
#endif
#if defined(INC_READ_ELF) // [LV]ELF
    if (m_bWndOpenElf)
    {
        m_dlgElfSym.ShowWindow (SW_SHOW);
    }
#endif
#if defined(PSASN1) //ASN.1 For PS
    if (m_bWndOpenPsLog)
    {
        m_dlgPsLog.ShowWindow (SW_SHOW);
    }
#endif
}

#if TEST_MODE
UINT TestThread (LPVOID lparam)
{
    char str[512];
    int c = 0;
    
    Sleep (1000);
    
    while (1)
    {
        sprintf (str, "mdp test %d\n", c++);
        pMainDlg->AddMdpMsg (str);

        sprintf (str, "fdp test %d\n", c++);
        pMainDlg->AddFdpMsg (str);
        Sleep (0);
    }
    return 0;
}
#endif

BOOL CR2DDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

#if defined (MACCHECK)
    CTime ti = CTime::GetCurrentTime();
    if (ti.GetYear() <= EXP_YEAR &&
        (ti.GetMonth() <= (EXP_MON-1) || (ti.GetMonth() == EXP_MON && ti.GetDay() < EXP_DAY)))
    {

    }
    else
    {
        AfxMessageBox("AlphaDM Expired !!");
        exit(0);
    }
#endif

	// TODO: Add extra initialization here
	// #define ID_ACCELERATOR32828             32828
	// #define ID_ACCELERATOR32831             32831
	m_hAccelTable = ::LoadAccelerators(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_ACCELERATOR1));
	m_hAccelTable = ::LoadAccelerators(AfxGetInstanceHandle(),	MAKEINTRESOURCE(ID_ACCELERATOR32828));
	m_hAccelTable = ::LoadAccelerators(AfxGetInstanceHandle(), MAKEINTRESOURCE(ID_ACCELERATOR32831));

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		CString strAboutMenu;
		strAboutMenu.LoadString(IDS_ABOUTBOX);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	pMainDlg = this;
    
	GetApplicationDir (m_appPath);
    LoadIni ();
    LoadHotKeyInfo ();
    ToolPipeInit ();
    
    #define LVS_EX_DOUBLEBUFFER     0x00010000
    //ListView_SetExtendedListViewStyle (m_lstMdp.m_hWnd, LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES|LVS_EX_DOUBLEBUFFER);
    //ListView_SetExtendedListViewStyle (m_lstFdp.m_hWnd, LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES|LVS_EX_DOUBLEBUFFER);
	ListView_SetExtendedListViewStyle (m_lstMdp.m_hWnd, LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
    ListView_SetExtendedListViewStyle (m_lstFdp.m_hWnd, LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);

    LoadToolBarInDialog ();

    m_lstMdp.SetColorMode (LM_MDP, NULL);
    m_lstMdp.InsertColumn (0, "No",LVCFMT_LEFT,40);    
    m_lstMdp.InsertColumn (1, "Time",LVCFMT_LEFT,40);
    m_lstMdp.InsertColumn (2, "MDP Log",LVCFMT_LEFT,450);
    m_lstFdp.SetColorMode (LM_FDP, NULL);
    m_lstFdp.InsertColumn (0, "No",LVCFMT_LEFT,40);
    m_lstFdp.InsertColumn (1, "Time",LVCFMT_LEFT,40);    
    m_lstFdp.InsertColumn (2, "FDP Log",LVCFMT_LEFT,400);

	UINT32 i;
	char buff[16];

	for (i = 0; i < m_noOfBaud; i++)
	{
		sprintf (buff, "%d", m_baudRateList[i]);
		m_cboSpeed.AddString (buff);
	}
	m_cboSpeed.SetCurSel (m_speed);
	    
    m_bMdpSel           = FALSE;
    m_bTermSel          = FALSE;
    m_bFdpSel           = FALSE;
#if defined(PSASN1) //ASN.1 For PS
    m_bPspSel           = FALSE;
#endif
    m_findItemIdxMdp    = 0;
    m_findItemIdxFdp    = 0;
    m_findItemIdxTerm   = 0;
    m_syncItemIdxMdp    = 0;
    m_syncItemIdxFdp    = 0;
#if defined(PSASN1) //ASN.1 For PS
    m_syncItemIdxPsLog  = 0;
#endif
    m_bReportView       = FALSE;
    m_bProfileView      = FALSE;
    m_bDumpView         = FALSE;
#if defined(INC_TERMINAL) // [LV]TERMINAL
    m_bTermView         = FALSE;
    m_bLoadLog          = FALSE;
#endif
    //m_shellHisSize      = 0;
    m_shellHisPtr       = 0;
#if defined(INC_SCRIPT) // [LV]SCRIPT
    m_hScrThread        = NULL;
#endif
#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
    m_bOutDebugType[0]  = TRUE;
    m_bOutDebugType[1]  = FALSE;
    m_bOutDebugType[2]  = FALSE;
#endif
    m_bFindRun          = FALSE;
    m_bConnect          = FALSE;
    m_bFwUpNoPreset     = FALSE;
    m_bFwUpLteRfic      = FALSE;
    m_bScriptRun        = FALSE;
    m_bLBtnDown         = FALSE;
    m_bUTF8             = FALSE;    
    m_comMode           = CM_SERIAL;
    m_bLogFragment      = FALSE;
    
    os_pipe_init (&m_fifo, NULL, 1024*50, "socket fifo");

    m_inputCntx.wrPtr   = 0 ;
    m_inputCntx.buffSize= sizeof (m_inputCntx.buff) - 9; /* 9 means timestamp and space */
    //m_scriptFileName    = "";
    //m_fwFileName        = "";
#if defined(INC_SCRIPT) // [LV]SCRIPT
    m_scCmpString       = "";
    m_scHdrString       = "";
    m_preFIdx           = -1;
#endif
    m_lbShellHistory    = NULL;
    m_bNoShellHistory   = FALSE;

    SET_TB_ITEM (ID_TB_AUTOSCROLL,      m_bAutoScroll);
#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
	SET_TB_ITEM (ID_TB_OUTDBGSTRING,    m_bOutDebug);
#endif
#if defined(INC_FDP_DESC) // [LV]FDP
    SET_TB_ITEM (ID_TB_FDP_DESC,        m_bViewFdpDesc);
#endif
#if defined(INC_HEXDEC) // [LV]HEXDEC
    SET_TB_ITEM (ID_TB_HEXDEC,          m_numViewMode);
#endif
#if defined(INC_LMAC_TS) // [LV]LMAC_TIMESTAMP
    SET_TB_ITEM (ID_TB_LMAC_TIMESTAMP,  m_bLmacTimeStamp);
#endif
#if defined(INC_TERMINAL) // [LV]TERMINAL
    SET_TB_ITEM (ID_TB_TERMINAL,        m_bTermView);
#endif
#if defined(INC_TIME_SYNC) // [LV]TIME_SYNC
    SET_TB_ITEM (ID_TB_TIME_SYNC,       m_bTimeSync);
#endif    
#if defined(INC_SCRIPT) // [LV]SCRIPT
    //ENA_TB_ITEM (ID_TB_SCRIPT,          FALSE);
#endif
    SET_TB_ITEM (ID_TB_THEME_COLOR,     m_theme);
   
    m_dlgFind.Create (CFind::IDD, this);
#if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
	m_dlgVT100.Create (CDlgVT100::IDD, this);
#endif
	m_dlgFilter.Create (CDlgFilter::IDD, this);
#if defined(INC_TRIGGER) // [LV]TRIGGER
    m_dlgTrigger.Create (CDlgTrigger::IDD, this);
#endif
#if defined(INC_FDP_MASK) // [LV]FDP
	m_dlgFdpMask.Create (CDlgFdpMask::IDD, this);
#endif
    m_dlgTerm.Create (CDlgTerm::IDD, this);//GetDesktopWindow ());    
#if defined(INC_MEM_DUMP) // [LV]DUMP
    m_dlgMemDump.Create (CDlgMemDump::IDD, this);
#endif
#if defined(INC_EXCEL) // [LV]Excel
    m_dlgExport.Create (CDlgExportData::IDD, this);
#endif
	m_dlgProgress.Create (CDlgProgress::IDD, this);
#if defined(INC_SAVE_LINE) // [LV]SAVE_LINE
    m_dlgSaveLine.Create (CDlgSaveLine::IDD, this);
#endif
#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
    m_dlgOutDebug.Create (CDlgOutDebug::IDD, this);
#endif
#if defined(INC_TRIGGER) // [LV]TRIGGER
    m_dlgWaitOk.Create (CDlgWaitOk::IDD, this);
#endif
#if defined(INC_READ_ELF) // [LV]ELF
    m_dlgListViewer.Create (CDlgListViewer::IDD, this);
    m_dlgElfSym.Create (CDlgElfSymbol::IDD, this);
#endif
    m_dlgGoto.Create (CDlgGoto::IDD, this);
#if defined(INC_NVM_ANAL) // [LV]NVM
    m_dlgNvmAnal.Create (CDlgNVMAnal::IDD, this);
#endif
    m_dlgTcpSvrInf.Create (CDlgTcpServerInfo::IDD, this);
#if defined(INC_WIRESHARK) // [LV]LMAC_WIRE
    m_dlgWiresharkOpt.Create (CDlgWiresharkOption::IDD, this);
#endif
#if defined(PSASN1) //ASN.1 For PS
    m_dlgPsLog.Create (IDD_DLG_PSLOG, this);
    m_psLogDataFile = (CPsLogFile *)AfxBeginThread(RUNTIME_CLASS(CPsLogFile));
    m_dlgLogin.Create (CDlgLogin::IDD, this);
    m_showLogin = 1;
    m_doingLogin = 0;
    m_dlgAtCommand.Create (CDlgAtCommand::IDD, this);
    m_dlgUeStatus.Create (CDlgUeStatus::IDD, this);
#endif

    for (i = 0; i < 5; i++)
    {
        m_dlgInterpWin[i].Create (CDlgInterpWindow::IDD, this);
    }
    //InitializeCriticalSection (&m_csMdpMsgList);
    //InitializeCriticalSection (&m_csFdpMsgList);    
    InitializeCriticalSection (&m_csFilter);
#if defined(PSASN1) //ASN.1 For PS
    InitializeCriticalSection (&m_csPsLogFilter);
#endif

    m_hSaveSema = CreateSemaphore (NULL, 1, 1, "CFileVector-SAVE-Sema");
    
	InitUsbNoti ();
    FindPort (SEARCH_ONE);

    //m_msgParser.LoadMsgInfo (m_appPath + "xn_umac_def.h");
#if defined(INC_FDP_DESC) // [LV]FDP
    m_fdpDic.LoadFdpDicInfo (m_appPath + "fdp_desc.csv");
#endif
    DragAcceptFiles (TRUE);

    SetTimer (TIMER_ID_UPDATE, 300, NULL);
#if defined(INC_TIME_SYNC) // [LV]TIME_SYNC
    if (m_bTimeSync)
    {
        SetTimer (TIMER_ID_TIME_SYNC, 200, NULL);
    }
#endif
    OnChkHighCapa ();
        
    if (__argc > 1)
    {
        if (strstr (__argv[1], ".adl") || 
            strstr (__argv[1], ".mdp") ||
            strstr (__argv[1], ".fdp") ||
#if defined(PSASN1) //ASN.1 For PS
            strstr (__argv[1], ".psp") ||
            strstr (__argv[1], ".db3") ||
#endif
            strstr (__argv[1], ".raw") ||
            strstr (__argv[1], ".trm") ||
            strstr (__argv[1], ".txt") ||
            strstr (__argv[1], ".doc") ||
            strstr (__argv[1], ".log"))
        {
            m_saveFileName = __argv[1];
            LogLoad (FALSE);
        }
        else if (strstr (__argv[1], ".bin"))
        {
            DispFwInfo (__argv[1]);
        }
        else
        {
            AfxMessageBox ("Invalid AlphaDM log file(.adl|.mdp) !!");
        }
    }

    ResetModemTimeStamp (0, 0);

    CheckAndSetWindowPos ();
       
    //m_mdpMsgInfoList.init ("mdp", sizeof (MDP_MSG_INFO));
    //m_fdpMsgInfoList.init ("fdp", sizeof (FDP_MSG_INFO));
#if defined(PSASN1) //ASN.1 For PS
    //m_psLogInfoList.init ("psp", sizeof (PSP_MSG_INFO));
#endif

#if defined(PSASN1) //ASN.1 For PS
#if defined(PSLIGHT)
    ENA_TB_ITEM(ID_TB_TCP_CONNECT, FALSE);
    HID_TB_ITEM(ID_TB_TCP_CONNECT, TRUE);
    ENA_TB_ITEM(ID_TB_SIMUL_CONNECT, FALSE);
    HID_TB_ITEM(ID_TB_SIMUL_CONNECT, TRUE);
#endif
#endif
	//TB_sp1
#if !defined(INC_SAVE_LINE) // [LV]SAVE_LINE
	ENA_TB_ITEM(ID_TB_SAVE_LINE, FALSE);
	HID_TB_ITEM(ID_TB_SAVE_LINE, TRUE);
#endif
#if !defined(INC_EXCEL) // [LV]Excel
	ENA_TB_ITEM(ID_TB_EXCEL, FALSE);
	HID_TB_ITEM(ID_TB_EXCEL, TRUE);
#endif
#if !defined(INC_EXPLORER) // [LV]FILE_EXPLORER 
	ENA_TB_ITEM(ID_TB_FILE_EXPLORER, FALSE);
	HID_TB_ITEM(ID_TB_FILE_EXPLORER, TRUE);
#endif
	//TB_sp2
#if !defined(INC_BTN_COPY) // [LV]COPY
	ENA_TB_ITEM(ID_TB_COPY, FALSE);
	HID_TB_ITEM(ID_TB_COPY, TRUE);
#endif
	//TB_sp3
#if !defined(INC_TRIGGER) // [LV]TRIGGER
	ENA_TB_ITEM(ID_TB_TRIGGER, FALSE);
	HID_TB_ITEM(ID_TB_TRIGGER, TRUE);
#endif
	//TB_sp4
#if !defined(INC_TIME_SYNC) // [LV]TIME_SYNC
	ENA_TB_ITEM(ID_TB_TIME_SYNC, FALSE);
	HID_TB_ITEM(ID_TB_TIME_SYNC, TRUE);
#endif
	//TB_sp5
#if !defined(INC_OFFSET) // [LV]OFFSET
	ENA_TB_ITEM(ID_TB_OFFSET, FALSE);
	HID_TB_ITEM(ID_TB_OFFSET, TRUE);
#endif
#if !defined(INC_FDP_MASK) // [LV]FDP
	ENA_TB_ITEM(ID_TB_FDPMASK, FALSE);
	HID_TB_ITEM(ID_TB_FDPMASK, TRUE);
#endif
	//TB_sp6
#if !defined(INC_OS_PROFILE) // [LV]PROFILE
	ENA_TB_ITEM(ID_TB_OS_PROFILE, FALSE);
	HID_TB_ITEM(ID_TB_OS_PROFILE, TRUE);
#endif
#if !defined(INC_REPORT) // [LV]REPORT
	ENA_TB_ITEM(ID_TB_REPORT, FALSE);
	HID_TB_ITEM(ID_TB_REPORT, TRUE);
#endif
#if !defined(INC_LMAC_TS) // [LV]LMAC_TIMESTAMP
	ENA_TB_ITEM(ID_TB_LMAC_TIMESTAMP, FALSE);
	HID_TB_ITEM(ID_TB_LMAC_TIMESTAMP, TRUE);
#endif
#if !defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
	ENA_TB_ITEM(ID_TB_OUTDBGSTRING, FALSE);
	HID_TB_ITEM(ID_TB_OUTDBGSTRING, TRUE);
#endif
	//TB_sp7
#if !defined(INC_HEXDEC) // [LV]HEXDEC
	ENA_TB_ITEM(ID_TB_HEXDEC, FALSE);
	HID_TB_ITEM(ID_TB_HEXDEC, TRUE);
#endif
#if !defined(INC_FDP_DESC) // [LV]FDP
	ENA_TB_ITEM(ID_TB_FDP_DESC, FALSE);
	HID_TB_ITEM(ID_TB_FDP_DESC, TRUE);
#endif
	//TB_sp8
#if !defined(INC_TERMINAL) // [LV]TERMINAL
	ENA_TB_ITEM(ID_TB_TERMINAL, FALSE);
	HID_TB_ITEM(ID_TB_TERMINAL, TRUE);
#endif
#if !defined(INC_SCRIPT) // [LV]SCRIPT
	ENA_TB_ITEM(ID_TB_SCRIPT, FALSE);
	HID_TB_ITEM(ID_TB_SCRIPT, TRUE);
#endif
#if !defined(INC_GRAPH) // [LV]GRAPH
	ENA_TB_ITEM(ID_TB_GRAPH, FALSE);
	HID_TB_ITEM(ID_TB_GRAPH, TRUE);
#endif
#if !defined(INC_PLOT) // [LV]PLOT
	ENA_TB_ITEM(ID_TB_PLOT, FALSE);
	HID_TB_ITEM(ID_TB_PLOT, TRUE);
#endif
#if !defined(INC_WIRESHARK) // [LV]LMAC_WIRE
	ENA_TB_ITEM(ID_TB_WIRESHARK, FALSE);
	HID_TB_ITEM(ID_TB_WIRESHARK, TRUE);
#endif
#if !defined(INC_MEM_DUMP) // [LV]DUMP
	ENA_TB_ITEM(ID_TB_DUMP, FALSE);
	HID_TB_ITEM(ID_TB_DUMP, TRUE);
#endif
	//TB_sp9
#if !defined(INC_READ_ELF) // [LV]ELF
	ENA_TB_ITEM(ID_TB_READ_ELF, FALSE);
	HID_TB_ITEM(ID_TB_READ_ELF, TRUE);
#endif
#if !defined(INC_NVM_ANAL) // [LV]NVM
	ENA_TB_ITEM(ID_TB_NVM_ANAL, FALSE);
	HID_TB_ITEM(ID_TB_NVM_ANAL, TRUE);
#endif
#if !defined(INC_MACRO) // [LV]MACRO
	ENA_TB_ITEM(ID_TB_MACRO, FALSE);
	HID_TB_ITEM(ID_TB_MACRO, TRUE);
#endif
	//TB_sp10

#if !defined(INC_COM_CHECK)
	GetDlgItem(IDC_CONN_CHECK)->ShowWindow(FALSE);
	GetDlgItem(IDC_COM_CHECK)->ShowWindow(FALSE);
#endif

#if !defined(INC_TERMINAL) // [LV]TERMINAL
	GetDlgItem(IDC_STATIC6)->ShowWindow(FALSE);
	GetDlgItem(IDC_CBO_TERM_PORT)->ShowWindow(FALSE);
#endif

#if !defined(INC_CHK_FWUP)
	GetDlgItem(IDC_CHK_FWUP_NOPRESET)->ShowWindow(FALSE);
	GetDlgItem(IDC_CHK_FWUP_LTERFIC)->ShowWindow(FALSE);
#endif

#if !defined(INC_LIST_FDP) // [LV]FDP
	GetDlgItem(IDC_LIST_FDP)->ShowWindow(FALSE);
	GetDlgItem(IDC_LB_STATUS)->ShowWindow(FALSE);
#endif

#if defined(LIGHTVERSION)
#if 0
	string AddLIGHT = _T("[Light Version]");
	string LitVersion = CAPTIONNAME + AddLIGHT;
	SetWindowText(LitVersion.c_str());
#else
    m_strCaption = CAPTIONNAME;
    m_strCaption += _T("[Light Version]");
    SetWindowText(m_strCaption);
#endif
	GetDlgItem(IDC_BUTTON1)->ShowWindow(FALSE);
#else
#if 0
	#if defined(PSASN1) //ASN.1 For PS
	string AddPS = _T("[PS]");
	#else
	string AddPS = _T("");
	#endif
	string LitVersion = CAPTIONNAME + AddPS;
	SetWindowText(LitVersion.c_str());
#else
    #if defined(PSASN1) //ASN.1 For PS
    m_strCaption = CAPTIONNAME;
    m_strCaption += _T("[PS]");
    #else
    m_strCaption = CAPTIONNAME;
    #endif
    SetWindowText(m_strCaption);
#endif
#endif

#if defined(MACCHECK)
	if (GetYourMacAddressCheck())
	{
	
	}
	else
	{
		exit(0);
	}
#else
    GetDlgItem(IDC_BUTTON1)->ShowWindow(FALSE);
#endif

#if defined(PSASN1) //ASN.1 For PS
    ENA_TB_ITEM(ID_TB_PS_LOG, TRUE);
#if !defined(PSLIGHT)
    ENA_TB_ITEM(ID_TB_MEAS_PLOT, TRUE);
#else
    ENA_TB_ITEM(ID_TB_MEAS_PLOT, FALSE);
    HID_TB_ITEM(ID_TB_MEAS_PLOT, TRUE);
#endif
    ENA_TB_ITEM(ID_TB_AT_COMMAND, TRUE);
    if (0 < m_dlgUeStatus.IsAvailable())
    {
        ENA_TB_ITEM(ID_TB_UE_STATUS, TRUE);
    }
    else
    {
        ENA_TB_ITEM(ID_TB_UE_STATUS, FALSE);
        HID_TB_ITEM(ID_TB_UE_STATUS, TRUE);
    }
#else
    ENA_TB_ITEM(ID_TB_PS_LOG, FALSE);
    HID_TB_ITEM(ID_TB_PS_LOG, TRUE);
    ENA_TB_ITEM(ID_TB_MEAS_PLOT, FALSE);
    HID_TB_ITEM(ID_TB_MEAS_PLOT, TRUE);
    ENA_TB_ITEM(ID_TB_AT_COMMAND, FALSE);
    HID_TB_ITEM(ID_TB_AT_COMMAND, TRUE);
    ENA_TB_ITEM(ID_TB_UE_STATUS, FALSE);
    HID_TB_ITEM(ID_TB_UE_STATUS, TRUE);
#endif

#if TEST_MODE
    AfxBeginThread (TestThread, this, THREAD_PRIORITY_NORMAL);
#endif

	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CR2DDlg::UpdateWindowCaption (CString title)
{
    if (0 < title.GetLength ())
    {
        SetWindowText (title + _T(" - ") + m_strCaption);
    }
    else
    {
        SetWindowText (m_strCaption);
    }
}

void CR2DDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CR2DDlg::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CR2DDlg::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}

void CR2DDlg::LoadIni (void)
{
    static const RECT *pWndItemRect[] = 
    {
    #if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
        &m_wndPosReport,
    #endif
        &m_wndPosFind,
        &m_wndPosFilter,
    #if defined(INC_FDP_MASK) // [LV]FDP
        &m_wndPosFdpMask,
    #endif
    #if defined(INC_EXCEL) // [LV]Excel
        &m_wndPosExportData,
    #endif
    #if defined(INC_MEM_DUMP) // [LV]DUMP
        &m_wndPosMemDump,
    #endif
        &m_wndPosProgress,
    #if defined(INC_SAVE_LINE) // [LV]SAVE_LINE
        &m_wndPosSaveLine,
    #endif
    #if defined(INC_TRIGGER) // [LV]TRIGGER
        &m_wndPosTrigger,
        &m_wndPosWaitOk,
    #endif
    #if defined(INC_READ_ELF) // [LV]ELF
        &m_wndPosListViewer,
    #endif
        &m_wndPosGoto,
    #if defined(PSASN1) //ASN.1 For PS
        &m_wndPosAtCommand,
        &m_wndPosUeStatus,
    #endif
    };
    char data[1024], *tok;
    CString iniPath, str;
    UINT32 i, j, k, m;
        
    iniPath = m_appPath + INI_FILENAME;
    if (!PathFileExists(iniPath))
    {
        iniPath = m_appPath + INI_DEFAULT;
    }

    GetPrivateProfileString ("RS232", "Port", "1", data, 256, iniPath); 
    m_port = atoi (data);

    GetPrivateProfileString ("RS232", "Baudrate", "2", data, 256, iniPath); 
    m_speed = atoi (data);   

#if defined(INC_TERMINAL) // [LV]TERMINAL
    GetPrivateProfileString ("RS232", "Term Port", "1", data, 256, iniPath);
    m_termPort = atoi (data);

    GetPrivateProfileString ("RS232", "Term BaudRate", "1", data, 256, iniPath);
    m_termBaudRate = atoi (data);
#endif

    GetPrivateProfileString ("RS232", "Baud List", BAUD_LIST_STRING, data, 1024, iniPath); 
    m_noOfBaud = 0;
    tok = strtok (data, ",");
    while (tok)
    {
        i = atoi (tok);
        if (i)
        {
            m_baudRateList[m_noOfBaud] = i;
            m_noOfBaud++;
        }
        tok = strtok (NULL, ",");
    }    

    GetPrivateProfileString ("TCP SERVER", "IP ADDRESS", "192.168.70.30", data, 256, iniPath); 
    m_tcpSvrIpAddr = data;

    GetPrivateProfileString ("TCP SERVER", "PORT NO", "61234", data, 256, iniPath); 
    m_tcpSvrPortNo = atoi (data);
    
    GetPrivateProfileString ("VIEW", "Autoscroll", "1", data, 256, iniPath); 
    m_bAutoScroll = atoi (data);

#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
    GetPrivateProfileString ("VIEW", "Outdebug", "0 1 0 0", data, 256, iniPath); 
    sscanf (data, "%d %d %d %d", &m_bOutDebug, &m_bOutDebugType[0], &m_bOutDebugType[1], &m_bOutDebugType[2]);
#endif

#if defined(INC_TIME_SYNC) // [LV]TIME_SYNC
    GetPrivateProfileString ("VIEW", "TimeSync", "0", data, 256, iniPath);
    m_bTimeSync = atoi (data);
#endif

#if defined(INC_HEXDEC) // [LV]HEXDEC
    GetPrivateProfileString ("VIEW", "HexDec", "0", data, 256, iniPath);
    m_numViewMode = atoi (data);
#endif

#if defined(INC_LMAC_TS) // [LV]LMAC_TIMESTAMP
    GetPrivateProfileString ("VIEW", "LMAC TimeStamp", "0", data, 256, iniPath);
    m_bLmacTimeStamp = atoi (data);
#endif

#if defined(INC_OFFSET) // [LV]OFFSET
    GetPrivateProfileString ("VIEW", "Offset Scale", "1.0", data, 256, iniPath);
    m_offsetScale = atof (data);
#endif

    GetPrivateProfileString ("VIEW", "THEME", "WHITE", data, 256, iniPath);     
    if (!strcmp (data, "WHITE")) m_theme = THM_WHITE;
    else if (!strcmp (data, "BLACK")) m_theme = THM_BLACK;
    else m_theme = THM_WHITE;

#if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
    GetPrivateProfileString ("VIEW", "VT100 Size", "80,25", data, 256, iniPath);
    tok = strtok (data, ",\n\r");
    if (tok)
    {
        i = atoi (tok);
        tok = strtok (NULL, ",\n\r");
        if (tok)
        {
            j = atoi (tok);
            m_dlgVT100.SetVT100Size (i, j);    
        }
    }
#endif

#if defined(PSASN1) //ASN.1 For PS
    GetPrivateProfileString ("VIEW", "Log-In Prompt", "1", data, 256, iniPath);
    m_showLogin = atoi (data);
#endif

#if defined(INC_FDP_MASK) // [LV]FDP
	GetPrivateProfileString ("FDP", "Mask", "FFFFFFFF", data, 256, iniPath);
	m_fdpMask = StrToHex(data);
    GetPrivateProfileString ("FDP", "User Defined Mask File", "default.udm", data, 128, iniPath);
    m_udmFile = data;
    GetPrivateProfileString ("FDP", "Use User Defined Mask File", "0", data, 128, iniPath);
    m_bUseUdmFile = atoi (data);
	GetPrivateProfileString ("FDP", "User Defined Mask", "FFFFFFFF", data, 256, iniPath);
	m_udFdpMask = StrToHex(data);
#endif
#if defined(INC_FDP_DESC) // [LV]FDP
	GetPrivateProfileString ("FDP", "View Description", "0", data, 256, iniPath);
    m_bViewFdpDesc = atoi (data);
#endif
    GetPrivateProfileString ("FDP", "Save As Hex", "0", data, 256, iniPath);
    m_numSaveAsHex = atoi (data);

    GetPrivateProfileString ("MDP", "Debug Level", "4", data, 256, iniPath);     
	m_mdpDbgLevel = atoi (data);

#if defined(INC_GRAPH) // [LV]GRAPH
    GetPrivateProfileString ("GRAPH", "FDP Symbol", "GRAPH", data, 256, iniPath);     
    m_grpFdpSymbol = data;

    GetPrivateProfileString ("GRAPH", "Y Max", "100", data, 256, iniPath);
    m_grpYMax = (float)atof (data); // warning C4244: '=': conversion from 'double' to 'float', possible loss of data
    
    GetPrivateProfileString ("GRAPH", "Y Min", "0", data, 256, iniPath);
    m_grpYMin = (float)atof (data); // warning C4244: '=': conversion from 'double' to 'float', possible loss of data

    GetPrivateProfileString ("GRAPH", "Multiply", "1,1,1,1", m_grpMul, 128, iniPath);     

    GetPrivateProfileString ("GRAPH", "Divider", "1,1,1,1", m_grpDiv, 128, iniPath);     

    GetPrivateProfileString ("GRAPH", "Grid", "1", data, 256, iniPath);         
    m_grpGrid= atoi (data); 
    
    GetPrivateProfileString ("GRAPH", "X Interval", "1", data, 256, iniPath);         
    m_xInterval = atoi (data);    
    if (m_xInterval == 0 || m_xInterval > 10)
    {
        m_xInterval = 1;
    }

    GetPrivateProfileString ("GRAPH", "LPF", "1,1,1,1", m_grpLPF, 128, iniPath);             
#endif

#if defined(INC_PLOT) || defined(PSASN1) // [LV]PLOT //ASN.1 For PS
    GetPrivateProfileString ("PLOT", "X Axis", "LINE", data, 256, iniPath);
    if (!_strnicmp(data, "LINE", strlen("LINE"))) m_plotXType = X_BY_LINE_NUMBER;
    else if (!_strnicmp(data, "TIME", strlen("TIME"))) m_plotXType = X_BY_TIME_OFFSET;
    else m_plotXType = X_BY_LINE_NUMBER;
#endif

#if defined(INC_MEM_DUMP) // [LV]DUMP
    GetPrivateProfileString ("MEM DUMP", "Bits", "2", data, 128, iniPath);
    m_memBits = atoi (data);
    
    GetPrivateProfileString ("MEM DUMP", "Start Address", "840B0120", data, 128, iniPath);
    m_memStAddr = StrToHex (data);
    
    GetPrivateProfileString ("MEM DUMP", "Size", "128", data, 128, iniPath);    
    m_memSize = atoi (data);
    
    GetPrivateProfileString ("MEM DUMP", "Period", "1", data, 128, iniPath);    
    m_memPeriod = atoi (data);

    for (i = 0; i < 10; i++)
    {
        char temp[32];
        sprintf (temp, "Addr. List%d", i);
        GetPrivateProfileString ("MEM DUMP", temp, "840B0120", data, 128, iniPath);
        m_memAddrList[i] = StrToHex (data);        
    }
    
    GetPrivateProfileString ("MEM DUMP", "Write Address", "840B0120", data, 128, iniPath);    
    m_memWrAddr = StrToHex (data);

    GetPrivateProfileString ("MEM DUMP", "Write Data", "0", data, 128, iniPath);    
    m_memWrData = StrToHex (data);
#endif

    GetPrivateProfileString ("DATA", "High Capacity", "0", data, 128, iniPath);    
    i = atoi (data);
    SET_ITEM (IDC_CHK_HIGH_CAPA, i);       

	GetPrivateProfileString("DATA", "MAX File Size(GB)", "16", data, 128, iniPath);
	m_mdpMsgInfoList.m_maxFileSize = (UINT64)atoi(data) * 1024I64 * 1024I64 * 1024I64;
	m_fdpMsgInfoList.m_maxFileSize = m_mdpMsgInfoList.m_maxFileSize;
#if defined(PSASN1) //ASN.1 For PS
    m_psLogInfoList.m_maxFileSize = m_mdpMsgInfoList.m_maxFileSize;
#endif

    if (i == 0)
    {
#if 0
        GetPrivateProfileString("DATA", "Log Fragment", "0", data, 128, iniPath);
        i = atoi (data);
        m_bLogFragment = i;
        SET_ITEM (IDC_CHK_LOG_FRAGMENT, i);
#endif        
    }
    else
    {
        SET_ITEM_ENA (IDC_CHK_LOG_FRAGMENT, 0);
    }

#if defined(INC_SCRIPT) // [LV]SCRIPT
    GetPrivateProfileString ("SCRIPT", "Editor", "notepad.exe", data, 128, iniPath);
    m_scriptEditor = data;
#endif

#if defined(PSASN1) //ASN.1 For PS
    GetPrivateProfileString ("DEBUG", "BOARD ID", "NANOBEAM", data, 128, iniPath);
#else
    GetPrivateProfileString ("DEBUG", "BOARD ID", "ALPHABEAM", data, 128, iniPath);
#endif
    m_boardId = data;
    if (!strcmp (data, "ALPHABEAM"))
    {
        m_bChkAlphaBeam = TRUE;
    }
    else
    {
        m_bChkAlphaBeam = FALSE;
    }

#if defined(INC_READ_ELF) // [LV]ELF
    GetPrivateProfileString ("DEBUG", "ELF File", "", data, 128, iniPath);
    m_elfFile = data;
#endif
#if defined(INC_MACRO) // [LV]MACRO
    GetPrivateProfileString ("DEBUG", "Macro Output", "1", data, 128, iniPath);
    m_macroOut = atoi (data);
    GetPrivateProfileString ("DEBUG", "Macro File", "", data, 128, iniPath);
    m_macroFile = data;
#endif
#if defined(INC_NVM_ANAL) // [LV]NVM
    GetPrivateProfileString ("DEBUG", "NVM File", "nvm_11n_rw.ini", data, 128, iniPath);            
    m_nvmFile = data;
#endif

    GetPrivateProfileString ("POSITION", "Main", "-1,-1,-1,-1,0", data, 128, iniPath);
    sscanf (data, "%d,%d,%d,%d,%d", &m_wndPosMain.left,&m_wndPosMain.top,&m_wndPosMain.right,&m_wndPosMain.bottom,&m_mdpWndSzMargin);

#if defined(INC_TERMINAL) // [LV]TERMINAL
    GetPrivateProfileString ("POSITION", "Terminal", "-1,-1,-1,-1,0", data, 128, iniPath);
    sscanf (data, "%d,%d,%d,%d,%d", &m_wndPosTerm.left,&m_wndPosTerm.top,&m_wndPosTerm.right,&m_wndPosTerm.bottom,&m_bWndOpenTerm);
#endif

#if defined(INC_NVM_ANAL) // [LV]NVM
    GetPrivateProfileString ("POSITION", "NV Manager", "-1,-1,-1,-1,0", data, 128, iniPath);
    sscanf (data, "%d,%d,%d,%d,%d", &m_wndPosNvm.left,&m_wndPosNvm.top,&m_wndPosNvm.right,&m_wndPosNvm.bottom,&m_bWndOpenNvm);
#endif

#if defined(INC_READ_ELF) // [LV]ELF
    GetPrivateProfileString ("POSITION", "ELF Symbol", "-1,-1,-1,-1,0", data, 128, iniPath);
    sscanf (data, "%d,%d,%d,%d,%d", &m_wndPosElf.left,&m_wndPosElf.top,&m_wndPosElf.right,&m_wndPosElf.bottom,&m_bWndOpenElf);
#endif

    i = 0;
    while (pWndItemName[i])
    {
        GetPrivateProfileString ("POSITION", pWndItemName[i], "-1,-1,-1,-1,0", data, 128, iniPath);
        sscanf (data, "%ld,%ld,%ld,%ld", (long *)&pWndItemRect[i]->left, (long *)&pWndItemRect[i]->top, (long *)&pWndItemRect[i]->right, (long *)&pWndItemRect[i]->bottom);
        i++;
    }

    GetPrivateProfileString ("HISTORY", "TOTAL", "0", data, 128, iniPath);
    m_shellHisSize = atoi (data);
    
    for (i = 0; i < m_shellHisSize; i++)
    {
        str.Format ("HIS%d", i);
        GetPrivateProfileString ("HISTORY", str, "", m_preShellInput[i], SHELL_IN_SIZE, iniPath);
    }

    for (m = 0; m < 2; m++)
    {
        CString str2;
        str2.Format ("FILTER%d", m+1);
        GetPrivateProfileString (str2, "TOTAL", "0", data, 128, iniPath);
        m_dlgFilter.m_filterLineListCnt[m] = atoi (data);
        j = 0;
        k = m_dlgFilter.m_filterLineListCnt[m];
        for (i = 0; i < k && i < MAX_FILTER_LINE_LIST; i++)
        {
            str.Format ("FILT_%d", i);
            GetPrivateProfileString (str2, str, "", m_dlgFilter.m_filterLineList[m][j], FILTER_LINE_SIZE, iniPath);
            
            if (m_dlgFilter.m_filterLineList[m][j][0] == 0)
            {
                m_dlgFilter.m_filterLineListCnt[m]--;
            }
            else
            {
                j++;
            }
        }
    }

#if defined(INC_WIRESHARK) // [LV]LMAC_WIRE
    GetPrivateProfileString ("WIRESHARK", "LINKTYPE", "59", data, 128, iniPath);
    m_curLinkType = atoi (data);
#endif

    GetPrivateProfileString ("FILES", "FIRMWARE", "", data, 128, iniPath);
    m_fwFileName = data;

#if defined(INC_SCRIPT) // [LV]SCRIPT
    GetPrivateProfileString ("FILES", "SCRIPT", "", data, 128, iniPath);
    m_scriptFileName = data;
#endif

#if defined(PSASN1) //ASN.1 For PS
    {
        CStringList* pLst;
        char atcmd[2048];
        GetPrivateProfileString("AT COMMAND", "ATCMD_WAKE", "ATW", atcmd, 128, iniPath);
        m_strAtCommandToWake = atcmd;
        GetPrivateProfileString("AT COMMAND", "ATCMD_DELAY", "200", atcmd, 128, iniPath);
        m_xAtCommandDelay_ms = atoi(atcmd);
        for (m = 0; m < MAX_AT_COMMAND_BOX; m++)
        {
            switch (m)
            {
            case 0:
                pLst = &m_dlgAtCommand.m_lstAtCommandList1;
                break;
            case 1:
                pLst = &m_dlgAtCommand.m_lstAtCommandList2;
                break;
            case 2:
                pLst = &m_dlgAtCommand.m_lstAtCommandList3;
                break;
            case 3:
                pLst = &m_dlgAtCommand.m_lstAtCommandList4;
                break;
            case 4:
                pLst = &m_dlgAtCommand.m_lstAtCommandList5;
                break;
            default:
                pLst = NULL;
                break;
            }
            if (NULL == pLst)
            {
                break;
            }
            pLst->RemoveAll();
            for (i = 0; i < MAX_AT_COMMAND_NUM; i++)
            {
                str.Format("ATCMD_%d_%d", m, i);
                GetPrivateProfileString("AT COMMAND", str, "", atcmd, 2048, iniPath);
                if (0 < strlen(atcmd))
                {
                    pLst->AddTail(atcmd);
                }
                else
                {
                    break;
                }
            }
        }
    }
#endif // defined(PSASN1)
}

void CR2DDlg::SaveIni (void)
{    
    static const RECT *pWndItemRect[] = 
    {
    #if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
        &m_wndPosReport,
    #endif
        &m_wndPosFind,
        &m_wndPosFilter,
    #if defined(INC_FDP_MASK) // [LV]FDP
        &m_wndPosFdpMask,
    #endif
    #if defined(INC_EXCEL) // [LV]Excel
        &m_wndPosExportData,
    #endif
    #if defined(INC_MEM_DUMP) // [LV]DUMP
        &m_wndPosMemDump,
    #endif
        &m_wndPosProgress,
    #if defined(INC_SAVE_LINE) // [LV]SAVE_LINE
        &m_wndPosSaveLine,
    #endif
    #if defined(INC_TRIGGER) // [LV]TRIGGER
        &m_wndPosTrigger,
        &m_wndPosWaitOk,
    #endif
    #if defined(INC_READ_ELF) // [LV]ELF
        &m_wndPosListViewer,
    #endif
        &m_wndPosGoto,
    #if defined(PSASN1) //ASN.1 For PS
        &m_wndPosAtCommand,
        &m_wndPosUeStatus,
    #endif
    };
    CString iniPath;
    CString str, temp;
    UINT32  i, m;
            
    iniPath = m_appPath + INI_FILENAME;

    UpdateData (FALSE);

    if (m_cboPort.GetCurSel () >= 0)
    {
        m_cboPort.GetLBText (m_cboPort.GetCurSel (), str);
        m_port = atoi (str);
        str.Format ("%d", m_port);
        WritePrivateProfileString ("RS232", "Port", str, iniPath); 

#if defined(INC_TERMINAL) // [LV]TERMINAL
        m_cboTermPort.GetLBText (m_cboTermPort.GetCurSel (), str);
        m_termPort = atoi (str);
        str.Format ("%d", m_termPort);
        WritePrivateProfileString ("RS232", "Term Port", str, iniPath); 
#endif
    }

    m_speed = m_cboSpeed.GetCurSel ();
    str.Format ("%d", m_speed);
    WritePrivateProfileString ("RS232", "Baudrate", str,iniPath);          

#if defined(INC_TERMINAL) // [LV]TERMINAL
    str.Format ("%d", m_termBaudRate);
    WritePrivateProfileString ("RS232", "Term BaudRate", str, iniPath);
#endif

    str = "";
    for (i = 0; i < m_noOfBaud; i++)
    {
        temp.Format ("%d,", m_baudRateList[i]);
        str += temp;
    }
    WritePrivateProfileString ("RS232", "Baud List", str, iniPath);     

    WritePrivateProfileString ("TCP SERVER", "IP ADDRESS", m_tcpSvrIpAddr, iniPath); 

    str.Format ("%d", m_tcpSvrPortNo);
    WritePrivateProfileString ("TCP SERVER", "PORT NO", str, iniPath); 

    str.Format ("%d", m_bAutoScroll);
    WritePrivateProfileString ("VIEW", "Autoscroll", str,iniPath); 

#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
    str.Format ("%d %d %d %d", m_bOutDebug, m_bOutDebugType[0], m_bOutDebugType[1], m_bOutDebugType[2]);
    WritePrivateProfileString ("VIEW", "Outdebug", str,iniPath);
#endif

#if defined(INC_TIME_SYNC) // [LV]TIME_SYNC
    str.Format ("%d", m_bTimeSync);
    WritePrivateProfileString ("VIEW", "TimeSync", str, iniPath);
#endif

#if defined(INC_HEXDEC) // [LV]HEXDEC
    str.Format ("%d", m_numViewMode);
    WritePrivateProfileString ("VIEW", "HexDec", str,iniPath);
#endif

#if defined(INC_LMAC_TS) // [LV]LMAC_TIMESTAMP
    str.Format ("%d", m_bLmacTimeStamp);
    WritePrivateProfileString ("VIEW", "LMAC TimeStamp", str, iniPath);
#endif

#if defined(INC_OFFSET) // [LV]OFFSET
    str.Format ("%f", m_offsetScale);
    WritePrivateProfileString ("VIEW", "Offset Scale", str, iniPath);
#endif

    str = (m_theme == THM_WHITE) ? "WHITE" : "BLACK";
    WritePrivateProfileString ("VIEW", "THEME", str, iniPath);    

#if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
    m_dlgVT100.GetVT100Size (&i, &m);
    str.Format ("%d,%d", i, m);
    WritePrivateProfileString ("VIEW", "VT100 Size", str, iniPath);
#endif

#if defined(PSASN1) //ASN.1 For PS
    str.Format ("%d", m_showLogin);
    WritePrivateProfileString ("VIEW", "Log-In Prompt", str, iniPath);
#endif

#if defined(INC_FDP_MASK) // [LV]FDP
	str.Format ("%08X", m_fdpMask);
	WritePrivateProfileString ("FDP", "Mask", str,iniPath);
    WritePrivateProfileString ("FDP", "User Defined Mask File", m_udmFile, iniPath);
    str.Format ("%d", m_bUseUdmFile);
    WritePrivateProfileString ("FDP", "Use User Defined Mask File", str, iniPath);
    str.Format ("%08X", m_udFdpMask);
	WritePrivateProfileString ("FDP", "User Defined Mask", str, iniPath);
#endif
#if defined(INC_FDP_DESC) // [LV]FDP
    str.Format ("%d", m_bViewFdpDesc);
	WritePrivateProfileString ("FDP", "View Description", str, iniPath);
#endif
    str.Format ("%d", m_numSaveAsHex);
    WritePrivateProfileString ("FDP", "Save As Hex", str, iniPath);

	str.Format ("%d", m_mdpDbgLevel);
    WritePrivateProfileString ("MDP", "Debug Level", str, iniPath); 

#if defined(INC_GRAPH) // [LV]GRAPH
    str.Format ("%s", m_grpFdpSymbol);
    WritePrivateProfileString ("GRAPH", "FDP Symbol", str, iniPath);     

    str.Format ("%.3f", m_grpYMax);
    WritePrivateProfileString ("GRAPH", "Y Max", str, iniPath);     

    str.Format ("%.3f", m_grpYMin);
    WritePrivateProfileString ("GRAPH", "Y Min", str, iniPath);     

    WritePrivateProfileString ("GRAPH", "Multiply", m_grpMul, iniPath);     

    WritePrivateProfileString ("GRAPH", "Divider", m_grpDiv, iniPath);     

    str.Format ("%d", m_grpGrid);
    WritePrivateProfileString ("GRAPH", "Grid", str, iniPath);     

    if (m_xInterval == 0 || m_xInterval > 10)
    {
        m_xInterval = 1;
    }
    str.Format ("%d", m_xInterval);
    WritePrivateProfileString ("GRAPH", "X Interval", str, iniPath);              

    WritePrivateProfileString ("GRAPH", "LPF", m_grpLPF, iniPath);                 
#endif

#if defined(INC_PLOT) || defined(PSASN1) // [LV]PLOT //ASN.1 For PS
    switch (m_plotXType)
    {
        default:
        case X_BY_LINE_NUMBER:  str = "LINE";   break;
        case X_BY_TIME_OFFSET:  str = "TIME";   break;
    }
    WritePrivateProfileString ("PLOT", "X Axis", str, iniPath);
#endif

#if defined(INC_MEM_DUMP) // [LV]DUMP
    str.Format ("%d", m_memBits);
    WritePrivateProfileString ("MEM DUMP", "Bits", str, iniPath);

    str.Format ("%X", m_memStAddr);
    WritePrivateProfileString ("MEM DUMP", "Start Address", str, iniPath);

    str.Format ("%d", m_memSize);
    WritePrivateProfileString ("MEM DUMP", "Size",  str, iniPath);    

    str.Format ("%d", m_memPeriod);
    WritePrivateProfileString ("MEM DUMP", "Period", str, iniPath);    

    for (i = 0; i < 10; i++)
    {
        char temp[32];
        sprintf (temp, "Addr. List%d", i);
        str.Format ("%X", m_memAddrList[i]);
        WritePrivateProfileString ("MEM DUMP", temp, str, iniPath);
    }

    str.Format ("%X", m_memWrAddr);
    WritePrivateProfileString ("MEM DUMP", "Write Address", str, iniPath);    

    str.Format ("%X", m_memWrData);
    WritePrivateProfileString ("MEM DUMP", "Write Data", str, iniPath);    

    str.Format ("%d", m_memWrData);
    WritePrivateProfileString ("MEM DUMP", "Write Data", str, iniPath);    
#endif

    i = GET_ITEM (IDC_CHK_HIGH_CAPA);
    str.Format ("%d", i);
    WritePrivateProfileString ("DATA", "High Capacity", str, iniPath);            

	str.Format("%d", m_mdpMsgInfoList.m_maxFileSize / (1024I64 * 1024I64 * 1024I64));
	WritePrivateProfileString("DATA", "MAX File Size(GB)", str, iniPath);    

#if 0
    str.Format ("%d", m_bLogFragment);
    WritePrivateProfileString("DATA", "Log Fragment", str, iniPath);    
#endif

#if defined(INC_SCRIPT) // [LV]SCRIPT
    WritePrivateProfileString ("SCRIPT", "Editor", m_scriptEditor, iniPath);
#endif

    WritePrivateProfileString ("DEBUG", "BOARD ID", m_boardId, iniPath);

#if defined(INC_READ_ELF) // [LV]ELF
    WritePrivateProfileString ("DEBUG", "ELF File", m_elfFile, iniPath);
#endif
#if defined(INC_MACRO) // [LV]MACRO
    str.Format ("%d", m_macroOut);
    WritePrivateProfileString ("DEBUG", "Macro Output", str, iniPath);
    WritePrivateProfileString ("DEBUG", "Macro File", m_macroFile, iniPath);
#endif
#if defined(INC_NVM_ANAL) // [LV]NVM
    WritePrivateProfileString ("DEBUG", "NVM File", m_nvmFile, iniPath);
#endif

    str.Format ("%d,%d,%d,%d,%d", m_wndPosMain.left,m_wndPosMain.top,m_wndPosMain.right,m_wndPosMain.bottom,m_mdpWndSzMargin);
    WritePrivateProfileString ("POSITION", "Main",  str, iniPath);

#if defined(INC_TERMINAL) // [LV]TERMINAL
    str.Format ("%d,%d,%d,%d,%d", m_wndPosTerm.left,m_wndPosTerm.top,m_wndPosTerm.right,m_wndPosTerm.bottom,m_bWndOpenTerm);
    WritePrivateProfileString ("POSITION", "Terminal",  str, iniPath);
#endif

#if defined(INC_NVM_ANAL) // [LV]NVM
    str.Format ("%d,%d,%d,%d,%d", m_wndPosNvm.left,m_wndPosNvm.top,m_wndPosNvm.right,m_wndPosNvm.bottom,m_bWndOpenNvm);
    WritePrivateProfileString ("POSITION", "NV Manager",  str, iniPath);
#endif

#if defined(INC_READ_ELF) // [LV]ELF
    str.Format ("%d,%d,%d,%d,%d", m_wndPosElf.left,m_wndPosElf.top,m_wndPosElf.right,m_wndPosElf.bottom,m_bWndOpenElf);
    WritePrivateProfileString ("POSITION", "ELF Symbol", str, iniPath);
#endif

    i = 0;
    while (pWndItemName[i])
    {
        str.Format ("%d,%d,%d,%d", pWndItemRect[i]->left,pWndItemRect[i]->top,pWndItemRect[i]->right,pWndItemRect[i]->bottom);
        WritePrivateProfileString ("POSITION", pWndItemName[i], str, iniPath);
        i++;
    }

    str.Format ("%d", m_shellHisSize);
    WritePrivateProfileString ("HISTORY", "TOTAL", str, iniPath);

    for (i = 0; i < m_shellHisSize; i++)
    {
        str.Format ("HIS%d", i);
        WritePrivateProfileString ("HISTORY", str, m_preShellInput[i], iniPath);
    }


    for (m = 0; m < 2; m++)
    {
        CString str2;
        str2.Format ("FILTER%d", m+1);
        str.Format ("%d", m_dlgFilter.m_filterLineListCnt[m]);
        WritePrivateProfileString (str2, "TOTAL", str, iniPath);
        
        for (i = 0; i < m_dlgFilter.m_filterLineListCnt[m] && i < MAX_FILTER_LINE_LIST; i++)
        {
            str.Format ("FILT_%d", i);
            WritePrivateProfileString (str2, str, m_dlgFilter.m_filterLineList[m][i], iniPath);
        }
    }

#if defined(INC_WIRESHARK) // [LV]LMAC_WIRE
    str.Format ("%d", m_curLinkType);
    WritePrivateProfileString ("WIRESHARK", "LINKTYPE", str, iniPath);
#endif

    WritePrivateProfileString ("FILES", "FIRMWARE", m_fwFileName, iniPath);
    
#if defined(INC_SCRIPT) // [LV]SCRIPT
    WritePrivateProfileString ("FILES", "SCRIPT",  m_scriptFileName, iniPath);
#endif

#if defined(PSASN1) //ASN.1 For PS
    {
        CStringList* pLst;
        POSITION pos;
        WritePrivateProfileString("AT COMMAND", "ATCMD_WAKE", m_strAtCommandToWake, iniPath);
        str.Format("%d", m_xAtCommandDelay_ms);
        WritePrivateProfileString("AT COMMAND", "ATCMD_DELAY", str, iniPath);
        for (m = 0; m < MAX_AT_COMMAND_BOX; m++)
        {
            switch (m)
            {
            case 0:
                pLst = &m_dlgAtCommand.m_lstAtCommandList1;
                break;
            case 1:
                pLst = &m_dlgAtCommand.m_lstAtCommandList2;
                break;
            case 2:
                pLst = &m_dlgAtCommand.m_lstAtCommandList3;
                break;
            case 3:
                pLst = &m_dlgAtCommand.m_lstAtCommandList4;
                break;
            case 4:
                pLst = &m_dlgAtCommand.m_lstAtCommandList5;
                break;
            default:
                pLst = NULL;
                break;
            }
            if (NULL == pLst)
            {
                break;
            }
            if (0 < pLst->GetCount())
            {
                for (pos = pLst->GetHeadPosition(), i = 0; pos != NULL && i < MAX_AT_COMMAND_NUM; i++)
                {
                    temp = pLst->GetNext(pos);
                    if (0 < temp.GetLength())
                    {
                        str.Format("ATCMD_%d_%d", m, i);
                        WritePrivateProfileString("AT COMMAND", str, temp, iniPath);
                    }
                    else
                    {
                        break;
                    }
                }
            }
        }
    }
#endif // defined(PSASN1)
}

UINT32 CR2DDlg::MultiByte2UTF8 (char *strMultibyte, char *strUtf8)
{
	wchar_t strUnicode[256] = {0,};
    UINT32  len = strlen (strMultibyte), rLen;

    /* Multibyte -->Unicode */
    rLen = MultiByteToWideChar (CP_ACP, 0, strMultibyte, len, NULL, NULL);
    MultiByteToWideChar (CP_ACP, 0, strMultibyte, len, strUnicode, rLen);

    /* unicode --> multibyte */
    len = lstrlenW (strUnicode);
    rLen = WideCharToMultiByte (CP_UTF8, 0, strUnicode, len, NULL, 0, NULL, NULL);
           WideCharToMultiByte (CP_UTF8, 0, strUnicode, len, strUtf8, rLen, NULL, NULL);
    return rLen;
}

void CR2DDlg::SendString (char *str, int len)
{
    UINT8 *buff;
    double preTime, delay;

    buff = (UINT8*)malloc (len+4);
    if (!buff) return;
    
    memcpy (buff, str, len);
    buff[len] = 0x0d;
    buff[len+1] = 0;
    
    if (m_bUTF8)
    {
        UINT8 *utf8 = (UINT8*)malloc ((len+4)*2);
        len = MultiByte2UTF8 ((char*)buff, (char*)utf8);
        m_comm.WriteData (utf8, len);
        free (utf8);
    }
    else
    {    
    	m_comm.WriteData (buff, len+1);
    }
    free (buff);

    delay = (double)len / (double)(m_comm.m_baudrate / 10);
    preTime = GetPrecisionTime ();
    while (GetPrecisionTime() - preTime < delay) Sleep (0);    
}

#if defined(INC_LIST_FDP) // [LV]FDP
void CR2DDlg::FdpOn (void)
{
    #define HELP    "help"
    #define FDP_BON "debug fd bin"
    #define FDP_TON "debug fd txt"

    BOOL binMode;
    binMode = 1;
     	
    if (binMode)
    {        
		SendString (FDP_BON, sizeof(FDP_BON)-1);
    }
    else
    {
        SendString (FDP_TON, sizeof(FDP_TON)-1);
    }	
}
#endif

#if defined(INC_FDP_MASK) // [LV]FDP
void CR2DDlg::SetFdpMask (void)
{
	char buff[128];
	int size;
    
	size = sprintf (buff, "debug fd mask %X", m_bUseUdmFile ? m_udFdpMask : m_fdpMask);
	pMainDlg->SendString(buff, size);	
}
#endif

void CR2DDlg::SetMdpDebugLevel (UINT32 level)
{
	char buff[128];
	int size;

    m_mdpDbgLevel = level;
	size = sprintf (buff, "debug %d", level);
	pMainDlg->SendString(buff, size);	
}

void CR2DDlg::SetLmacTimeStamp (void)
{
	char buff[128];
	int size;
    
	size = sprintf (buff, "debug tsftime %s", m_bLmacTimeStamp ? "on" : "off");
	pMainDlg->SendString(buff, size);	
}

void CR2DDlg::SetControlEnable (BOOL enable)
{
    SET_TB_ITEM (ID_TB_OPEN,        !enable);    
    ENA_TB_ITEM (ID_TB_PORT_SCAN,   enable);
#if defined(INC_SCRIPT) // [LV]SCRIPT
    //ENA_TB_ITEM (ID_TB_SCRIPT,      !enable);
#endif
    ENA_TB_ITEM (ID_TB_SIMUL_CONNECT, enable);    
    ENA_TB_ITEM (ID_TB_TCP_CONNECT, enable);    

    /* always disable */
    SET_ITEM_ENA (IDC_CHK_HIGH_CAPA, FALSE);
}

void CR2DDlg::OnBtnOpen() 
{
    int port;
    char str[64];

    if (m_bConnect)
    {
        return;
    }

    ClearLogIfNotTempFile();

	UpdateData (TRUE);
    
	if (m_comMode != CM_SERIAL || m_comm.m_hComm == INVALID_HANDLE_VALUE)
	{
        BOOL binMode;

        m_bConnect = TRUE;
        
        binMode = 1;
        
		if (binMode)
		{
			m_comm.SetParseMode (PM_BIN);
		}
		else
		{
			m_comm.SetParseMode (PM_TEXT);
		}

        if (m_comMode == CM_SERIAL)
        {

			if (OldPortNumber > 0 && m_bConnCheck)
			{
				int Count = 0;

				for (Count = 0; Count < m_cboPort.GetCount();Count++)
				{
					m_cboPort.GetLBText(Count, str);
					port = atoi(str);

					if (port == OldPortNumber)
					{
						if (!m_comm.PortOpen(OldPortNumber, m_baudRateList[m_cboSpeed.GetCurSel()]))
						{
							m_bConnect = FALSE;
							OldPortNumber = FALSE;

							SET_TB_ITEM(ID_TB_OPEN, FALSE);
							return;
						}
						else
						{
							m_cboPort.SetCurSel(Count);
							goto End;
						}
					}
					else
					{

					}
				}
#if 1
				KillTimer(TIMER_ID_DISP_FILE_SIZE);
				m_comm.StopMonitoring();
				m_comm.PortClose(TRUE);
				SetControlEnable(TRUE);
#else
				m_bConnect = FALSE;
				SET_TB_ITEM(ID_TB_OPEN, FALSE);
#endif
				return;

			}
			else
			{
				m_cboPort.GetLBText(m_cboPort.GetCurSel(), str);
				port = atoi(str);

				if (!m_comm.PortOpen(port, m_baudRateList[m_cboSpeed.GetCurSel()]))
				{
					m_bConnect = FALSE;
					if(!m_bComCheck)
						AfxMessageBox("Port Open Error !!\n");

					if(m_bConnCheck)
						OldPortNumber = FALSE;

					SET_TB_ITEM(ID_TB_OPEN, FALSE);
					return;
				}

				if (m_bConnCheck)
				{
					if (m_bComAutoConnection)
					{
						OldPortNumber = port;
					}
					else
					{
						OldPortNumber = FALSE;
					}
				}else
                {
                    OldPortNumber = FALSE;
                }

			}
        }
        else if (m_comMode == CM_TCP)
        {
			if (m_ipv6)
			{
				char AddrName[NI_MAXHOST];

				char *Server = LPSTR(LPCTSTR(m_tcpSvrIpAddr));;
				int Family = DEFAULT_FAMILY;
				int SocketType = DEFAULT_SOCKTYPE;

				char temp[256];
				sprintf(temp, "%d", m_tcpSvrPortNo);
				char *Port = temp;

#if 0
				WSADATA wsaData;

				int RetVal, AddrLen, AmountToSend;
				unsigned int Iteration, MaxIterations = 1;
				BOOL RunForever = FALSE;
#else
				int RetVal, AddrLen;
#endif

				ADDRINFO Hints, *AddrInfo;

				struct sockaddr_storage Addr;

				memset(&Hints, 0, sizeof(Hints));
				Hints.ai_family = Family;
				Hints.ai_socktype = SocketType;
				RetVal = getaddrinfo(Server, Port, &Hints, &AddrInfo);
				if (RetVal != 0) {
					AfxMessageBox(_T("Cannot resolve address"));
				}

				ConnSocket = socket(AddrInfo->ai_family, AddrInfo->ai_socktype, AddrInfo->ai_protocol);

				if (ConnSocket == INVALID_SOCKET)
				{
					AfxMessageBox(_T("INVALID_SOCKET"));
				}

				if (ConnSocket == INVALID_SOCKET) {
					AfxMessageBox(_T("INVALID_SOCKET"));
				}


				if (connect(ConnSocket, AddrInfo->ai_addr, (int)AddrInfo->ai_addrlen) != SOCKET_ERROR)
				{
					//AfxMessageBox(_T("성공"));
				}

				AddrLen = sizeof(Addr);
				if (getpeername(ConnSocket, (LPSOCKADDR)& Addr, (int *)&AddrLen) == SOCKET_ERROR) {
					AfxMessageBox(_T("실패"));
				}
				else {
					if (getnameinfo((LPSOCKADDR)& Addr, AddrLen, AddrName,
						sizeof(AddrName), NULL, 0, NI_NUMERICHOST) != 0)
						strcpy_s(AddrName, sizeof(AddrName), UNKNOWN_NAME);
				}

				freeaddrinfo(AddrInfo);

				AddrLen = sizeof(Addr);
				if (getsockname(ConnSocket, (LPSOCKADDR)& Addr, &AddrLen) == SOCKET_ERROR) {
					AfxMessageBox(_T("실패"));
				}
				else {
					if (getnameinfo((LPSOCKADDR)& Addr, AddrLen, AddrName,
						sizeof(AddrName), NULL, 0, NI_NUMERICHOST) != 0)
						strcpy_s(AddrName, sizeof(AddrName), UNKNOWN_NAME);

					//AfxMessageBox(_T("성공"));
				}

			}
			else
			{
				m_sockRemote.setOpMode(1);
				m_sockRemote.Create();
				m_sockRemote.Connect (m_tcpSvrIpAddr, m_tcpSvrPortNo);
				//m_sockRemote.Connect("192.168.70.84", 2000);
			}

        }
		
		End:

        if (m_comMode == CM_SERIAL)
        {
            CString strPort;
            strPort.Format ("COM%d", port);
            UpdateWindowCaption (strPort);
        }
        else if (m_comMode == CM_TCP)
        {
            UpdateWindowCaption (m_tcpSvrIpAddr);
        }
        else
        {
            UpdateWindowCaption (_T(""));
        }

		m_comm.StartMonitoring (OM_DM, m_comMode);
#if defined(LIGHTVERSION) && !defined(PSASN1)
		#define HELP    "help"
		SendString (HELP, sizeof(HELP)-1);
#endif

#if defined(INC_LIST_FDP) // [LV]FDP
        if (m_comMode == CM_TCP)
            Sleep(10);
        FdpOn ();
#endif

        if (!strcmp (m_boardId, "ALPHABEAM"))
        {
#if defined(INC_REPORT) // [LV]REPORT
            if (m_comMode == CM_TCP)
                Sleep(10);
            OnChkReportView ();
#endif
#if defined(INC_OS_PROFILE) // [LV]PROFILE
            if (m_comMode == CM_TCP)
                Sleep(10);
            OnChkProfileView ();
#endif
#if defined(INC_FDP_MASK) // [LV]FDP
            if (m_comMode == CM_TCP)
                Sleep(10);
            SetFdpMask ();
#endif
            if (m_comMode == CM_TCP)
                Sleep(10);
            SetMdpDebugLevel (m_mdpDbgLevel);
            if (m_comMode == CM_TCP)
                Sleep(10);
            SetLmacTimeStamp ();
        }

		SetControlEnable (FALSE);

        SetTimer (TIMER_ID_DISP_FILE_SIZE, 1000, NULL);
	}
	else
	{
		AfxMessageBox ("Already Opened");
	}
}

void CR2DDlg::OnBtnClose() 
{
    if (!m_bConnect)
    {
        return;
    }
    
    KillTimer (TIMER_ID_DISP_FILE_SIZE);
	m_comm.StopMonitoring ();
	m_comm.PortClose (TRUE);
	SetControlEnable (TRUE);
    
    m_bConnect = FALSE;

    UpdateWindowCaption (_T(""));
}

void CR2DDlg::ResetModemTimeStamp (char *str, UINT32 val)
{
    if (str)
    {
        m_refModemTimeStamp = StrToHex (str);
    }
    else
    {
        m_refModemTimeStamp = val;
    }
    
    m_winPreTimeStamp = GetPrecisionTime ();
}

UINT32 CR2DDlg::GetModemTimeStamp (void)
{
    return (UINT32)((GetPrecisionTime () - m_winPreTimeStamp) * 1.0e6) + m_refModemTimeStamp;
}

void CR2DDlg::LogFragment (void)
{
    #define FRAG_SIZE   (25*1024*1024)
    UINT64 mdpTotalSize;
    UINT64 fdpTotalSize;
    UINT32 size1;
#if defined(PSASN1) //ASN.1 For PS
    UINT64 psLogSize;
#endif

    if (m_dlgFilter.m_bActive && m_dlgFilter.m_bMdpFilter)
    {
        mdpTotalSize = m_mdpMsgInfoBkList.get_total_size ();
    }
    else
    {
        mdpTotalSize = m_mdpMsgInfoList.get_total_size ();
    }

    if (m_dlgFilter.m_bActive && m_dlgFilter.m_bFdpFilter)
    {
        fdpTotalSize = m_fdpMsgInfoBkList.get_total_size ();
    }
    else
    {
        fdpTotalSize = m_fdpMsgInfoList.get_total_size ();
    }

#if defined(PSASN1) //ASN.1 For PS
    if (CPsLogDlg::ShowAll != m_dlgPsLog.m_filterMode)
    {
        psLogSize = m_psLogInfoBkList.get_total_size ();
    }
    else
    {
        psLogSize = m_psLogInfoList.get_total_size ();
    }
#endif

#if defined(INC_TERMINAL) // [LV]TERMINAL
    size1 = m_dlgTerm.m_termMsgList.size ();
#else
    size1 = 0;
#endif

    if (mdpTotalSize >= FRAG_SIZE ||
        fdpTotalSize >= FRAG_SIZE ||
#if defined(PSASN1) //ASN.1 For PS
        psLogSize >= FRAG_SIZE ||
#endif
        size1 >= FRAG_SIZE)
    {
        CString newFileName, format;

        if (m_saveFileName == "" || m_saveFileName == "*.mdp")
        {
            CString appPath;
            CTime ti = CTime::GetCurrentTime();
            m_logFragCnt = 1;
            
            m_saveFileName.Format ("%salpha_%02d%02d_%02d%02d%02d", 
                m_appPath, ti.GetMonth(), ti.GetDay(), ti.GetHour(), ti.GetMinute(),ti.GetSecond(),
                m_logFragCnt); 
        }

        format.Format ("-%d", m_logFragCnt);

        newFileName = m_saveFileName + format + ".mdp";
        if (m_dlgFilter.m_bActive && m_dlgFilter.m_bMdpFilter)
        {
            m_mdpMsgInfoBkList.save ((char*)(LPCTSTR)newFileName);
        }
        else
        {
            m_mdpMsgInfoList.save ((char*)(LPCTSTR)newFileName);
        }
        m_mdpMsgInfoList.clear ();
        m_mdpMsgInfoBkList.clear ();

        newFileName = m_saveFileName + format + ".fdp";
        if (m_dlgFilter.m_bActive && m_dlgFilter.m_bFdpFilter)
        {
            m_fdpMsgInfoBkList.save ((char*)(LPCTSTR)newFileName);
        }
        else
        {
            m_fdpMsgInfoList.save ((char*)(LPCTSTR)newFileName);
        }
        m_fdpMsgInfoList.clear ();
        m_fdpMsgInfoBkList.clear ();

        m_lstMdp.SetItemCount (0);
        m_lstFdp.SetItemCount (0);

#if defined(PSASN1) //ASN.1 For PS
        if (0 < psLogSize)
        {
            newFileName = m_saveFileName + format + ".psp";
            if (CPsLogDlg::ShowAll != m_dlgPsLog.m_filterMode)
            {
                m_psLogInfoBkList.save ((char*)(LPCTSTR)newFileName);
            }
            else
            {
                m_psLogInfoList.save ((char*)(LPCTSTR)newFileName);
            }

            newFileName = m_saveFileName + format + ".db3";
            if (NULL != m_psLogDataFile)
            {
                m_psLogDataFile->SaveFile ((LPCTSTR)newFileName);
            }

            if (NULL != m_psLogDataFile)
            {
                if (m_psLogInfoList.m_bFileMode)
                {
                    m_psLogDataFile->SetFileMode (m_appPath, "db3", m_psLogInfoList.m_bFileMode);
                }
                else
                {
                    m_psLogDataFile->SetFileMode (_T(":memory:"), "db3", TRUE);
                }
            }
            m_psLogInfoList.clear ();
            m_psLogInfoBkList.clear ();
            m_dlgPsLog.Clear ();
        }
#endif

#if defined(INC_TERMINAL) // [LV]TERMINAL
        if (0 < size1)
        {
            FILE *fp;
            do {
                newFileName = m_saveFileName + format + ".trm";
                fp = fopen ((LPCTSTR)newFileName, "wb");
                if (!fp)
                {
                    AfxMessageBox ("fragment file creation failed");
                    break;
                }
                size1 = m_dlgTerm.m_termMsgList.size ();
                if (0 < size1)
                {
                    fwrite (&size1, 1, 4, fp);
                    fwrite (&m_dlgTerm.m_termMsgList[0], size1, sizeof(TRM_MSG_INFO), fp);
                }
                fclose (fp);
            } while (0);

            m_dlgTerm.m_termMsgList.clear ();
            m_dlgTerm.m_lstTerm.SetItemCount (0);
        }
#endif

        m_logFragCnt++;
    }
}

void CR2DDlg::AddMdpMsg (char *msg)
{	
    MDP_MSG_INFO    mdpMsgInfo;

    ToolPipeSend (msg, strlen (msg));
    
    strncpy (mdpMsgInfo.str, msg, MDP_MSG_SIZE-1);
	mdpMsgInfo.str[MDP_MSG_SIZE-1] = 0;
    SetTime (&mdpMsgInfo.time);

    ResetModemTimeStamp (mdpMsgInfo.str, 0);

#if defined(PSASN1) //ASN.1 For PS
    if (m_showLogin)
    {
        /* Pop-up log-in prompt */
        if (!strcmp(msg, "Username :  "))
        {
            m_doingLogin = 1;
            m_dlgLogin.ShowUsernameAndPassword();
        }
        else if (!strcmp(msg, "Password :  "))
        {
            if (0 < m_doingLogin)
            {
                m_dlgLogin.SendPassword();
            }
            else
            {
                m_dlgLogin.ShowPasswordOnly();
            }
            m_doingLogin = 2;
        }
        else
        {
            if (0 < m_doingLogin)
            {
                m_doingLogin++;
                if (4 < m_doingLogin)
                {
                    m_dlgLogin.ClearData();
                    m_dlgLogin.ShowWindow(FALSE);
                    m_doingLogin = 0;
                }
            }
        }
    }
#endif // defined(PSASN1)

    EnterCriticalSection (&m_csFilter);

    if (m_bLogFragment)
    {
        LogFragment ();
    }

	if (m_dlgFilter.m_bActive && m_dlgFilter.m_bMdpFilter)
	{
        m_mdpMsgInfoBkList.push_back (&mdpMsgInfo); 
        
		if (!CheckFilter (mdpMsgInfo.str))
		{
            LeaveCriticalSection (&m_csFilter);
			return;
		}
	}

    if (m_dlgFilter.m_bMdpFilter && m_dlgFilter.m_bRunThread)
    {
        LeaveCriticalSection (&m_csFilter);
        return;
    }

    if (!m_dlgFilter.m_bActive || !m_dlgFilter.m_bMdpFilter || !m_dlgFilter.m_bIndexMemory)
    {
        m_mdpMsgInfoList.push_back (&mdpMsgInfo);
    }
    else
    {
        UINT32 x = m_mdpMsgInfoBkList.size () - 1;
        m_mdpMsgInfoList.push_back (&x);
    }

#if defined(INC_TRIGGER) // [LV]TRIGGER
    if (m_dlgTrigger.m_bActive && m_dlgTrigger.m_bMdpFilter)
    {
        if (CheckTrigger (mdpMsgInfo.str))
        {
            m_dlgTrigger.m_bActive = FALSE;            
            m_bAutoScroll = FALSE;
            
            ((CButton*)m_dlgTrigger.GetDlgItem (IDC_CHK_TRIGGER_ACTIVE))->SetCheck (FALSE);
            m_dlgTrigger.TriggerDeavtivate ();
            SET_TB_ITEM (ID_TB_AUTOSCROLL, m_bAutoScroll);

            m_lstMdp.SetItemCount (m_mdpMsgInfoList.size ());
            m_lstMdp.SetItemState (m_mdpMsgInfoList.size ()-1, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);            
            m_lstMdp.EnsureVisible (m_mdpMsgInfoList.size ()-1, TRUE);
        }
    }
#endif

    LeaveCriticalSection (&m_csFilter);

    if (m_bChkAlphaBeam && strstr (msg, "ALPHABEAM"))
    {
#if defined(INC_LIST_FDP) // [LV]FDP
		if(m_comMode == CM_TCP)
			Sleep(10);
		FdpOn ();
#endif
#if defined(INC_REPORT) // [LV]REPORT
		if (m_comMode == CM_TCP)
			Sleep(10);
		OnChkReportView ();
#endif
#if defined(INC_OS_PROFILE) // [LV]PROFILE
		if (m_comMode == CM_TCP)
			Sleep(10);
		OnChkProfileView ();
#endif
#if defined(INC_FDP_MASK) // [LV]FDP
		if (m_comMode == CM_TCP)
			Sleep(10);
		SetFdpMask ();
#endif
		if (m_comMode == CM_TCP)
			Sleep(10);
		SetMdpDebugLevel (m_mdpDbgLevel);
//#if true // ndef LIGHTVERSION
		if (m_comMode == CM_TCP)
			Sleep(10);
		SetLmacTimeStamp ();
//#endif
    }
}

void CR2DDlg::SetTime (UINT32 *pTime)
{
    CTime ti = CTime::GetCurrentTime();

    TIME_INFO *pI = (TIME_INFO*)pTime;
    
    pI->sec = ti.GetSecond();
    pI->minute = ti.GetMinute ();
    pI->hour = ti.GetHour ();
    pI->day = ti.GetDay ();
    pI->month = ti.GetMonth ();
    pI->year = ti.GetYear() - 2000;
}

BOOL CR2DDlg::SetTimeFromText (char *pLog, UINT32 *pTime)
{
    /* FORMAT
       0         1         2
       012345678901234567890123456789012345678901234567890123456789
       12/19-09:40:50 B7EC1B6F T:[OSR] os timer task started 
    */
    if (pLog[2] == '/' && pLog[5] == '-' && pLog[8] == ':' && pLog[11] == ':')
    {
        CTime ti = CTime::GetCurrentTime();
        TIME_INFO *pI = (TIME_INFO*)pTime;
        int mo,d,h,mi,s;
        
        sscanf (pLog, "%02d/%02d-%02d:%02d:%02d", &mo, &d, &h, &mi, &s);
        pI->month = mo;
        pI->day = d;
        pI->hour = h;
        pI->minute = mi;
        pI->sec = s;
        pI->year = ti.GetYear() - 2000;
        return TRUE;
    }
    else
    {
        SetTime (pTime);
        return FALSE;
    }
}


time_t CR2DDlg::Time2EpochTime (UINT32 time)
{
    struct tm tm;
    TIME_INFO ti;
    ti.data = time;
    tm.tm_sec = ti.sec;
    tm.tm_min = ti.minute;
    tm.tm_hour = ti.hour;
    tm.tm_mday = ti.day;
    tm.tm_mon = ti.month-1;
    tm.tm_year = ti.year + 2000 - 1900;
    return mktime (&tm);
}

void CR2DDlg::AddFdpMsg (char *msg)
{
    FDP_MSG_INFO    fdpMsgInfo;

    strncpy (fdpMsgInfo.str, msg, FDP_MSG_SIZE-2);
    fdpMsgInfo.str[FDP_MSG_SIZE-2] = 0;
    fdpMsgInfo.str[FDP_MSG_SIZE-1] = (m_numViewMode && !m_numSaveAsHex) ? FDP_NUM_DEC : FDP_NUM_HEX;
    SetTime (&fdpMsgInfo.time);

    EnterCriticalSection (&m_csFilter);

    if (m_bLogFragment)
    {
        LogFragment ();
    }

	if (m_dlgFilter.m_bActive && m_dlgFilter.m_bFdpFilter)
	{
        m_fdpMsgInfoBkList.push_back (&fdpMsgInfo); 
        
		if (!CheckFilter (fdpMsgInfo.str))
		{
            LeaveCriticalSection (&m_csFilter);
			return;
		}
	}
    
    if (m_dlgFilter.m_bFdpFilter && m_dlgFilter.m_bRunThread)
    {
        LeaveCriticalSection (&m_csFilter);
        return;
    }

    if (!m_dlgFilter.m_bActive || !m_dlgFilter.m_bFdpFilter || !m_dlgFilter.m_bIndexMemory)
    {
        m_fdpMsgInfoList.push_back (&fdpMsgInfo);
    }
    else
    {
        UINT32 x = m_fdpMsgInfoBkList.size () - 1;
        m_fdpMsgInfoList.push_back (&x);
    }

#if defined(INC_TRIGGER) // [LV]TRIGGER
    if (m_dlgTrigger.m_bActive && m_dlgTrigger.m_bFdpFilter)
    {
        if (CheckTrigger (fdpMsgInfo.str))
        {
            m_dlgTrigger.m_bActive = FALSE;            
            m_bAutoScroll = FALSE;

            ((CButton*)m_dlgTrigger.GetDlgItem (IDC_CHK_TRIGGER_ACTIVE))->SetCheck (FALSE);
            m_dlgTrigger.TriggerDeavtivate ();
            SET_TB_ITEM (ID_TB_AUTOSCROLL, m_bAutoScroll);
            
            m_lstFdp.SetItemCount (m_fdpMsgInfoList.size ());
            m_lstFdp.SetItemState (m_fdpMsgInfoList.size ()-1, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            m_lstFdp.EnsureVisible (m_fdpMsgInfoList.size ()-1, TRUE);
        }
    }
#endif

#if defined(INC_GRAPH) // [LV]GRAPH
    if (m_dlgGraphList.size ())
    {
        UINT32 i;
        for (i = 0; i < m_dlgGraphList.size (); i++)
        {
            if (m_dlgGraphList[i]->m_bRealtime)
            {
                m_dlgGraphList[i]->CheckAndDraw (&fdpMsgInfo);
            }
        }
    }
#endif

    LeaveCriticalSection (&m_csFilter);
}

void CR2DDlg::ConvFdpString (char *str)
{
    char *endPtr;
    uint32_t textLen;
    uint16_t charPos;
    uint8_t paraIdx;
    uint8_t paraCnt;
    int32_t paraNum[4];

    if (NULL == str)
    {
        return;
    }

    switch (str[FDP_MSG_SIZE - 1])
    {
    case FDP_NUM_DEC:
        if (!m_numViewMode)
        {
            textLen = strlen (str);
            charPos = 8 + 1 + 8;
            if (textLen <= charPos)
            {
                break;
            }

            paraCnt = 0;
            for (paraIdx = 0; paraIdx < 4; paraIdx++)
            {
                if (' ' == str[charPos])
                {
                    paraNum[paraIdx] = strtol (&str[charPos + 1], &endPtr, 10);
                    if (&str[charPos + 1] != endPtr)
                    {
                        paraCnt++;
                    }
                    else
                    {
                        break;
                    }
                }
                else
                {
                    break;
                }
                charPos += 1 + 10;
                if ('0' <= str[charPos] && str[charPos] <= '9')
                {
                    charPos++;
                }
                if (textLen <= charPos)
                {
                    break;
                }
            }

            if (0 == paraCnt)
            {
                break;
            }

            charPos = 8 + 1 + 8;
            for (paraIdx = 0; paraIdx < paraCnt; paraIdx++)
            {
                if (charPos + 1 + 8 < FDP_MSG_SIZE - 1)
                {
                    snprintf (&str[charPos], FDP_MSG_SIZE - 2 - charPos, " %08X", paraNum[paraIdx]);
                    charPos += 1 + 8;
                }
                else
                {
                    break;
                }
            }
            str[charPos] = '\0';
        }
        break;

    case FDP_NUM_HEX:
        if (m_numViewMode)
        {
            textLen = strlen (str);
            charPos = 8 + 1 + 8;
            if (textLen <= charPos)
            {
                break;
            }

            paraCnt = 0;
            for (paraIdx = 0; paraIdx < 4; paraIdx++)
            {
                if (' ' == str[charPos])
                {
                    paraNum[paraIdx] = (int32_t) strtoul (&str[charPos + 1], &endPtr, 16);
                    if (&str[charPos + 1] != endPtr)
                    {
                        paraCnt++;
                    }
                    else
                    {
                        break;
                    }
                }
                else
                {
                    break;
                }
                charPos += 1 + 8;
                if (textLen <= charPos)
                {
                    break;
                }
            }

            if (0 == paraCnt)
            {
                break;
            }

            charPos = 8 + 1 + 8;
            for (paraIdx = 0; paraIdx < paraCnt; paraIdx++)
            {
                if (charPos + 1 + 10 < FDP_MSG_SIZE - 1)
                {
                    snprintf (&str[charPos], FDP_MSG_SIZE - 2 - charPos, " %10d", paraNum[paraIdx]);
                    charPos += 1 + 10;
                }
                else
                {
                    break;
                }
            }
            str[charPos] = '\0';
        }
        break;

    default:
        break;
    }
}

void CR2DDlg::OnGetdispinfoListFdp(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_DISPINFO* pDispInfo = (LV_DISPINFO*)pNMHDR;

    LV_ITEM* pItem= &(pDispInfo)->item;
    
    int itemid = pItem->iItem;
    static FDP_MSG_INFO fdp;

    if (pItem->mask & LVIF_TEXT)
    {
        CString text ="", temp;

        switch (pItem->iSubItem)
        {
        case 0: /* no */
            text.Format ("%d", itemid);
            strcpy (pItem->pszText, (LPCTSTR)text);
            break; 

        case 1: /* time */
            TIME_INFO *pI;
            GetFdpData (&fdp, itemid);
            pI = (TIME_INFO *)&fdp.time;
            sprintf (pItem->pszText, "%02d/%02d-%02d:%02d:%02d", pI->month, pI->day, pI->hour, pI->minute, pI->sec);
            break;
            
        case 2: /* log */
            ConvFdpString (fdp.str);
#if defined(INC_FDP_DESC) // [LV]FDP
            if (m_bViewFdpDesc && m_fdpDic.m_bLoad)
            {                
                //GetFdpData (&fdp, itemid);
                pMainDlg->ChangeFdpSymToDesc (fdp.str, pItem->pszText);
            }
            else
#endif
            {
                strncpy (pItem->pszText, fdp.str, FDP_MSG_SIZE-2);
                pItem->pszText[FDP_MSG_SIZE-2] = 0;
                //GetFdpData (pItem->pszText, itemid);
            }
            break;        
        }
    }

    if( pItem->mask & LVIF_IMAGE) 
    {
        //pItem->iImage = m_canMsgInfoList[itemid].dir;
    }
    
	*pResult = 0;
}

void CR2DDlg::OnGetdispinfoListMdp(NMHDR* pNMHDR, LRESULT* pResult) 
{
	LV_DISPINFO* pDispInfo = (LV_DISPINFO*)pNMHDR;

    LV_ITEM* pItem= &(pDispInfo)->item;
    
    int itemid = pItem->iItem;
    static MDP_MSG_INFO mdp;

    if (pItem->mask & LVIF_TEXT)
    {
        CString text ="", temp;

        switch (pItem->iSubItem)
        {
        case 0: /* no */
            text.Format ("%d", itemid);
            strcpy (pItem->pszText, (LPCTSTR)text);
            break;        

        case 1: /* time */
            TIME_INFO *pI;
            GetMdpData (&mdp, itemid);
            pI = (TIME_INFO*)&mdp.time;
            sprintf (pItem->pszText, "%02d/%02d-%02d:%02d:%02d", pI->month, pI->day, pI->hour, pI->minute, pI->sec);
            break;
            
        case 2: /* log */
            if (itemid < (int)m_mdpMsgInfoList.size ()) // warning C4018: '<': signed/unsigned mismatch
            {
                //GetMdpData (pItem->pszText, itemid);
                strncpy (pItem->pszText, mdp.str, MDP_MSG_SIZE-1);
                pItem->pszText[MDP_MSG_SIZE-1] = 0;
            }
            break;        
        }
    }

    if( pItem->mask & LVIF_IMAGE) 
    {
        //pItem->iImage = m_canMsgInfoList[itemid].dir;
    }

	*pResult = 0;
}

void CR2DDlg::OnChangeEditInput() 
{
    if (!m_bNoShellHistory)
    {
        // Get text
        CEdit *e = (CEdit *)GetDlgItem (IDC_EDIT_INPUT);
        e->GetWindowText (m_shellInput);

        if (m_shellHisSize)
        {
            // Look for shell history
            if (0 < m_shellInput.GetLength ())
            {
                if (NULL == m_lbShellHistory)
                {
                    PopupShellHistory (FALSE);
                }
                LookForShellHistory (m_shellInput);
                ShowOrNotShellHistory ();
            }
            else
            {
                if (NULL != m_lbShellHistory)
                {
                    DismissShellHistory ();
                }
            }
        }
    }
    else
    {
        m_bNoShellHistory = FALSE;
    }
}

void CR2DDlg::OnKillfocusEditInput()
{
    if (NULL != m_lbShellHistory)
    {
        DismissShellHistory ();
    }
}

#if defined(INC_SCRIPT) // [LV]SCRIPT
void CR2DDlg::DispScriptTitle (char *path, char *file)
{
    #define DISP_SIZE   256
    
    char    filePath[DISP_SIZE];
    char    disp[DISP_SIZE];
    char    *ptr = NULL;
    char    *st = NULL;
    FILE    *fp;
    BOOL    chkAlphaBeam;

    sprintf (filePath, "%s\\%s", path, file);

    if (PathIsDirectory(filePath))
    {
        ptr = filePath;
        ptr += sprintf (ptr, "    %-30s", file);
        sprintf (ptr, "%s", " <directory> ");
    }
    else
    {
        memset (disp, ' ', DISP_SIZE);
        disp[DISP_SIZE-1] = 0;

        fp = fopen (filePath, "r");
        if (!fp) return;

        fgets (disp, DISP_SIZE-1, fp);
        fclose (fp);

        ptr = disp;
        while (*ptr)
        {
            if (*ptr == ' ' || *ptr == '\t' || *ptr == '#') ptr++;
            else if (*ptr == '/' && *(ptr+1) == '/') st = (ptr+=2);
            else if (*ptr == '/' && *(ptr+1) == '*') st = (ptr+=2);
            else if (*ptr == '*' && *(ptr+1) == '/') { *ptr++ = 0;*ptr++ = 0; }
            else if (*ptr == '\n' || *ptr == '\r') *ptr++ = 0;
            else ptr++;
        }

        ptr = filePath;
        ptr += sprintf (ptr, "    %-30s", file);
        if (st)
        {
            sprintf (ptr, "%s", st);
        }
    }

    chkAlphaBeam = m_bChkAlphaBeam;
    m_bChkAlphaBeam = FALSE;
    AddMdpMsg (filePath);
    m_bChkAlphaBeam = chkAlphaBeam;
}

void CR2DDlg::ScriptDisplayAllFiles (char *path, CString *fList, UINT32 *size)
{
    WIN32_FIND_DATA fndData;
    HANDLE  h;
    DWORD   err;
    BOOL    bExist = 0;
    char    filePath[256];
    UINT32  i = 0;
    char    scriptPath[256];
    char    *ext;

    if (path && path[0])
    {
        if (128 <= strlen(path))
        {
            return;
        }

        snprintf (filePath, sizeof(filePath), "%sscript\\%s", (LPCTSTR)m_appPath, path);
        {
            char    testPath[256];
            /* check if the path is in the sub-directory of the script path */
            if (0 == GetFullPathName(filePath, sizeof(testPath), testPath, NULL))
            {
                return;
            }
            else
            {
                snprintf (scriptPath, sizeof(scriptPath), "%sscript", (LPCTSTR)m_appPath);
                if (!PathIsPrefix(scriptPath, testPath))
                {
                    return;
                }
            }
        }
    }
    else
    {
        snprintf (filePath, sizeof(filePath), "%sscript", (LPCTSTR)m_appPath);
    }

    if (PathIsDirectory(filePath))
    {
        if (!PathFileExists(filePath))
        {
            return;
        }
        else
        {
            strcat (filePath, "\\*");
        }
    }

    strcpy(scriptPath, filePath);
    PathRemoveFileSpec(scriptPath);

    h = FindFirstFile (filePath, &fndData);

    if (h != INVALID_HANDLE_VALUE)
    {
        bExist = 1;
        SetLastError (0);
        do
        {
            ext = PathFindExtension (fndData.cFileName);
            if (( (FILE_ATTRIBUTE_DIRECTORY & fndData.dwFileAttributes) &&
                    (0 != strcmp (".", (char *)fndData.cFileName) &&
                    0 != strcmp ("..", (char *)fndData.cFileName)) )
                ||
                ( !(FILE_ATTRIBUTE_DIRECTORY & fndData.dwFileAttributes) &&
                    (0 == _stricmp (ext, ".ads") ||
                    0 == _stricmp (ext, ".dse") ||
                    0 == _stricmp (ext, ".dsc")) ))
            {
                if (fList)
                {
                    if (i < *size)
                    {
                        fList[i] = fndData.cFileName;
                        i++;
                    }
                }
                else
                {
                    DispScriptTitle (scriptPath, (char *)fndData.cFileName);
                }
            }
            FindNextFile (h, &fndData);
            err = GetLastError ();
        } 
        while (err != ERROR_NO_MORE_FILES);
    }

    FindClose (h);

    if (!bExist)
    {
        AddMdpMsg ("No files..");
    }

    if (size)
    {
        *size = i;
    }
}

void CR2DDlg::ScriptProc (char *str)
{
    char *param, *cmd;
    BOOL err = TRUE;
    
    AddMdpMsg (str);

    /* remove script string */
    cmd = strtok (str, " "); 

    cmd = strtok (NULL, " ");

    if (cmd && cmd[0])
    {
        param = strtok (NULL, " "); 
        
        if (cmd[0] == 'd')
        {
            ScriptDisplayAllFiles (param, 0, 0);
            err = FALSE;
        }
        else if (cmd[0] == 's')
        {
            m_bScriptRun = FALSE;
            Sleep (500);
            
            if (m_hScrThread)
            {
                DWORD dwExitCode;
                
                GetExitCodeThread (m_hScrThread->m_hThread, &dwExitCode);
                if (dwExitCode == STILL_ACTIVE)
                {
                    TerminateThread (m_hScrThread->m_hThread, dwExitCode);
                    m_interp.freeCode ();
                    m_interp.freeBuffer ();
                    PicocCleanup ();
                }
                m_hScrThread = NULL;
                AddMdpMsg ("Script stop complete");
            }
            else
            {
                AddMdpMsg ("Script is not running..");
            }
            ENA_TB_ITEM (ID_TB_SCRIPT, 1);
            err = FALSE;
        }
        else if (cmd[0] == 'c')
        {
            if (param && param[0])
            {
                m_scriptFileName.Format ("%sscript\\%s", m_appPath, param);
                m_interp.loadAndRun ((char*)(LPCTSTR)m_scriptFileName, 0);
                err = FALSE;
            }
        }
        else if (cmd[0] == 'f')
        {
            if (param && param[0])
            {
                extern void FindFunctionProtoType (char *FuncPartial);
                FindFunctionProtoType (param);
                err = FALSE;
            }
        }
        else if (param && param[0])
        {
            m_scriptFileName.Format ("%sscript\\%s", m_appPath, param);
            
            if (cmd[0] == 'r')
            {
                m_argc = 1;
                
                m_argv[0] = param;
                while ((param = strtok (NULL, " ")) != 0)
                {
                    m_argv[m_argc] = param;
                    m_argc++;
                }
                
                err = FALSE;
                if(m_bScriptRun)
                {
                    AddMdpMsg ("Now, script is running. so your request is canceled");
                }
                else
                {
                    m_bScriptRun = TRUE;
                    m_hScrThread = AfxBeginThread (ScriptThread,this,THREAD_PRIORITY_NORMAL);
                }
            }
            else if (cmd[0] == 'e') 
            {
                ShellExecute (NULL, "open", m_scriptEditor, m_scriptFileName, NULL, SW_SHOW);
                err = FALSE;
            }
        }
    }
    
    if (err)
    {
        AddMdpMsg ("<< AlphaDM Script Command Usage >>");
        AddMdpMsg ("    script [run|stop|edit|dir|check] [script file name]");
        AddMdpMsg ("    script [find] [C function(partial)]");
        AddMdpMsg ("    sc [r|s|e|d|c] [script file name]");
        AddMdpMsg ("    sc [f] [C function(partial)]");
    }
    AddMdpMsg ("OK");
    AddMdpMsg ("ict>>");
}
#endif

void CR2DDlg::ShellXmodem (char *file, int size) 
{
    char    temp[512];
    UINT8   *buff = NULL;
    FILE    *fp;

    file = strtok (file, " \t\n\r"); /* remove "xmodem" */
    file = strtok (NULL, " \t\n\r");

    if (!file || !file[0])
    {
        OnTbFirmware ();
        return;
    }
  
    fp = fopen (file, "rb");
    if (!fp)
    {
        sprintf (temp, "%s file open error !", file);
        AddMdpMsg (temp);
        return;
    }
    
    fseek (fp, 0, SEEK_END);
    size = ftell (fp);
    fseek (fp, 0, SEEK_SET);

    buff = (UINT8*)malloc (size+1024);
    if (!buff)
    {
        AfxMessageBox ("memory allocation failed !!");
        fclose (fp);
        return;
    }
        
    memset (buff, 0x00, size+1024);

    fread (buff, size, 1, fp);
    fclose (fp);

    m_xmodem.StartFirmwareDownload ("flash xmodem", buff, NULL, size, 0);
}

void CR2DDlg::ShellProc (BOOL bMdp, char *cmd, int size)
{
    if (m_bXmodemRun)
    {
        return;
    }
#if defined(INC_SCRIPT) // [LV]SCRIPT
    if (!strncmp (cmd, "sc", 2))
    {
        ScriptProc (cmd);
    }
#else
    if (0)
    {
    }
#endif
    else if (!strncmp (cmd, "xmodem", 6))
    {
        ShellXmodem (cmd, size - 7);
    }    
    else 
    {
        if (!strcmp (cmd, "cls"))
        {
            OnBtnClear ();
        }
        if (bMdp)
        {
            SendString (cmd, size);
        }
        else
        {
#if defined(INC_TERMINAL) // [LV]TERMINAL
            m_commTerm.WriteData ((BYTE*)cmd, size);
#endif
        }
    }
}

void CR2DDlg::KeyInProc (void)
{
    UpdateData (true);

    if (m_shellInput.GetLength())
    {
        try {
            CString tmp = m_shellInput;
            tmp.MakeLower();
        }
        catch (CException* ex)
        {
            (void)ex;
            goto ext;
        }
        if (m_shellHisSize)
        {
            UINT32 i;

            if (m_shellHisSize == 1 && !strcmp (m_shellInput, m_preShellInput[0]))
            {
                goto ext;
            }

            for (i = 0; i < m_shellHisSize; i++)
            {
                if (!strcmp (m_shellInput, m_preShellInput[i]))
                {
                    memmove (m_preShellInput[i], m_preShellInput[i+1], SHELL_IN_SIZE*(m_shellHisSize-i-1));
                    m_shellHisSize--;
                    break;
                }
            }
            memmove (m_preShellInput[1], m_preShellInput[0], SHELL_IN_SIZE * (SHELL_HIS_DEPTH-1));
        }
        if (m_shellHisSize < SHELL_HIS_DEPTH)
        {
            m_shellHisSize++;
        }
        strncpy (m_preShellInput[0], m_shellInput, SHELL_IN_SIZE-1);
        m_preShellInput[0][SHELL_IN_SIZE-1] = '\0';
    }
    
ext:
    m_shellHisPtr = 0;

    m_shellInput.TrimLeft(" \t\n\r");
    m_shellInput.TrimRight(" \t\n\r");

    ShellProc (TRUE, (char*)(LPCTSTR)m_shellInput, m_shellInput.GetLength());

    m_shellInput="";
    
    UpdateData (false);
}

#define MOVE_CURSOR_END() \
{\
    CEdit* e = (CEdit*)GetDlgItem (IDC_EDIT_INPUT);\
    e->SetWindowText (m_shellInput);\
    e->SetFocus();\
    e->SetSel(0,-1);\
    e->SetSel(-1); \
}

BOOL CR2DDlg::DoAltHotKeyHandler (int key)
{
    UINT32 i;
    
    for (i = 0; i < m_hotKeyMax; i++)
    {
        if (m_hotKeyList[i].keyCode == key)
        {     
            SendString (m_hotKeyList[i].shellCmd, strlen(m_hotKeyList[i].shellCmd));
            //m_comm.WriteData ((UINT8*)m_hotKeyList[i].shellCmd, strlen(m_hotKeyList[i].shellCmd));
            //m_comm.WriteBYTE (0x0d);   
            //Sleep (1);
            //DPRINT ("%s\n", m_hotKeyList[i].shellCmd);
            return TRUE;
        }
    }
    
    return FALSE;
}

void CR2DDlg::DisplayLogFileSize (void)
{
    float   size;
    char    buff[32];
    UINT32  idx = 0;
    static const char    *unitStr[] = { "B", "KB", "MB", "GB", "TB" };

    size = (float)((m_mdpMsgInfoList.size () + m_mdpMsgInfoBkList.size ()) * sizeof (MDP_MSG_INFO));
    size += (float)((m_fdpMsgInfoList.size () + m_fdpMsgInfoBkList.size ()) * sizeof (FDP_MSG_INFO));
#if defined(INC_TERMINAL) // [LV]TERMINAL
    size += (float)(m_dlgTerm.m_termMsgList.size ());
#endif
#if defined(PSASN1) //ASN.1 For PS
    size += (float)((m_psLogInfoList.size () + m_psLogInfoBkList.size ()) * sizeof (PSP_MSG_INFO));
#endif

    while (size >= 1000.0)
    {
        idx++;
        size /= 1024;
    }
    sprintf (buff, "%.2f %s", size, unitStr[idx]);
    SET_TEXT (IDC_LB_FILE_SIZE, buff);
}

#if defined(INC_SCRIPT) // [LV]SCRIPT
BOOL CR2DDlg::ScriptCmdCheck (void)
{
    char    str[256];
    char    *tok;
    CString fList[1024];
    UINT32  fNo = 1024;
    UINT32  i;
    UINT32  sz;
    int     curFIdx = -1;
    int     tempIdx = -1;
    CString strCompare;
    CString strPrefix;

    UpdateData (TRUE);
    
    if (m_shellInput.Left(2) != "sc")
    {
        return FALSE;
    }

    if (m_scHdrString == "")
    {
        strcpy (str, (char*)(LPCTSTR)m_shellInput); 
        
        tok = strtok (str, " ");    
        if (!tok || !tok[0]) return FALSE;
        m_scHdrString += tok; m_scHdrString+= " ";
        
        tok = strtok (NULL, " ");   
        if (!tok || !tok[0]) return FALSE;
        
        m_scHdrString += tok;     
        if (tok[0] != 'e' && tok[0] != 'r' && tok[0] !='c' && tok[0] != 'd')
        {
            m_scHdrString = "";
            return FALSE;
        }
        m_scHdrString += " ";
        tok = strtok (NULL, " ");
        if (!tok || !tok[0]) return FALSE;
        
        m_scCmpString = tok;
    }
    if (m_scCmpString != "")
    {
        tempIdx = m_scCmpString.ReverseFind (_T('\\'));
        if (tempIdx < 0)
        {
            strPrefix = _T("");
            ScriptDisplayAllFiles (0, fList, &fNo);
            strCompare = m_scCmpString;
            sz = strCompare.GetLength ();
        }
        else
        {
            strPrefix = m_scCmpString.Left (tempIdx + 1);
            ScriptDisplayAllFiles ((char *) ((LPCTSTR)strPrefix), fList, &fNo);
            strCompare = m_scCmpString.Mid (tempIdx + 1);
            sz = strCompare.GetLength ();
        }
        if (fNo)
        {
            i = 0;
            while (i < fNo)
            {
                if (fList[i].Left (sz) == strCompare)
                {
                    curFIdx++;
                    if (curFIdx > m_preFIdx)
                    {
                        m_shellInput = m_scHdrString + strPrefix + fList[i];
                        m_preFIdx = curFIdx;
                        UpdateData (FALSE);
                        MOVE_CURSOR_END ();
                        return TRUE;
                    }
                }
                i++;
            }
        }
        m_preFIdx = -1;
    }
    return TRUE;
}
#endif

void CR2DDlg::CalcPosShellHistory (int n, CRect &r, CFont **pf)
{
    if (0 < n)
    {
        CDC   *dc;
        CWnd  *e;
        CFont *f;
        CRect r1;
        CSize s1;
        LONG  height;
        LONG  width;
        LONG  margin;

        dc = GetDC();
        e = (CWnd *)GetDlgItem (IDC_EDIT_INPUT);

        f = e->GetFont();
        if (NULL != pf)
        {
            *pf = f;
        }

        e->GetWindowRect (&r1);
        width = r1.right - r1.left - 20; // minus scrollbar

        dc->SelectObject(f);
        s1 = dc->GetTextExtent(_T("Hello, snoopy!"));
        height = (s1.cy + 1) * n;

        e = (CWnd *)GetDlgItem (IDC_CHK_UTF8);
        e->GetWindowRect (&r1);
        margin = r1.right - r1.left;

        m_lstMdp.GetClientRect (&r);
        r.left = r.left + margin;
        r.right = r.left + width;
        r.top = (r.bottom < height) ? 0 : (r.bottom - height);
    }
}

void CR2DDlg::PopupShellHistory (BOOL listAll)
{
    if (0 < m_shellHisSize && NULL == m_lbShellHistory)
    {
        CFont *f;
        CRect r;
        CalcPosShellHistory(m_shellHisSize, r, &f);
        m_lbShellHistory = new CListBox;
        m_lbShellHistory->Create (WS_CHILD | WS_VSCROLL | WS_OVERLAPPED, r, &m_lstMdp, IDC_LBOX_INPUT);
        m_lstMdp.ModifyStyle(0, WS_CLIPCHILDREN); // exclude the child area when drawing
        m_lbShellHistory->SetFont (f);
        if (listAll)
        {
            for (UINT32 i = 0; i < m_shellHisSize; i++)
            {
                m_lbShellHistory->InsertString (0, m_preShellInput[i]);
            }
            if (0 == m_shellHisPtr)
            {
                m_lbShellHistory->SetCurSel (m_shellHisSize - 1);
                m_lbShellHistory->SetCurSel (-1);
            }
            else
            {
                m_lbShellHistory->SetCurSel (m_shellHisSize - m_shellHisPtr);
            }
        }
    }
}

void CR2DDlg::MoveUpShellHistory ()
{
    if (NULL == m_lbShellHistory)
    {
        return;
    }
    if (0 < m_lbShellHistory->GetCount ())
    {
        int min = 0;
        int sel = m_lbShellHistory->GetCurSel ();
        int max = m_lbShellHistory->GetCount () - 1;
        if (sel < 0)
        {
            m_lbShellHistory->SetCurSel (max);
        }
        else if (min < sel)
        {
            m_lbShellHistory->SetCurSel (sel - 1);
        }
        else
        {
            m_lbShellHistory->SetCurSel (min);
        }
    }
}

void CR2DDlg::MoveDownShellHistory ()
{
    if (NULL == m_lbShellHistory)
    {
        return;
    }
    if (0 < m_lbShellHistory->GetCount ())
    {
        int min = 0;
        int sel = m_lbShellHistory->GetCurSel ();
        int max = m_lbShellHistory->GetCount () - 1;
        if (sel < 0)
        {
            m_lbShellHistory->SetCurSel (min);
        }
        else if (sel < max)
        {
            m_lbShellHistory->SetCurSel (sel + 1);
        }
        else
        {
            m_lbShellHistory->SetCurSel (max);
        }
    }
}

void CR2DDlg::LookForShellHistory (CString str)
{
    if (NULL == m_lbShellHistory)
    {
        return;
    }
    if (0 < str.GetLength ())
    {
        // relist matched text
        int s, t;
        CString text;
        int length;
        length = str.GetLength ();
        str.MakeLower ();
        m_lbShellHistory->ResetContent ();
        for (UINT32 i = 0; i < m_shellHisSize; i++)
        {
            text = m_preShellInput[i];
            text.MakeLower ();
#if 0       // find all characters one by one
            for (s = 0, t = -1; s < length; s++)
            {
                t = text.Find (str.Mid (s, 1), t + 1);
                if (t < 0)
                {
                    break;
                }
            }
            if (s == length && str != text)
            {
                m_lbShellHistory->InsertString (0, text);
            }
#else       // find all characters in whole
            (void)s;
            t = text.Find (str);
            if (0 <= t && str != text)
            {
                m_lbShellHistory->InsertString (0, text);
            }
#endif
        }

        if (0 == m_lbShellHistory->GetCount ())
        {
            DismissShellHistory ();
        }
        else
        {
            // resize window per count
            CRect r;
            CalcPosShellHistory (m_lbShellHistory->GetCount (), r, NULL);
            m_lbShellHistory->SetWindowPos (NULL, r.left, r.top, r.Width (), r.Height (), SWP_NOACTIVATE | SWP_NOZORDER);
        }
    }
}

void CR2DDlg::GetCurShellHistory (CString &str)
{
    if (NULL != m_lbShellHistory)
    {
        if (0 < m_lbShellHistory->GetCount ())
        {
            int sel = m_lbShellHistory->GetCurSel ();
            if (0 <= sel)
            {
                m_lbShellHistory->GetText (sel, str);
            }
        }
    }
}

void CR2DDlg::ShowOrNotShellHistory()
{
    if (NULL != m_lbShellHistory)
    {
        if (0 < m_lbShellHistory->GetCount ())
        {
            m_lbShellHistory->ShowWindow(SW_SHOW);
        }
    }
}

void CR2DDlg::DismissShellHistory ()
{
    if (NULL != m_lbShellHistory)
    {
        delete m_lbShellHistory;
        m_lbShellHistory = NULL;
    }
}

BOOL CR2DDlg::PreTranslateMessage(MSG* pMsg) 
{
    BOOL isInputBox = GetFocus() == GetDlgItem (IDC_EDIT_INPUT);

    switch (pMsg->message)
    {
    case WM_KEYDOWN:        
#if defined(INC_SCRIPT) // [LV]SCRIPT
        if (pMsg->wParam != VK_TAB)
        {
            m_scCmpString = "";
            m_scHdrString = "";
            m_preFIdx     = -1;
        }
#endif
        
        if (pMsg->wParam == VK_RETURN)
        {
            if (isInputBox)
            {
                if (NULL != m_lbShellHistory)
                {
                    GetCurShellHistory (m_shellInput);
                    if (0 < m_shellInput.GetLength())
                    {
                        MOVE_CURSOR_END ();
                    }
                    DismissShellHistory ();
                }
                KeyInProc ();
            }
            return FALSE;
        }
        else if (pMsg->wParam == VK_ESCAPE)
        {
            if (isInputBox)
            {
                if (NULL != m_lbShellHistory)
                {
                    DismissShellHistory ();
                }
            }
            return FALSE;
        }
        else if ((pMsg->wParam == VK_UP || pMsg->wParam == VK_DOWN) && GetAsyncKeyState (VK_CONTROL))
        {
            if (isInputBox)
            {
                if (m_shellHisSize)
                {
                    if (NULL == m_lbShellHistory)
                    {
                        PopupShellHistory (TRUE);
                        ShowOrNotShellHistory ();
                    }
                }
                return TRUE;
            }
        }
        else if (pMsg->wParam == VK_UP)
        {
            if (isInputBox)
            {
                if (m_shellHisSize)
                {
                    if (NULL != m_lbShellHistory)
                    {
                        MoveUpShellHistory ();
                    }
                    else
                    {
                        if (m_shellHisPtr < m_shellHisSize)
                        {
                            m_bNoShellHistory = TRUE;
                            m_shellHisPtr++; 
                            m_shellInput = m_preShellInput[m_shellHisPtr-1];
                            MOVE_CURSOR_END ();
                        }
                    }
                }
                return TRUE;
            }
        }
        else if (pMsg->wParam == VK_DOWN)
        {
            if (isInputBox)
            {
                if (m_shellHisSize)
                {
                    if (NULL != m_lbShellHistory)
                    {
                        MoveDownShellHistory ();
                    }
                    else
                    {
                        if (m_shellHisSize && m_shellHisPtr > 1)
                        {
                            m_bNoShellHistory = TRUE;
                            m_shellHisPtr--; 
                            m_shellInput = m_preShellInput[m_shellHisPtr-1];
                            MOVE_CURSOR_END ();
                        }
                    }
                }
                return TRUE;
            }
        }
        else if (pMsg->wParam == VK_TAB)
        {
#if defined(INC_SCRIPT) // [LV]SCRIPT
            if (isInputBox)
            {
                ScriptCmdCheck ();
                return FALSE;
            }
#endif
        }
		else if (pMsg->wParam == VK_F5)
		{
			UINT iButtonID;
			UINT iButtonStyle;
			int  iButtonImage;

			m_bAutoScroll = !m_bAutoScroll;
			if (m_bAutoScroll)
			{
				m_wndToolBar.GetButtonInfo(18, iButtonID, iButtonStyle, iButtonImage);
				iButtonStyle = TBBS_CHECKED; // TBSTATE_ENABLED
				m_wndToolBar.SetButtonInfo(18, iButtonID, iButtonStyle, iButtonImage);
			}
			else
			{
				m_wndToolBar.GetButtonInfo(18, iButtonID, iButtonStyle, iButtonImage);
				iButtonStyle = TBSTATE_ENABLED; // TBSTATE_ENABLED
				m_wndToolBar.SetButtonInfo(18, iButtonID, iButtonStyle, iButtonImage);
			}
			//AfxMessageBox("[Filter] VK_F5");
			//CR2DDlg::OnTbAutoscroll();
			
		}
		else if (pMsg->wParam == VK_F6)
		{

			UpdateData(TRUE);
			extern CR2DDlg *pMainDlg;
			BOOL bActive = GET_ITEM(IDC_CHK_FILTER_ACTIVE) == 1;
			pMainDlg->m_dlgFilter.ActiveConvert();
//			UpdateData(FALSE);
			pMainDlg->m_dlgFilter.OnChkFilterActive();

			return TRUE;
		}
		else if (GetAsyncKeyState (VK_CONTROL))
		{
			if (pMsg->wParam == 'C') /* CTRL_C */
			{
				Copy ();				
			}
			else if (pMsg->wParam == 'F') /* CTRL_F */
			{
				OnBtnFind ();
			}
			else if (pMsg->wParam == 'G') /* CTRL_G */
			{
				OnBtnGoto ();
			}
			else if (pMsg->wParam == 'D') /* CTRL_D */
			{
				OnTbFirmware();
			}
            /* send CTRL+? */
            m_comm.WriteBYTE (pMsg->wParam - 'A' + 1);
            return FALSE;
		}
        break;

    case WM_SYSKEYDOWN:
        if (GetAsyncKeyState (VK_MENU)) /* ALT+? */
        {
            if (DoAltHotKeyHandler (pMsg->wParam))
            {
                return FALSE;
            }
        }
        break;

    case WM_KEYUP:
        if (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_ESCAPE)
        {
            return FALSE;
        }
        break;
    } 
	
	return CDialog::PreTranslateMessage(pMsg);
}

void CR2DDlg::OnTimer(UINT nIDEvent) 
{
    switch (nIDEvent)
    {
    case TIMER_ID_UPDATE:
        if (!m_lstFdp.m_scrollMode && !m_lstMdp.m_scrollMode && m_bAutoScroll)
        {
            static UINT32 preMdpPos = 0, preFdpPos = 0;

            //EnterCriticalSection (&m_csMdpMsgList);
            UINT32 nPos = m_mdpMsgInfoList.size ();
            //LeaveCriticalSection (&m_csMdpMsgList);
        
            if (m_lstMdp.GetItemCount() != nPos)
            {
                m_lstMdp.SetItemCountEx (nPos, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);
            
                if (preMdpPos != nPos)
                {
                    preMdpPos = nPos;
        
                    if (nPos)
                    {
    					ReSizeColume ();
                        m_lstMdp.EnsureVisible (nPos-1, TRUE);					
                    }
                }
            }
            else if (m_mdpMsgInfoList.is_full())
            {
                static UINT32 preStartIdx = 0;

                if (m_mdpMsgInfoList.m_startIdx != preStartIdx)
                {
                    preStartIdx = m_mdpMsgInfoList.m_startIdx;
                    m_lstMdp.SetItemCountEx (nPos, LVSICF_NOSCROLL);
                }
            }

            //EnterCriticalSection (&m_csFdpMsgList);
            nPos = m_fdpMsgInfoList.size ();
            //LeaveCriticalSection (&m_csFdpMsgList);
            
            if (m_lstFdp.GetItemCount() != nPos)
            {
                m_lstFdp.SetItemCountEx (nPos, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);
            
                if (preFdpPos != nPos)
                {
                    preFdpPos = nPos;
        
                    if (nPos)
                    {
    					ReSizeColume ();
                        m_lstFdp.EnsureVisible (nPos-1, TRUE);					
                    }
                }
            }     
            else if (m_fdpMsgInfoList.is_full())
            {
                static UINT32 preStartIdx = 0;
                
                if (m_fdpMsgInfoList.m_startIdx != preStartIdx)
                {                    
                    preStartIdx = m_fdpMsgInfoList.m_startIdx;
                    m_lstFdp.SetItemCountEx (nPos, LVSICF_NOSCROLL);
                }                
            }
        }
        else
        {
            static UINT32 preMdpSize = 0, preFdpSize = 0;
            
            //EnterCriticalSection (&m_csMdpMsgList);
            UINT32 curSize = m_mdpMsgInfoList.size ();
            //LeaveCriticalSection (&m_csMdpMsgList);
                        
            if (m_mdpMsgInfoList.is_full())
            {
                static UINT32 preStartIdx = 0;

                if (m_mdpMsgInfoList.m_startIdx != preStartIdx)
                {
                    preStartIdx = m_mdpMsgInfoList.m_startIdx;
                    m_lstMdp.SetItemCountEx (curSize, LVSICF_NOSCROLL);
                }
                else if (preMdpSize != curSize) /* not to blink */
                {
                    m_lstMdp.SetItemCountEx (curSize, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);
                    preMdpSize = curSize;
                }
            }            
            else if (preMdpSize != curSize) /* not to blink */
            {
                m_lstMdp.SetItemCountEx (curSize, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);
                preMdpSize = curSize;
            }

            //EnterCriticalSection (&m_csFdpMsgList);
            curSize = m_fdpMsgInfoList.size ();
            //LeaveCriticalSection (&m_csFdpMsgList);
                        
            if (m_fdpMsgInfoList.is_full())
            {
                static UINT32 preStartIdx = 0;
                
                if (m_fdpMsgInfoList.m_startIdx != preStartIdx)
                {                    
                    preStartIdx = m_fdpMsgInfoList.m_startIdx;
                    m_lstFdp.SetItemCountEx (curSize, LVSICF_NOSCROLL);
                } 
                else if (preFdpSize != curSize) /* not to blink */
                {
                    m_lstFdp.SetItemCountEx (curSize, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);    
                    preFdpSize = curSize;
                }                    
            }
            else if (preFdpSize != curSize) /* not to blink */
            {
                m_lstFdp.SetItemCountEx (curSize, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);    
                preFdpSize = curSize;
            }
                 
        }
#if defined(PSASN1) //ASN.1 For PS
        if (!m_dlgPsLog.m_lstPsLog.m_scrollMode && m_bAutoScroll)
        {
            static UINT32 prePspPos = 0;
            UINT32 nPos = m_psLogInfoList.size();
            if (m_dlgPsLog.m_lstPsLog.GetItemCount() != nPos)
            {
                m_dlgPsLog.m_lstPsLog.SetItemCountEx(nPos, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);
                if (prePspPos != nPos)
                {
                    prePspPos = nPos;
                    if (nPos)
                    {
                        m_dlgPsLog.ResizeColumn();
                        m_dlgPsLog.m_lstPsLog.EnsureVisible(nPos - 1, TRUE);
                    }
                }
            }
            else if (m_psLogInfoList.is_full())
            {
                static UINT32 preStartIdx = 0;
                if (m_psLogInfoList.m_startIdx != preStartIdx)
                {
                    preStartIdx = m_psLogInfoList.m_startIdx;
                    m_dlgPsLog.m_lstPsLog.SetItemCountEx(nPos, LVSICF_NOSCROLL);
                }
            }
        }
        else
        {
            static UINT32 prePspSize = 0;
            UINT32 curSize = m_psLogInfoList.size();
            if (m_psLogInfoList.is_full())
            {
                static UINT32 preStartIdx = 0;
                if (m_psLogInfoList.m_startIdx != preStartIdx)
                {
                    preStartIdx = m_psLogInfoList.m_startIdx;
                    m_dlgPsLog.m_lstPsLog.SetItemCountEx(curSize, LVSICF_NOSCROLL);
                }
                else if (prePspSize != curSize) /* not to blink */
                {
                    m_dlgPsLog.m_lstPsLog.SetItemCountEx(curSize, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);
                    prePspSize = curSize;
                }
            }
            else if (prePspSize != curSize) /* not to blink */
            {
                m_dlgPsLog.m_lstPsLog.SetItemCountEx(curSize, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);
                prePspSize = curSize;
            }
        }
#endif
        break;

    case TIMER_ID_TIME_SYNC:
        if (m_lstMdp.m_scrollMode)
        {
            GotoTimeStampFDPwithMDPIndex (m_lstMdp.GetTopIndex (), FALSE);
        }
        else if (m_lstFdp.m_scrollMode)
        {
            GotoTimeStampMDPwithFDPIndex (m_lstFdp.GetTopIndex (), FALSE);
        }
        break;

    case TIMER_ID_DISP_FILE_SIZE:
        DisplayLogFileSize ();
        break;
    }
	
	CDialog::OnTimer(nIDEvent);
}

void CR2DDlg::ClearLog()
{
    if (m_dlgFilter.m_bRunThread)
    {
        AfxMessageBox ("Now, busy, please clear later !");
        return;
    }

    m_mdpMsgInfoList.clear ();
    m_fdpMsgInfoList.clear ();
    m_mdpMsgInfoBkList.clear ();
    m_fdpMsgInfoBkList.clear ();
    
    m_lstMdp.SetItemCount (0);
    m_lstFdp.SetItemCount (0);

#if defined(INC_TERMINAL) // [LV]TERMINAL
    m_dlgTerm.m_termMsgList.clear ();
    m_dlgTerm.m_lstTerm.SetItemCount (0);
#endif

#if defined(PSASN1) //ASN.1 For PS
    if (NULL != m_psLogDataFile)
    {
        if (m_psLogInfoList.m_bFileMode)
        {
            m_psLogDataFile->SetFileMode (m_appPath, "db3", m_psLogInfoList.m_bFileMode);
        }
        else
        {
            m_psLogDataFile->SetFileMode (_T(":memory:"), "db3", TRUE);
        }
    }
    m_psLogInfoList.clear ();
    m_psLogInfoBkList.clear ();
    m_dlgPsLog.Clear ();
#endif

    SET_ITEM_ENA(IDC_CHK_HIGH_CAPA, TRUE);

    if (!m_bConnect)
    {
        UpdateWindowCaption (_T(""));
    }
}

void CR2DDlg::ClearLogIfNotTempFile()
{
    int log_append = 0;
    BOOL log_clear = TRUE;

    if ((m_mdpMsgInfoList.m_bFileMode && !m_mdpMsgInfoList.m_bTempFile)
        || (m_mdpMsgInfoBkList.m_bFileMode && !m_mdpMsgInfoBkList.m_bTempFile))
    {
        log_clear = TRUE;

        if (0 == log_append)
        {
            if ((m_mdpMsgInfoList.m_bFileMode && m_mdpMsgInfoList.m_bAppend)
                || (m_mdpMsgInfoBkList.m_bFileMode && m_mdpMsgInfoBkList.m_bAppend))
            {
                log_clear = FALSE;
            }
            else
            {
                log_append = AfxMessageBox("Loaded log, want to append ?", MB_YESNO | MB_ICONQUESTION);
            }
        }

        if (IDYES == log_append)
        {
            log_clear = FALSE;
            if (m_mdpMsgInfoList.m_bFileMode)
            {
                m_mdpMsgInfoList.m_bAppend = TRUE;
            }
            if (m_mdpMsgInfoBkList.m_bFileMode)
            {
                m_mdpMsgInfoBkList.m_bAppend = TRUE;
            }
        }

        if (log_clear)
        {
            m_mdpMsgInfoList.clear ();
            m_mdpMsgInfoBkList.clear ();
            m_lstMdp.SetItemCount (0);

#if defined(INC_TERMINAL) // [LV]TERMINAL
            m_dlgTerm.m_termMsgList.clear ();
            m_dlgTerm.m_lstTerm.SetItemCount (0);
#endif
        }
    }

    if ((m_fdpMsgInfoList.m_bFileMode && !m_fdpMsgInfoList.m_bTempFile)
        || (m_fdpMsgInfoBkList.m_bFileMode && !m_fdpMsgInfoBkList.m_bTempFile))
    {
        log_clear = TRUE;

        if (0 == log_append)
        {
            if ((m_fdpMsgInfoList.m_bFileMode && m_fdpMsgInfoList.m_bAppend)
                || (m_fdpMsgInfoBkList.m_bFileMode && m_fdpMsgInfoBkList.m_bAppend))
            {
                log_clear = FALSE;
            }
            else
            {
                log_append = AfxMessageBox("Loaded log, want to append ?", MB_YESNO | MB_ICONQUESTION);
            }
        }

        if (IDYES == log_append)
        {
            log_clear = FALSE;
            if (m_fdpMsgInfoList.m_bFileMode)
            {
                m_fdpMsgInfoList.m_bAppend = TRUE;
            }
            if (m_fdpMsgInfoBkList.m_bFileMode)
            {
                m_fdpMsgInfoBkList.m_bAppend = TRUE;
            }
        }

        if (log_clear)
        {
            m_fdpMsgInfoList.clear ();
            m_fdpMsgInfoBkList.clear ();
            m_lstFdp.SetItemCount (0);
        }
    }

#if defined(PSASN1) //ASN.1 For PS
    if ((m_psLogInfoList.m_bFileMode && !m_psLogInfoList.m_bTempFile)
        || (m_psLogInfoBkList.m_bFileMode && !m_psLogInfoBkList.m_bTempFile))
    {
        log_clear = TRUE;

        if (0 == log_append)
        {
            if ((m_psLogInfoList.m_bFileMode && m_psLogInfoList.m_bAppend)
                || (m_psLogInfoBkList.m_bFileMode && m_psLogInfoBkList.m_bAppend))
            {
                log_clear = FALSE;
            }
            else
            {
                log_append = AfxMessageBox("Loaded log, want to append ?", MB_YESNO | MB_ICONQUESTION);
            }
        }

        if (IDYES == log_append)
        {
            log_clear = FALSE;
            if (NULL != m_psLogDataFile)
            {
                m_psLogDataFile->SetAppendMode (TRUE);
            }
            if (m_psLogInfoList.m_bFileMode)
            {
                m_psLogInfoList.m_bAppend = TRUE;
            }
            if (m_psLogInfoBkList.m_bFileMode)
            {
                m_psLogInfoBkList.m_bAppend = TRUE;
            }
        }

        if (log_clear)
        {
            if (NULL != m_psLogDataFile)
            {
                if (m_psLogInfoList.m_bFileMode)
                {
                    m_psLogDataFile->SetFileMode (m_appPath, "db3", m_psLogInfoList.m_bFileMode);
                }
                else
                {
                    m_psLogDataFile->SetFileMode (_T(":memory:"), "db3", TRUE);
                }
            }
            m_psLogInfoList.clear ();
            m_psLogInfoBkList.clear ();
            m_dlgPsLog.Clear ();
        }
    }
#endif

    if (log_clear)
    {
        UpdateWindowCaption (_T(""));
    }
}

void CR2DDlg::OnBtnClear() 
{
    if (m_dlgFilter.m_bRunThread)
    {
        AfxMessageBox ("Now, busy, please clear later !");
        return;
    }
    
    if (AfxMessageBox("Do you want to clear ?", MB_YESNO|MB_ICONQUESTION) != IDYES)
    {
        return;
    }
    
    ClearLog ();

#if 0
    /* simulation code for FDP parsing or Serial Terminal */
    if (0) 
    {
        //FILE *fp = fopen ("d:\\teraterm.log", "rb");
        //FILE *fp = fopen ("d:\\teraterm_old.log", "rb");
        FILE *fp = fopen ("d:\\teraterm_test.log", "rb");
        char buff[1024];
        int size;
        
        if (!fp)
        {
            return;
        }

        while (!feof (fp))
        {
            size = fread (buff, 1, 1024, fp);
            if (size == 0)
            {
                break;
            }
            m_comm.DataProc (buff, size);
            //RcvTermString (buff, size);
        }

        fclose (fp);
    }

    if (0)
    {
        #define DATA    "1234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890"\
            "1234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890"\
            "1234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890\r"
            
        RcvTermString (DATA, sizeof(DATA)-1);
    }
#endif
}

void CR2DDlg::GetApplicationDir (CString &str)
{
    TCHAR szPath[_MAX_PATH];
    str ="";

    str = _T("");

    GetModuleFileName (AfxGetInstanceHandle(), szPath, _MAX_PATH);
    str = szPath;

    int nPos = str.ReverseFind('\\');
    if (nPos > 0)
    {
        str = str.Left(nPos+1);
    }
}

void CR2DDlg::LogLoadOldVersion (void)
{
    FILE        *fp;
    UINT32      size1, size2;
    HZIP        hz;
	ZIPENTRY	ze;
	int			numitems;
    int         re; 
    char        hdr[2];
    BOOL        bZ;
    MDP_MSG_INFO mdp;
    FDP_MSG_INFO fdp;

    fp = fopen (m_saveFileName, "rb");
    if (!fp)
    {
        AfxMessageBox ("File open error !\n");
        return;
    }
    fread (hdr, 1, 2, fp);
    bZ = (hdr[0] == 'P' && hdr[1] == 'K');
    fclose (fp);

    if (bZ)
    {
        hz = OpenZip (m_saveFileName, 0);
        
        if (!hz)
        {
            AfxMessageBox ("Compressed file Open failed !!\n");
            return;
        }
    	GetZipItem (hz, -1, &ze); ;

    	numitems = ze.index;

    	for (int zi = 0; zi < numitems; zi++)
    	{ 
    		GetZipItem (hz, zi, &ze);
            re = UnzipItem (hz, zi, ze.name);
    		if (re != 0)
    		{
                CloseZip(hz);
                AfxMessageBox ("Unzip error occurred !!\n");
                return;
    		}
    	}
    	CloseZip(hz);
        
        fp = fopen ("temp.tmp", "rb");
    }
    else
    {
        fp = fopen (m_saveFileName, "rb");
    }
    
    if (!fp)
    {
        AfxMessageBox ("log file open failed");
        return;
    }      
    
    //EnterCriticalSection (&m_csMdpMsgList);
    m_mdpMsgInfoList.clear();    
    m_fdpMsgInfoList.clear();    
    
    fread (&size1, 1, 4, fp);
    fread (&size2, 1, 4, fp); 
    
    //m_mdpMsgInfoList.resize (size1);
    //m_fdpMsgInfoList.resize (size2);

    while (size1)
    {
        fread (&mdp, 1, MDP_MSG_SIZE, fp);
        size1--;
        m_mdpMsgInfoList.push_back (&mdp);        
    }
    while (size2)
    {
        fread (&fdp, 1, FDP_MSG_SIZE, fp);
        size2--;
        m_fdpMsgInfoList.push_back (&fdp);
    }

#if defined(INC_TERMINAL) // [LV]TERMINAL
    if (!feof (fp))
    {
        size1 = 0;
        if (fread (&size1, 1, 4, fp) == 4)
        {
            m_dlgTerm.m_termMsgList.clear ();
            //m_dlgTerm.m_termMsgList.resize (size1);
            
            if (size1)
            {
                TRM_MSG_INFO trm;
                
                //fread (&m_dlgTerm.m_termMsgList[0], size1, TRM_MSG_SIZE, fp);
                
                while (size1)
                {
                    fread (&trm, 1, TRM_MSG_SIZE, fp);
                    size1--;
                    m_dlgTerm.m_termMsgList.push_back (trm);        
                }
                
                if (!m_bTermView)
                {
                    m_bLoadLog = TRUE;
                    OnTbTerminal ();
                }
            }
        }
    }
#endif
    
    fclose (fp);

    if (bZ)
    {
        DeleteFile ("temp.tmp");    
    }
    
    m_lstMdp.SetItemCount (m_mdpMsgInfoList.size ());
    m_lstFdp.SetItemCount (m_fdpMsgInfoList.size ());

	ReSizeColume ();
    //LeaveCriticalSection (&m_csMdpMsgList);

    if (0 < m_mdpMsgInfoList.size () ||
        0 < m_fdpMsgInfoList.size ())
    {
        UpdateWindowCaption (PathFindFileName (m_saveFileName));
    }
}

UINT LogLoadFromTextFileThread (LPVOID lpParam)
{
    pMainDlg->LogLoadFromTextFile ();
    return 0;
}

void CR2DDlg::LogLoadFromTextFile (void)
{
    FILE            *fp;
    char            buff[1024];
    UINT32          i, o;
    MDP_MSG_INFO    mdp;
    UINT64          size, preper=0, per;

    fp = fopen (m_saveFileName, "rb");
    if (!fp)
    {
        AfxMessageBox ("File open error !\n");
        return;
    }

    buff[sizeof(buff)-1] = 0;

    m_mdpMsgInfoList.clear ();
    
    fseek (fp, 0, SEEK_END);
    size = ftell (fp);
    fseek (fp, 0, SEEK_SET);

    m_dlgProgress.ShowWindow (SW_SHOW);
    m_dlgProgress.m_progress.SetPos (0);
    
    while (!feof (fp))
    {
        fgets (buff, sizeof (buff)-1, fp);
        o = i = 0;
        while (buff[i])
        {
            if (buff[i] == 0x0D || buff[i] == 0x0A)
            {
                buff[i] = 0;
                if (SetTimeFromText (&buff[o], &mdp.time))
                {
                    strncpy (mdp.str, &buff[o+15], MDP_MSG_SIZE-1);
                }
                else
                {
                    strncpy (mdp.str, &buff[o], MDP_MSG_SIZE-1);
                }
                mdp.str[MDP_MSG_SIZE-1] = 0; 
                m_mdpMsgInfoList.push_back (&mdp);
                break;
            }
            else if ((i-o) == MDP_MSG_SIZE-2)
            {
                strncpy (mdp.str, &buff[o], MDP_MSG_SIZE-1);
                mdp.str[MDP_MSG_SIZE-1] = 0;   
                SetTime (&mdp.time);                
                m_mdpMsgInfoList.push_back (&mdp);
                o = i + 1;
            }
            i++;
        }
        per = (UINT64)ftell (fp) * (UINT64)100 / size;
        if (preper != per)
        {
            m_dlgProgress.m_progress.SetPos ((int)per); // warning C4244: 'argument': conversion from 'UINT64' to 'int', possible loss of data
            preper = per;
        }
    }
    fclose (fp);
    ResetModemTimeStamp (mdp.str, 0); 
    
    m_lstMdp.SetItemCount (m_mdpMsgInfoList.size ());

    m_dlgProgress.ShowWindow (SW_HIDE);

    if (0 < m_mdpMsgInfoList.size ())
    {
        UpdateWindowCaption (PathFindFileName (m_saveFileName));
    }
}

void CR2DDlg::LogLoadFromRawFile (void)
{
    extern void AllContextReset ();

    FILE    *fp;
    int     i;
    int     size;
    char    buff[1024];
    int     head = -1;
    __int64 filesize;
    BOOL    flag = GET_ITEM (IDC_CHK_HIGH_CAPA);

    fp = fopen (m_saveFileName, "rb");
    if (!fp)
    {
        AfxMessageBox ("File open error !\n");
        return;
    }

    AllContextReset ();

    if (m_dlgFilter.m_bActive && m_dlgFilter.m_bMdpFilter)
    {
        m_mdpMsgInfoList.close ();
        m_mdpMsgInfoBkList.SetFileMode ((LPCTSTR)m_appPath, "mdp", sizeof (MDP_MSG_INFO), flag);
        if (!m_dlgFilter.m_bIndexMemory)
        {
            m_mdpMsgInfoList.reset ("f_mdp", sizeof (MDP_MSG_INFO));
        }
        else
        {
            m_mdpMsgInfoList.SetFileMode ((LPCTSTR)m_appPath, "f_mdp", sizeof (UINT32), FALSE);
        }
    }
    else
    {
        m_mdpMsgInfoList.SetFileMode ((LPCTSTR)m_appPath, "mdp", sizeof (MDP_MSG_INFO), flag);
    }
    m_lstMdp.SetItemCount (0);

    if (m_dlgFilter.m_bActive && m_dlgFilter.m_bFdpFilter)
    {
        m_fdpMsgInfoList.close ();
        m_fdpMsgInfoBkList.SetFileMode ((LPCTSTR)m_appPath, "fdp", sizeof (FDP_MSG_INFO), flag);
        if (!m_dlgFilter.m_bIndexMemory)
        {
            m_fdpMsgInfoList.reset ("f_fdp", sizeof (FDP_MSG_INFO));
        }
        else
        {
            m_fdpMsgInfoList.SetFileMode ((LPCTSTR)m_appPath, "f_fdp", sizeof (UINT32), FALSE);
        }
    }
    else
    {
        m_fdpMsgInfoList.SetFileMode ((LPCTSTR)m_appPath, "fdp", sizeof (FDP_MSG_INFO), flag);
    }
    m_lstFdp.SetItemCount (0);

#if defined(PSASN1) //ASN.1 For PS
    if (CPsLogDlg::ShowAll != m_dlgPsLog.m_filterMode)
    {
        m_psLogInfoList.close ();
        m_psLogInfoBkList.SetFileMode ((LPCTSTR)m_appPath, "psp", sizeof (PSP_MSG_INFO), flag);
        m_psLogInfoList.reset ("f_psp", sizeof (PSP_MSG_INFO));
    }
    else
    {
        m_psLogInfoList.SetFileMode ((LPCTSTR)m_appPath, "psp", sizeof (PSP_MSG_INFO), flag);
    }
    if (NULL != m_psLogDataFile)
    {
        if (flag)
        {
            m_psLogDataFile->SetFileMode ((LPCTSTR)m_appPath, "db3", flag);
        }
        else
        {
            m_psLogDataFile->SetFileMode (_T(":memory:"), "db3", TRUE);
        }
    }
    m_dlgPsLog.Clear ();
#endif

    fseek (fp, 0, SEEK_END);
    filesize = _ftelli64 (fp);
    fseek (fp, 0, SEEK_SET);

    if (1048576 <= filesize)
    {
        m_dlgProgress.ShowWindow (SW_SHOW);
        m_dlgProgress.m_progress.SetPos (0);
    }

    while (!feof (fp))
    {
        size = fread (buff, 1, sizeof (buff), fp);
        if (0 == size)
        {
            break;
        }

        if (head < 0)
        {
            head = 0;
            for (i = 0; i < 128 && i < size; i++)
            {
                if (buff[i] < 0 || !isprint (buff[i]))
                {
                    if (0 < i && '\n' == buff[i])
                    {
                        head = i + 1;
                    }
                    break;
                }
            }
        }

#if defined(PSASN1) //ASN.1 For PS
    #define FIRST_PATTERN_1 "00000000 W:=============="
    #define OFFSET_LENGTH_1 0
    #define PATTERN_SIZE_1  25
    #define FIRST_PATTERN_2 "Wakeup_Info : Drx_ExtWake"
    #define OFFSET_LENGTH_2 11
    #define PATTERN_SIZE_2  25
        for (i = head; i < size; i++)
        {
            if (((i + OFFSET_LENGTH_1 + PATTERN_SIZE_1) < size)
                && (0 == memcmp (&buff[i + OFFSET_LENGTH_1], FIRST_PATTERN_1, PATTERN_SIZE_1)))
            {
                m_comm.DataProc (&buff[head], i - head);
                AllContextReset ();
                head = i;
            }
            else if (((i + OFFSET_LENGTH_2 + PATTERN_SIZE_2) < size)
                && (0 == memcmp (&buff[i + OFFSET_LENGTH_2], FIRST_PATTERN_2, PATTERN_SIZE_2)))
            {
                m_comm.DataProc (&buff[head], i - head);
                AllContextReset ();
                head = i;
            }
        }
#endif

        m_comm.DataProc (&buff[head], size - head);
        head = 0;

        if (1048576 <= filesize)
        {
            m_dlgProgress.m_progress.SetPos ((int)(_ftelli64 (fp) * 100 / filesize));
        }
    }

    fclose (fp);

    m_dlgProgress.ShowWindow (SW_HIDE);

    if (0 < m_mdpMsgInfoList.size () ||
#if defined(PSASN1) //ASN.1 For PS
        0 < m_psLogInfoList.size () ||
#endif
        0 < m_fdpMsgInfoList.size ())
    {
        if (0 < m_mdpMsgInfoList.size () || 0 < m_fdpMsgInfoList.size ())
        {
            m_lstMdp.SetItemCount (m_mdpMsgInfoList.size ());
            m_lstFdp.SetItemCount (m_fdpMsgInfoList.size ());
            ReSizeColume ();
        }
#if defined(PSASN1) //ASN.1 For PS
        if (0 < m_psLogInfoList.size ())
        {
            m_dlgPsLog.m_lstPsLog.SetItemCount (m_psLogInfoList.size ());
            m_dlgPsLog.ResizeColumn ();
        }
#endif
        UpdateWindowCaption (PathFindFileName (m_saveFileName));
    }
}

void CR2DDlg::LogLoad(BOOL bViewDiag)
{
    int         pos;
#if defined(PSASN1) //ASN.1 For PS
    char        szFilter[] = "AlphaDM Log file (*.mdp;*.fdp;*.psp;*.adl;*.txt;*.log;*.doc;*.db3;*.raw)|*.mdp;*.fdp;*.psp;*.adl;*.txt;*.log;*.doc;*.db3;*.raw||";
#else
    char        szFilter[] = "AlphaDM Log file (*.mdp;*.adl;*.txt;*.log;*.doc;*.raw)|*.mdp;*.adl;*.txt;*.log;*.doc;*.raw||";
#endif
    CString     path;

    if (m_bConnect)
    {
        if (AfxMessageBox("Port open, want to close port and load log ?", MB_YESNO | MB_ICONQUESTION) != IDYES)
        {
            return;
        }
        OnBtnClose();
    }

    SET_ITEM_ENA(IDC_CHK_HIGH_CAPA, FALSE);

    if (bViewDiag)
    {
        if (m_saveFileName == "")
        {
            CTime ti = CTime::GetCurrentTime();
            m_saveFileName = "";//"*.mdp;*.adl";
        }

        CFileDialog fileDlg(TRUE, "mdp", m_saveFileName, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, szFilter, this);

        if (IDOK == fileDlg.DoModal())
        {
            m_saveFileName = fileDlg.GetPathName();
        }
        else
        {
            return;
        }
    }

    if (m_saveFileName.Find(".adl") > 0)
    {
        LogLoadOldVersion();
        return;
    }
    if (m_saveFileName.Find(".txt") >= 0 ||
        m_saveFileName.Find(".doc") >= 0 ||
        m_saveFileName.Find(".log") >= 0)
    {
        AfxBeginThread(LogLoadFromTextFileThread, this, THREAD_PRIORITY_NORMAL);
        return;
    }
    if (m_saveFileName.Find(".raw") >= 0)
    {
        LogLoadFromRawFile();
        return;
    }

    /* remove extension */
    pos = m_saveFileName.ReverseFind('.');

    if (pos > 0)
    {
        m_saveFileName = m_saveFileName.Left(pos);
    }

#if defined(INC_TERMINAL) // [LV]TERMINAL
    {
        FILE        *fp;
        UINT32      size1;

        fp = fopen(m_saveFileName + ".trm", "rb");

        if (fp)
        {
            size1 = 0;
            if (fread(&size1, 1, 4, fp) == 4)
            {
                m_dlgTerm.m_termMsgList.resize(size1);

                if (size1)
                {
                    fread(&m_dlgTerm.m_termMsgList[0], size1, sizeof(TRM_MSG_INFO), fp);
                    if (!m_bTermView)
                    {
                        m_bLoadLog = TRUE;
                        OnTbTerminal();
                    }
                }
            }
            fclose(fp);
        }
    }
#endif

    path = m_saveFileName + ".mdp";
    if (m_dlgFilter.m_bActive && m_dlgFilter.m_bMdpFilter)
    {
        UINT32 i;
        MDP_MSG_INFO mdp;
        m_mdpMsgInfoList.close ();
        if (m_mdpMsgInfoBkList.load ((char*)(LPCTSTR)path, sizeof (MDP_MSG_INFO)))
        {
            if (!m_dlgFilter.m_bIndexMemory)
            {
                m_mdpMsgInfoList.reset ("f_mdp", sizeof (MDP_MSG_INFO));
            }
            else
            {
                m_mdpMsgInfoList.SetFileMode ((LPCTSTR)m_appPath, "f_mdp", sizeof (UINT32), FALSE);
            }
            for (i = 0; i < m_mdpMsgInfoBkList.size (); i++)
            {
                m_mdpMsgInfoBkList.get (&mdp, i);
                if (CheckFilter (mdp.str))
                {
                    if (!m_dlgFilter.m_bIndexMemory)
                    {
                        m_mdpMsgInfoList.push_back (&mdp);
                    }
                    else
                    {
                        m_mdpMsgInfoList.push_back (&i);
                    }
                }
            }
        }
        else
        {
            m_mdpMsgInfoBkList.close ();
        }
    }
    else
    {
        if (!m_mdpMsgInfoList.load ((char*)(LPCTSTR)path, sizeof (MDP_MSG_INFO)))
        {
            m_mdpMsgInfoList.close ();
        }
    }

    path = m_saveFileName + ".fdp";    
    if (m_dlgFilter.m_bActive && m_dlgFilter.m_bFdpFilter)
    {
        UINT32 i;
        FDP_MSG_INFO fdp;
        m_fdpMsgInfoList.close ();
        if (m_fdpMsgInfoBkList.load ((char*)(LPCTSTR)path, sizeof (FDP_MSG_INFO)))
        {
            if (!m_dlgFilter.m_bIndexMemory)
            {
                m_fdpMsgInfoList.reset ("f_fdp", sizeof (FDP_MSG_INFO));
            }
            else
            {
                m_fdpMsgInfoList.SetFileMode ((LPCTSTR)m_appPath, "f_fdp", sizeof (UINT32), FALSE);
            }
            for (i = 0; i < m_fdpMsgInfoBkList.size (); i++)
            {
                m_fdpMsgInfoBkList.get (&fdp, i);
                if (CheckFilter (fdp.str))
                {
                    if (!m_dlgFilter.m_bIndexMemory)
                    {
                        m_fdpMsgInfoList.push_back (&fdp);
                    }
                    else
                    {
                        m_fdpMsgInfoList.push_back (&i);
                    }
                }
            }
        }
        else
        {
            m_fdpMsgInfoBkList.close ();
        }
    }
    else
    {
        if (!m_fdpMsgInfoList.load ((char*)(LPCTSTR)path, sizeof (FDP_MSG_INFO)))
        {
            m_fdpMsgInfoList.close ();
        }
    }

    m_lstMdp.SetItemCount (m_mdpMsgInfoList.size ());
    m_lstFdp.SetItemCount (m_fdpMsgInfoList.size ());

    if (m_lstMdp.GetItemCount () != m_mdpMsgInfoList.size ())
    {
        AfxMessageBox (_T("Too many MDP logs !"), MB_ICONINFORMATION);
    }
    if (m_lstFdp.GetItemCount () != m_fdpMsgInfoList.size ())
    {
        AfxMessageBox (_T("Too many FDP logs !"), MB_ICONINFORMATION);
    }

	ReSizeColume ();
    //LeaveCriticalSection (&m_csMdpMsgList);

#if defined(PSASN1) //ASN.1 For PS
    path = m_saveFileName + ".psp";
    if (CPsLogDlg::ShowAll != m_dlgPsLog.m_filterMode)
    {
        UINT32 i;
        PSP_MSG_INFO psp;
        CString db3 = m_saveFileName + ".db3";

        m_psLogInfoList.close ();
        if (PathFileExists(path))
        {
            if (m_psLogInfoBkList.load ((char*)(LPCTSTR)path, sizeof (PSP_MSG_INFO)))
            {
                if ((NULL != m_psLogDataFile) && (PathFileExists(db3)))
                {
                    m_psLogDataFile->LoadFile ((LPCTSTR)db3, NULL);
                }
            }
            else
            {
                m_psLogInfoBkList.close ();
            }
        }
        else
        {
            if ((NULL != m_psLogDataFile) && (PathFileExists(db3)))
            {
                m_psLogDataFile->LoadFile ((LPCTSTR)db3, (LPCTSTR)path);
                if (!m_psLogInfoBkList.load ((char*)(LPCTSTR)path, sizeof (PSP_MSG_INFO)))
                {
                    m_psLogInfoBkList.close ();
                }
            }
            else
            {
                m_psLogInfoBkList.close ();
            }
        }
        m_psLogInfoList.reset("f_psp", sizeof (PSP_MSG_INFO));

        for (i = 0; i < m_psLogInfoBkList.size (); i++)
        {
            m_psLogInfoBkList.get (&psp, i);
            if (m_dlgPsLog.CheckFilter (psp.str))
            {
                m_psLogInfoList.push_back (&psp);
            }
        }
    }
    else
    {
        CString db3 = m_saveFileName + ".db3";

        if (PathFileExists(path))
        {
            if (m_psLogInfoList.load ((char*)(LPCTSTR)path, sizeof (PSP_MSG_INFO)))
            {
                if ((NULL != m_psLogDataFile) && (PathFileExists(db3)))
                {
                    m_psLogDataFile->LoadFile ((LPCTSTR)db3, NULL);
                }
            }
            else
            {
                m_psLogInfoList.close ();
            }
        }
        else
        {
            if ((NULL != m_psLogDataFile) && (PathFileExists(db3)))
            {
                m_psLogDataFile->LoadFile ((LPCTSTR)db3, (LPCTSTR)path);
                if (!m_psLogInfoList.load ((char*)(LPCTSTR)path, sizeof (PSP_MSG_INFO)))
                {
                    m_psLogInfoList.close ();
                }
            }
            else
            {
                m_psLogInfoList.close ();
            }
        }
    }

    m_dlgPsLog.m_lstPsLog.SetItemCount (m_psLogInfoList.size ());
    if (m_dlgPsLog.m_lstPsLog.GetItemCount () != m_psLogInfoList.size ())
    {
        AfxMessageBox (_T("Too many PS logs !"), MB_ICONINFORMATION);
    }
    m_dlgPsLog.ResizeColumn ();
#endif

    if (0 < m_mdpMsgInfoList.size () ||
#if defined(PSASN1) //ASN.1 For PS
        0 < m_psLogInfoList.size () ||
#endif
        0 < m_fdpMsgInfoList.size ())
    {
        UpdateWindowCaption (PathFindFileName (m_saveFileName));
    }
}

void CR2DDlg::LogSave (BOOL bSaveAs)
{
    char    szFilter[] = "AlphaDM Log file(*.mdp)|*.mdp||";
    CString newFileName;
    
    if (m_saveFileName == "" || m_saveFileName == "*.mdp")
    {
        CString appPath;
        CTime ti = CTime::GetCurrentTime();
        m_saveFileName.Format ("%salpha_%02d%02d_%02d%02d%02d", 
			m_appPath, ti.GetMonth(), ti.GetDay(), ti.GetHour(), ti.GetMinute(),ti.GetSecond()); 
    }
    
    if (bSaveAs)
    {    
        CFileDialog fileDlg (FALSE, NULL, m_saveFileName, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);
    
        if (IDOK == fileDlg.DoModal ())
        {
            m_saveFileName = fileDlg.GetPathName ();
        }
        else
        {
            return;
        }
    }

    do {
        int pos;
        pos = m_saveFileName.Find(".mdp");
        if (pos > 0)
        {
            if (".mdp" == m_saveFileName.Mid (pos))
            {
                m_saveFileName = m_saveFileName.Left (pos);
                break;
            }
        }
        pos = m_saveFileName.Find(".raw");
        if (pos > 0)
        {
            if (".raw" == m_saveFileName.Mid (pos))
            {
                m_saveFileName = m_saveFileName.Left (pos);
                break;
            }
        }
    } while (0);

    newFileName = m_saveFileName + ".mdp";
    m_mdpMsgInfoList.save ((char*)(LPCTSTR)newFileName);
    newFileName = m_saveFileName + ".fdp";    
    m_fdpMsgInfoList.save ((char*)(LPCTSTR)newFileName);

#if defined(INC_TERMINAL) // [LV]TERMINAL
    if (0 < m_dlgTerm.m_termMsgList.size ())
    {
        FILE    *fp;
        UINT32  size1;

        fp = fopen (m_saveFileName + ".trm", "wb");
        
        if (!fp)
        {
            AfxMessageBox ("temporary file creation failed");
            return;
        }
        
        size1 = m_dlgTerm.m_termMsgList.size ();
        if (size1)
        {
            fwrite (&size1, 1, 4, fp);
            fwrite (&m_dlgTerm.m_termMsgList[0], size1, sizeof(TRM_MSG_INFO), fp);
        }
        
        fclose (fp);
    }
#endif

#if defined(PSASN1) //ASN.1 For PS
    if (0 < m_psLogInfoList.size () || 0 < m_psLogInfoBkList.size ())
    {
        newFileName = m_saveFileName + ".psp";
        if (CPsLogDlg::ShowAll != m_dlgPsLog.m_filterMode)
        {
            m_psLogInfoBkList.save ((char*)(LPCTSTR)newFileName);
        }
        else
        {
            m_psLogInfoList.save ((char*)(LPCTSTR)newFileName);
        }
        newFileName = m_saveFileName + ".db3";
        if (NULL != m_psLogDataFile)
        {
            m_psLogDataFile->SaveFile ((LPCTSTR)newFileName);
        }
    }
#endif

    if (m_dlgFilter.m_bActive && (m_dlgFilter.m_bMdpFilter || m_dlgFilter.m_bFdpFilter))
    {
        AfxMessageBox ("WARNING: Only filtered log saved !");
    }
}

void CR2DDlg::LogSaveAndClear (void)
{
    CString newFileName;

    do {
        int pos;
        pos = m_saveFileName.Find(".mdp");
        if (pos > 0)
        {
            if (".mdp" == m_saveFileName.Mid (pos))
            {
                m_saveFileName = m_saveFileName.Left (pos);
                break;
            }
        }
        pos = m_saveFileName.Find(".raw");
        if (pos > 0)
        {
            if (".raw" == m_saveFileName.Mid (pos))
            {
                m_saveFileName = m_saveFileName.Left (pos);
                break;
            }
        }
    } while (0);

    newFileName = m_saveFileName + ".mdp";
    m_mdpMsgInfoList.save_and_clear ((LPCTSTR)newFileName);
    m_mdpMsgInfoBkList.clear ();
    m_lstMdp.SetItemCount (0);

    newFileName = m_saveFileName + ".fdp";
    m_fdpMsgInfoList.save_and_clear ((LPCTSTR)newFileName);
    m_fdpMsgInfoBkList.clear ();
    m_lstFdp.SetItemCount (0);

#if defined(PSASN1) //ASN.1 For PS
    if (0 < m_psLogInfoList.size () || 0 < m_psLogInfoBkList.size ())
    {
        newFileName = m_saveFileName + ".psp";
        m_psLogInfoList.save_and_clear ((LPCTSTR)newFileName);
        m_psLogInfoBkList.clear ();

        newFileName = m_saveFileName + ".db3";
        if (NULL != m_psLogDataFile)
        {
            m_psLogDataFile->SaveAndClear ((LPCTSTR)newFileName);
        }

        m_dlgPsLog.Clear ();
    }
#endif

#if defined(INC_TERMINAL) // [LV]TERMINAL
    if (0 < m_dlgTerm.m_termMsgList.size ())
    {
        FILE    *fp;
        UINT32  size1;

        fp = fopen (m_saveFileName + ".trm", "wb");
        
        if (!fp)
        {
            AfxMessageBox ("temporary file creation failed");
            return;
        }
        
        size1 = m_dlgTerm.m_termMsgList.size ();
        if (size1)
        {
            fwrite (&size1, 1, 4, fp);
            fwrite (&m_dlgTerm.m_termMsgList[0], size1, sizeof(TRM_MSG_INFO), fp);
        }
        
        fclose (fp);
    }
    m_dlgTerm.m_termMsgList.clear ();
    m_dlgTerm.m_lstTerm.SetItemCount (0);
#endif
}

void CR2DDlg::OnBtnSave() 
{
	extern CR2DDlg *pMainDlg;
	
	if (pMainDlg->m_dlgFilter.m_bTempActive)
	{
		AfxMessageBox("FIlter Enable");
	}

    LogSave (TRUE);
	
}

void CR2DDlg::OnBtnLoad() 
{
    LogLoad (TRUE);
}

void CR2DDlg::GetMdpString (UINT32 idx, char *buff, UINT32 size)
{
    //EnterCriticalSection (&m_csMdpMsgList);
    MDP_MSG_INFO mdp;
    GetMdpData (&mdp, idx);
    strncpy (buff, mdp.str, size);
    buff[size] = 0;
    //LeaveCriticalSection (&m_csMdpMsgList);
}

void CR2DDlg::GetFdpString (UINT32 idx, char *buff, UINT32 size)
{
    //EnterCriticalSection (&m_csMdpMsgList);
    FDP_MSG_INFO fdp;
    GetFdpData (&fdp, idx);
    strncpy (buff, fdp.str, size);
    buff[size] = 0;
    //LeaveCriticalSection (&m_csMdpMsgList);
}

BOOL CR2DDlg::GetMdpData (void *data, UINT32 index)
{
    UINT32 x;
    if (m_mdpMsgInfoList.m_unitSize != sizeof (UINT32))
    {
        return m_mdpMsgInfoList.get (data, index);
    }
    else
    {
        if (m_mdpMsgInfoList.get (&x, index))
        {
            return m_mdpMsgInfoBkList.get (data, x);
        }
    }
    return FALSE;
}

BOOL CR2DDlg::GetFdpData (void *data, UINT32 index)
{
    UINT32 x;
    if (m_fdpMsgInfoList.m_unitSize != sizeof (UINT32))
    {
        return m_fdpMsgInfoList.get (data, index);
    }
    else
    {
        if (m_fdpMsgInfoList.get (&x, index))
        {
            return m_fdpMsgInfoBkList.get (data, x);
        }
    }
    return FALSE;
}

void CR2DDlg::Copy (void) 
{	
    static const char *format[] = {"%-7s\t", "%s ", "%s"};
	POSITION    pos;    
    UINT        j, idx;
    CListCtrl   *pList;
	char		*str, *ptr;

    pList = m_bMdpSel ? &m_lstMdp : &m_lstFdp;

	if (pList->GetSelectedCount() == 0)
	{
		return;
	}

    pos = pList->GetFirstSelectedItemPosition();	

    if (pos == NULL)
    {
        return;
    }

	if (m_bMdpSel)
	{
		str = (char*)malloc (pList->GetSelectedCount() * (MDP_MSG_SIZE+8+32));
	}
	else
	{
		str = (char*)malloc (pList->GetSelectedCount() * (FDP_MSG_SIZE+8+32));
	}

	if (!str)
	{
		AfxMessageBox ("Memory allocation failed !!");
		return;
	}

	ptr = str;

    while (pos != NULL)
    {        
        idx = pList->GetNextSelectedItem (pos);
        
        for (j = 0; j < 3; j++)
        {
            ptr += sprintf (ptr, format[j], pList->GetItemText (idx, j));            
        }
		ptr += sprintf (ptr, "\r\n");
    } 
    ToClipboard (str);
	free (str);
}

BOOL CR2DDlg::ToClipboard (LPCTSTR lpszBuffer)
{
	BOOL bSuccess = FALSE;

    if (::OpenClipboard(NULL))
	{
		EmptyClipboard();

		int nSize = (int)_tcslen(lpszBuffer);
		HGLOBAL hGlobal = GlobalAlloc(GMEM_ZEROINIT, (nSize+1)*sizeof(TCHAR));

        if (hGlobal)
		{			
			LPTSTR lpszData = (LPTSTR) ::GlobalLock(hGlobal);

			if (lpszData)
			{
				_tcscpy(lpszData, lpszBuffer);
				GlobalUnlock(hGlobal);
#ifdef _UNICODE
				SetClipboardData(CF_UNICODETEXT, hGlobal);
#else
				SetClipboardData(CF_TEXT, hGlobal);
#endif
				bSuccess = TRUE;
			}
		}
		CloseClipboard();
	}

	return bSuccess;
}

BOOL isDigitString (char *str)
{
    while (*str)
    {
        if (*str < '0' || *str > '9')
        {
            return FALSE;
        }
        str++;
    }
    return TRUE;
}


void CR2DDlg::OnClickListMdp(NMHDR* pNMHDR, LRESULT* pResult) 
{
    int   sel;

    m_bTermSel = FALSE;
    m_bMdpSel = TRUE;	
    m_bFdpSel = FALSE;
#if defined(PSASN1) //ASN.1 For PS
    m_bPspSel = FALSE;
#endif
	*pResult = 0;

    if (m_lstMdp.GetItemCount() <= 0)
    {
        return;
    }

    sel = m_lstMdp.GetSelectionMark();    
    if (sel < 0)
    {
        return;
    }
    
    m_findItemIdxMdp  = sel;
    m_syncItemIdxMdp = m_findItemIdxMdp;
    

#if 0
    if (0)//m_msgParser.m_bLoad)  // MAC Message 파서 기능 사용중지 (죽는경우 발생으로)
    {
    #define SEP "[]/-+*#>=:,.() "
    
    char temp[sizeof(MDP_MSG_INFO)+4];
    char out[256], *ptr = out;
    char *tok, *name;
    UINT32 code;

        GetMdpData (temp, m_findItemIdxMdp);

        out[0] = 0;

        tok = strtok (temp, SEP);
        while (tok)
        {
            if (*tok && isDigitString (tok))
            {
                code = atoi (tok);
                name = m_msgParser.GetMsgString (code);
                if (name)
                {
                    ptr += sprintf (ptr, "%s(%d) ", name, code);
                }
            }
            tok = strtok (NULL, SEP);
        }
        SET_TEXT (IDC_LB_STATUS, out);
    }
#endif
}

void CR2DDlg::OnClickListFdp(NMHDR* pNMHDR, LRESULT* pResult) 
{
    char temp[sizeof(FDP_MSG_INFO)+4];
    char *str;
    char out[sizeof(FDP_MSG_INFO)+4], *optr = out;
    UINT32 val, i;
    int     sel;

    m_bTermSel = FALSE;
    m_bMdpSel = FALSE;
    m_bFdpSel = TRUE;
#if defined(PSASN1) //ASN.1 For PS
    m_bPspSel = FALSE;
#endif
	*pResult = 0;

    if (m_lstFdp.GetItemCount() <= 0)
    {
        return;
    }

    sel = m_lstFdp.GetSelectionMark();
    if (sel < 0)
    {
        return;
    }
    
	m_findItemIdxFdp = sel;
    m_syncItemIdxFdp = m_findItemIdxFdp;

    GetFdpData (temp, m_findItemIdxFdp);

    optr[0] = 0;
    
    do 
    {
        /* time stamp */
        str = strtok (temp, " ");
        if (!str) break;
        optr += sprintf (optr, "%s ", str);

        /* string */
        str += 8 + 1;
        if (!str) break;
        str[8] = '\0';
        optr += sprintf (optr, "%s ", str);

        /* parameters */
        str += 8 + 1;
        for (i = 0; i < 4; i++)
        {
            str = strtok ((0 == i) ? str : NULL, " ");
            if (!str || (str[0] < '0' && str[0] != '-' && str[0] != '+')) break;

            switch (temp[FDP_MSG_SIZE - 1])
            {
            case FDP_NUM_DEC:
                val = strtoul (str, NULL, 10);
                break;
            case FDP_NUM_HEX:
                val = strtoul (str, NULL, 16);
                break;
            default:
                if (m_numViewMode)
                {
                    val = atoi (str);
                }
                else
                {
                    val = StrToHex (str);
                }
                break;
            }
            if (m_numViewMode)
            {
                optr += sprintf (optr, "%08X ", val);
            }
            else
            {
                optr += sprintf (optr, "%10d ", val);
            }
        }
    }
    while (0);

    SET_TEXT (IDC_LB_STATUS, out);
}

void CR2DDlg::Find (BOOL dir, char item[16][128], UINT32 itemNo)
{
    int         idx;
    UINT32      j;
    int         start, end;
    char        temp[256];
    
    if (dir == 1)
    {       
        if (m_bTermSel)
        {            
#if defined(INC_TERMINAL) // [LV]TERMINAL
            if (m_findItemIdxTerm >= m_dlgTerm.m_termMsgList.size () - 1)
            {
                m_findItemIdxTerm = 0;
            }
            
            start = m_findItemIdxTerm + 1;
            end = m_dlgTerm.m_termMsgList.size () - 1;

            if (end < start)
            {
                return;
            }

            for  (idx = start; m_bFindRun && idx <= end; idx++)
            {
                for (j = 0; j < itemNo; j++)
                {
                    if (strstr (m_dlgTerm.m_termMsgList[idx].str, item[j]))
                    {
                        m_findItemIdxTerm = idx;
                        m_dlgTerm.m_lstTerm.SetItemState (idx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                        m_dlgTerm.m_lstTerm.EnsureVisible (idx, TRUE);                    
                        return;
                    }
                }
            }
            if (idx > end)
            {
                AfxMessageBox ("No More Data !");
                //m_findItemIdxMdp = 0;
            }
#endif
        }            
        else if (m_bMdpSel)
        {
            if (m_findItemIdxMdp >= m_mdpMsgInfoList.size () - 1)
            {
                m_findItemIdxMdp = 0;
            }
            
            start = m_findItemIdxMdp + 1;
            end = m_mdpMsgInfoList.size () - 1;

            if (end < start)
            {
                return;
            }

            for  (idx = start; m_bFindRun && idx <= end; idx++)
            {
                GetMdpData (temp, idx);

                for (j = 0; j < itemNo; j++)
                {
                    if (strstr (temp, item[j]))
                    {
                        m_findItemIdxMdp = idx;
                        m_lstMdp.SetItemState (idx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                        m_lstMdp.EnsureVisible (idx, TRUE);                    
                        return;
                    }
                }
            }
            if (idx > end)
            {
                AfxMessageBox ("No More Data !");
                //m_findItemIdxMdp = 0;
            }
        }
        else
        {
            if (m_findItemIdxFdp >= m_fdpMsgInfoList.size () - 1)
            {
                m_findItemIdxFdp = 0;
            }
            start = m_findItemIdxFdp + 1;
            end = m_fdpMsgInfoList.size () - 1;

            if (end < start)
            {
                return;
            }

            for  (idx = start; m_bFindRun && idx <= end; idx++)
            {
                GetFdpData (temp, idx);
                ConvFdpString (temp);
                
                for (j = 0; j < itemNo; j++)
                {
                    if (strstr (temp, item[j]))
                    {
                        m_findItemIdxFdp = idx;
                        m_lstFdp.SetItemState (idx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                        m_lstFdp.EnsureVisible (idx, TRUE);                    
                        return;
                    }
                }
            }

            if (idx > end)
            {
                //m_findItemIdxFdp = 0;
                AfxMessageBox ("No More Data !");
            }
        }
    }
    else
    {
        if (m_bTermSel)
        {
#if defined(INC_TERMINAL) // [LV]TERMINAL
            if (m_findItemIdxTerm == 0)
            {
                m_findItemIdxTerm = m_dlgTerm.m_termMsgList.size();
            }
            
            start = m_findItemIdxTerm - 1;
            
            if (start < 0)
            {
                return;
            }

            for  (idx = start; m_bFindRun && idx >= 0; idx--)
            {
                for (j = 0; j < itemNo; j++)
                {
                    if (strstr (m_dlgTerm.m_termMsgList[idx].str, item[j]))
                    {
                        m_findItemIdxTerm = idx;
                        m_dlgTerm.m_lstTerm.SetItemState (idx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                        m_dlgTerm.m_lstTerm.EnsureVisible (idx, TRUE);                    
                        return;
                    }
                }
            }

            if (idx < 0)
            {
                //m_findItemIdxMdp = m_mdpMsgInfoList.size () - 1;
                AfxMessageBox ("No More Data !");
            }
#endif
        }        
        else if (m_bMdpSel)
        {
            if (m_findItemIdxMdp == 0)
            {
                m_findItemIdxMdp = m_mdpMsgInfoList.size();
            }
            
            start = m_findItemIdxMdp - 1;
            
            if (start < 0)
            {
                return;
            }

            for  (idx = start; m_bFindRun && idx >= 0; idx--)
            {
                GetMdpData (temp, idx);
                
                for (j = 0; j < itemNo; j++)
                {
                    if (strstr (temp, item[j]))
                    {
                        m_findItemIdxMdp = idx;
                        m_lstMdp.SetItemState (idx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                        m_lstMdp.EnsureVisible (idx, TRUE);                    
                        return;
                    }
                }
            }

            if (idx < 0)
            {
                //m_findItemIdxMdp = m_mdpMsgInfoList.size () - 1;
                AfxMessageBox ("No More Data !");
            }
        }
        else
        {
            if (m_findItemIdxFdp == 0)
            {
                m_findItemIdxFdp = m_fdpMsgInfoList.size();
            }
            
            start = m_findItemIdxFdp - 1;
            
            if (start < 0)
            {
                return;
            }

            for  (idx = start; m_bFindRun && idx >= 0; idx--)
            {
                GetFdpData (temp, idx);
                ConvFdpString (temp);
                
                for (j = 0; j < itemNo; j++)
                {
                    if (strstr (temp, item[j]))
                    {
                        m_findItemIdxFdp = idx;
                        m_lstFdp.SetItemState (idx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                        m_lstFdp.EnsureVisible (idx, TRUE);                    
                        return;
                    }
                }
            }
            if (idx < 0)
            {
                //m_findItemIdxFdp = m_fdpMsgInfoList.size() - 1;
                AfxMessageBox ("No More Data !");
            }
        }
    }
}

void CR2DDlg::ReSizeColume (void)
{
	RECT    trt;

	m_lstMdp.GetClientRect (&trt);   
    //m_lstMdp.SetColumnWidth (0, LVSCW_AUTOSIZE_USEHEADER);
    m_lstMdp.SetColumnWidth (2, trt.right-trt.left-m_lstMdp.GetColumnWidth (0)-m_lstMdp.GetColumnWidth (1));

	m_lstFdp.GetClientRect (&trt);    
    //m_lstFdp.SetColumnWidth (0, LVSCW_AUTOSIZE_USEHEADER);
	m_lstFdp.SetColumnWidth (2, trt.right-trt.left-m_lstFdp.GetColumnWidth (0)-m_lstFdp.GetColumnWidth (1));
}

void CR2DDlg::OnSizing (void)
{
    if (!pMainDlg)
    {
        return;
    }
    
    RECT    rt, mrt, frt;
    int     wid, high;
    CWnd    *edit;

    m_cboPort.GetWindowRect(&rt);
    ScreenToClient(&rt);
    high = rt.bottom;
    
    GetClientRect (&rt);    
    
    if (m_mainWndPreRect.left == -1)
    {
        m_mainWndPreRect = rt;
    }    

    wid = rt.right - rt.left;

    mrt.top = rt.top + high;
    mrt.bottom = rt.bottom - 25;
    mrt.left = rt.left;
#if !defined(INC_LIST_FDP)
	mrt.right = rt.left + wid * 1;
#else
	mrt.right = (LONG)(rt.left + wid * 0.545 + m_mdpWndSzMargin); // warning C4244: '=': conversion from 'double' to 'LONG', possible loss of data
#endif
    m_lstMdp.MoveWindow (&mrt);   

    if (m_mainWndPreRect.right != rt.right ||
        m_mainWndPreRect.bottom != rt.bottom)
    {
        CRect rc;
        m_mainWndPreRect = rt;
        m_splitBar.GetWindowRect (&rc);
        ScreenToClient (&rc);
        rc.left = mrt.right-1;
        rc.right = rc.left + 7;
        rc.bottom = rt.bottom;
        m_splitBar.MoveWindow(&rc);            
    }
    
    edit = GetDlgItem (IDC_CHK_UTF8);        
    frt.left = 0;
    frt.right = 50;
    frt.top = rt.bottom - 23;
    frt.bottom = rt.bottom;
    edit->MoveWindow (&frt); 

    edit = GetDlgItem (IDC_EDIT_INPUT);
    mrt.left = rt.left + 50;
    mrt.top = rt.bottom - 23;
    mrt.bottom = rt.bottom;
    edit->MoveWindow (&mrt); 

    frt.top = rt.top + high;
    frt.bottom = rt.bottom - 22;
    frt.left = mrt.right + 2 + 3;
    frt.right = rt.right;
    m_lstFdp.MoveWindow (&frt);   

    edit = GetDlgItem (IDC_LB_STATUS);
    frt.top = rt.bottom - 20;
    frt.bottom = rt.bottom - 2;
    frt.left = mrt.right + 2 + 4;
    frt.right = rt.right;
    edit->MoveWindow (&frt);     

	ReSizeColume ();
}


void CR2DDlg::OnSize(UINT nType, int cx, int cy) 
{
	CDialog::OnSize(nType, cx, cy);
	
	OnSizing ();	
}

#if defined(INC_REPORT) // [LV]REPORT
void CR2DDlg::OnChkReportView() 
{
	BOOL	chk = m_bReportView;
	char	buff[128];
	int		size;
	
	size = sprintf (buff, "report disp %s", chk ? "on" : "off");
	SendString (buff, size);

    m_dlgVT100.ShowWindow ((m_bReportView||m_bProfileView)? SW_SHOW : SW_HIDE);

#if defined(LIGHTVERSION) && defined(PSASN1) //ASN.1 For PS
    Sleep (m_xAtCommandDelay_ms);
    size = sprintf (buff, "ueinfo uests %s", chk ? "on" : "off");
    SendString (buff, size);
#endif
}
#endif

UINT32 CR2DDlg::StrToHex (char *str)
{
	UINT32 i;
	UINT32 ret = 0;

    if (!str) return 0;
    
	for (i = 0; i < 8 && str[i]; i++)
	{        
		ret <<= 4;

		if (str[i] >= '0' && str[i] <= '9')
		{
			ret |= str[i] - '0';
		}
		else if (str[i] >= 'A' && str[i] <= 'F')
		{
			ret |= str[i] - 'A' + 10;
		}
        else if (str[i] >= 'a' && str[i] <= 'f')
		{
			ret |= str[i] - 'a' + 10;
		}
		else
		{
			return 0;
		}
	}
	return ret;
}

UINT32 CR2DDlg::StrToHexBytes (char *str, UINT32 bytes)
{
	UINT32 i;
	UINT32 ret = 0;

	for (i = 0; i < bytes*2; i++)
	{        
		ret <<= 4;

		if (str[i] >= '0' && str[i] <= '9')
		{
			ret |= str[i] - '0';
		}
		else if (str[i] >= 'A' && str[i] <= 'F')
		{
			ret |= str[i] - 'A' + 10;
		}
        else if (str[i] >= 'a' && str[i] <= 'f')
		{
			ret |= str[i] - 'a' + 10;
		}
		else if (str[i] == 0)
		{
            ret >>= 4;
			return ret;
		}
        else
        {
            return 0;
        }
	}
	return ret;
}


typedef struct
{
    CR2DDlg *pDlg;
    UINT32  time;
    BOOL    bHighlight;
    char    str[12];
}
GOTO_TS_CNTX;

UINT GotoTimeStampThreadForFdp (LPVOID lparam)
{
    GOTO_TS_CNTX *pCntx = (GOTO_TS_CNTX*)lparam;
    CR2DDlg *pDlg = pCntx->pDlg;
    
    FDP_MSG_INFO fdp;
    UINT32 minIdx = -1;

    if (NULL == pCntx || NULL == pCntx->pDlg)
    {
        return 1;
    }
    if (0 == pDlg->m_fdpMsgInfoList.size())
    {
        return 2;
    }

#if 1
    UINT32 min = 0;
    UINT32 max = pDlg->m_fdpMsgInfoList.size() - 1;
    UINT32 mid;
    UINT32 targetTime = pCntx->time;
    UINT32 midTime;

#if 1
    UINT32 targetVal = strtoul(pCntx->str, NULL, 16);
    UINT32 midVal;

    while (pDlg->m_bGotoTSRunThreadFdp && (minIdx == -1))
    {
        mid = (min + max) >> 1;
        pDlg->GetFdpData(&fdp, mid);
        midTime = fdp.time;

        if (max - min <= 1)
        {
            minIdx = min;
            break;
        }
        else if (midTime > targetTime)
        {
            max = mid;
        }
        else if (midTime < targetTime)
        {
            min = mid;
        }
        else
        {
            midVal = strtoul(fdp.str, NULL, 16);
            if (midVal > targetVal)
            {
                max = mid;
            }
            else if (midVal < targetVal)
            {
                min = mid;
            }
            else
            {
                minIdx = mid;
                break;
            }
        }
    }

#else
	while (pDlg->m_bGotoTSRunThreadFdp)
	{
		mid = (max + min) >> 1;
        pCntx->pDlg->GetFdpData(&fdp, mid);        
		midTime = fdp.time;

		if (max - min <= 1)
		{
			minIdx = min;
			break;
		}
		else if (midTime > targetTime)
		{
			max = mid;
		}
		else if (midTime < targetTime)
		{
			min = mid;
		}
		else
		{
			minIdx = mid;
			break;
		}
	}

#endif
#else
    UINT32 curTime, fTime1, fTime2, fTime0 = 0, i;

    curTime = pCntx->time;
    
    pDlg->GetFdpData (&fdp, pDlg->m_syncItemIdxFdp);
    fTime1 = fdp.time;
    
    for (i = 0/*pDlg->m_syncItemIdxFdp*/; pDlg->m_bGotoTSRunThreadFdp && i < pDlg->m_fdpMsgInfoList.size(); i++)
    {
        pCntx->pDlg->GetFdpData (&fdp, i);
        fTime2 = fdp.time;
        
        if (fTime0 < curTime && curTime >= fTime1 && curTime <= fTime2)
        {
            minIdx = i - 1;
            break;
        }
        fTime0 = fTime1;
        fTime1 = fTime2;
    }   
#endif

    if (pCntx->bHighlight)
    {
        UINT32 size = pDlg->m_fdpMsgInfoList.size();
        
        if (size && minIdx != -1)
        {
            pDlg->m_syncItemIdxFdp = (minIdx + 1) % size;
            pDlg->m_lstFdp.SetItemState (minIdx, LVIS_SELECTED, LVIS_SELECTED | LVIS_FOCUSED);        
            pDlg->m_lstFdp.EnsureVisible (minIdx, TRUE);      
        }
    }
    else
    {
        pDlg->m_lstFdp.EnsureVisibleTop (minIdx, TRUE);  
    }

    if (minIdx == -1)
    {
        pDlg->m_syncItemIdxFdp = 0;
    }
    
    free (lparam);
    
    pDlg->m_bGotoTSRunThreadFdp = FALSE;
        
    return 0;
}

UINT GotoTimeStampThreadForMdp (LPVOID lparam)
{
    GOTO_TS_CNTX *pCntx = (GOTO_TS_CNTX*)lparam;
    CR2DDlg *pDlg = pCntx->pDlg;
    
    MDP_MSG_INFO mdp;
    UINT32 minIdx = -1;

    if (NULL == pCntx || NULL == pCntx->pDlg)
    {
        return 1;
    }
    if (0 == pDlg->m_mdpMsgInfoList.size())
    {
        return 2;
    }

#if 1
    UINT32 min = 0;
    UINT32 max = pDlg->m_mdpMsgInfoList.size() - 1;
    UINT32 mid;
    UINT32 targetTime = pCntx->time;
    UINT32 midTime;

#if 1
    UINT32 targetVal = strtoul(pCntx->str, NULL, 16);
    UINT32 midVal;

    while (pDlg->m_bGotoTSRunThreadMdp && (minIdx == -1))
    {
        mid = (min + max) >> 1;
        pDlg->GetMdpData (&mdp, mid);
        midTime = mdp.time;

        if (max - min <= 1)
        {
            minIdx = min;
            break;
        }
        else if (midTime > targetTime)
        {
            max = mid;
        }
        else if (midTime < targetTime)
        {
            min = mid;
        }
        else
        {
            midVal = strtoul(mdp.str, NULL, 16);
            if (midVal > targetVal)
            {
                max = mid;
            }
            else if (midVal < targetVal)
            {
                min = mid;
            }
            else
            {
                minIdx = mid;
                break;
            }
        }
    }

#else
	targetTime = pCntx->time;

	while (pDlg->m_bGotoTSRunThreadMdp)
	{
		mid = (max + min) >> 1;
        pCntx->pDlg->GetMdpData(&mdp, mid);
		midTime = mdp.time;

		if (max - min <= 1)
		{
			minIdx = min;
			break;
		}
		else if (midTime > targetTime)
		{
			max = mid;
		}
		else if (midTime < targetTime)
		{
			min = mid;
		}
		else
		{
			minIdx = mid;
			break;
		}
	}
#endif
#else
    UINT32 curTime, fTime1, fTime2, fTime0 = 0, i;

    curTime = pCntx->time;
    pDlg->GetMdpData (&mdp, pDlg->m_syncItemIdxMdp);
    fTime1 = mdp.time;
    
    for (i = 0/*pDlg->m_syncItemIdxMdp*/; pDlg->m_bGotoTSRunThreadMdp && i < pDlg->m_mdpMsgInfoList.size(); i++)
    {
        pDlg->GetMdpData (&mdp, i);
        fTime2 = mdp.time;
        if (fTime0 < curTime && curTime >= fTime1 && curTime <= fTime2)
        {
            minIdx = i - 1;
            break;
        }
        fTime0 = fTime1;
        fTime1 = fTime2;
    }   
#endif

    if (pCntx->bHighlight)
    {
        UINT32 size = pDlg->m_mdpMsgInfoList.size();
        
        if (size && minIdx != -1)
        {
            pDlg->m_syncItemIdxMdp = (minIdx + 1) % size;
            pDlg->m_lstMdp.SetItemState (minIdx, LVIS_SELECTED, LVIS_SELECTED | LVIS_FOCUSED);
            pDlg->m_lstMdp.EnsureVisible (minIdx, TRUE);              
        }
    }
    else
    {
        pDlg->m_lstMdp.EnsureVisibleTop (minIdx, TRUE);  
    }
    
    if (minIdx == -1)
    {
        pDlg->m_syncItemIdxMdp = 0;
    }

    free (lparam);
    
    pDlg->m_bGotoTSRunThreadMdp = FALSE;
    return 0;
}

void CR2DDlg::GotoTimeStampFDPwithMDPIndex (int idx, BOOL bHighlight)
{
    if (m_bGotoTSRunThreadFdp)
    {
        m_bGotoTSRunThreadFdp = FALSE;
        Sleep (100);
    }
    if (m_mdpMsgInfoList.size() == 0 || m_fdpMsgInfoList.size() <= 1)
    {
        return;
    }

    if (idx < 0)
    {
        return;
    }

    GOTO_TS_CNTX *cntx = (GOTO_TS_CNTX*)malloc (sizeof(GOTO_TS_CNTX));
    if (cntx)
    {
        MDP_MSG_INFO mdp;
        GetMdpData (&mdp, idx);
        cntx->pDlg = this;
        cntx->time = mdp.time;
        memcpy(cntx->str, mdp.str, 8);
        cntx->str[8] = '\0';
        cntx->bHighlight = bHighlight;
        m_bGotoTSRunThreadFdp = TRUE;
        AfxBeginThread (GotoTimeStampThreadForFdp, cntx, THREAD_PRIORITY_NORMAL);
    }
}

void CR2DDlg::GotoTimeStampMDPwithFDPIndex (int idx, BOOL bHighlight)
{
    if (m_bGotoTSRunThreadMdp)
    {
        m_bGotoTSRunThreadMdp = FALSE;
        Sleep (100);
    }
    
    if (m_fdpMsgInfoList.size() == 0 || m_mdpMsgInfoList.size() <= 1)
    {
        return;
    }
    
    if (idx < 0)
    {
        return;
    }

    GOTO_TS_CNTX *cntx = (GOTO_TS_CNTX*)malloc (sizeof(GOTO_TS_CNTX));
    if (cntx)
    {
        FDP_MSG_INFO fdp;
        GetFdpData (&fdp, idx);
        cntx->pDlg = this;
        cntx->time = fdp.time;
        memcpy(cntx->str, fdp.str, 8);
        cntx->str[8] = '\0';
        cntx->bHighlight = bHighlight;
        m_bGotoTSRunThreadMdp = TRUE;
        AfxBeginThread (GotoTimeStampThreadForMdp, cntx, THREAD_PRIORITY_NORMAL);
    }           
}

#if defined(PSASN1) //ASN.1 For PS
UINT GotoTimeStampThreadForPsLog (LPVOID lparam)
{
    GOTO_TS_CNTX *pCntx = (GOTO_TS_CNTX*)lparam;
    CR2DDlg *pDlg = pCntx->pDlg;
    
    PSP_MSG_INFO psp;
    UINT32 minIdx = -1;

    if (NULL == pCntx || NULL == pCntx->pDlg)
    {
        return 1;
    }
    if (0 == pDlg->m_psLogInfoList.size())
    {
        return 2;
    }

#if 1
    UINT32 min = 0;
    UINT32 max = pDlg->m_psLogInfoList.size() - 1;
    UINT32 mid;
    UINT32 targetTime = pCntx->time;
    UINT32 midTime;

#if 1
    UINT32 targetVal = strtoul(pCntx->str, NULL, 16);
    UINT32 midVal;

    while (pDlg->m_bGotoTSRunThreadPsLog && (minIdx == -1))
    {
        mid = (min + max) >> 1;
        pDlg->m_psLogInfoList.get(&psp, mid);
        midTime = psp.time;

        if (max - min <= 1)
        {
            minIdx = min;
            break;
        }
        else if (midTime > targetTime)
        {
            max = mid;
        }
        else if (midTime < targetTime)
        {
            min = mid;
        }
        else
        {
            midVal = strtoul(psp.str, NULL, 16);
            if (midVal > targetVal)
            {
                max = mid;
            }
            else if (midVal < targetVal)
            {
                min = mid;
            }
            else
            {
                minIdx = mid;
                break;
            }
        }
    }

#else
	targetTime = pCntx->time;

	while (pDlg->m_bGotoTSRunThreadPsLog)
	{
		mid = (max + min) >> 1;
		pCntx->pDlg->m_psLogInfoList.get(&psp, mid);
		midTime = psp.time;

		if (max - min <= 1)
		{
			minIdx = min;
			break;
		}
		else if (midTime > targetTime)
		{
			max = mid;
		}
		else if (midTime < targetTime)
		{
			min = mid;
		}
		else
		{
			minIdx = mid;
			break;
		}
	}
#endif
#else
    UINT32 curTime, fTime1, fTime2, fTime0 = 0, i;

    curTime = pCntx->time;
    pDlg->GetMdpData (&mdp, pDlg->m_syncItemIdxPsLog);
    fTime1 = mdp.time;
    
    for (i = 0/*pDlg->m_syncItemIdxPsLog*/; pDlg->m_bGotoTSRunThreadPsLog && i < pDlg->m_psLogInfoList.size(); i++)
    {
        pDlg->GetMdpData (&mdp, i);
        fTime2 = mdp.time;
        if (fTime0 < curTime && curTime >= fTime1 && curTime <= fTime2)
        {
            minIdx = i - 1;
            break;
        }
        fTime0 = fTime1;
        fTime1 = fTime2;
    }   
#endif

    if (pCntx->bHighlight)
    {
        UINT32 size = pDlg->m_psLogInfoList.size();
        
        if (size && minIdx != -1)
        {
            pDlg->m_syncItemIdxPsLog = (minIdx + 1) % size;
            pDlg->m_dlgPsLog.m_lstPsLog.SetItemState (minIdx, LVIS_SELECTED, LVIS_SELECTED | LVIS_FOCUSED);
            pDlg->m_dlgPsLog.m_lstPsLog.EnsureVisible (minIdx, TRUE);
        }
    }
    else
    {
        pDlg->m_dlgPsLog.m_lstPsLog.EnsureVisibleTop (minIdx, TRUE);
    }
    
    if (minIdx == -1)
    {
        pDlg->m_syncItemIdxPsLog = 0;
    }

    free (lparam);
    
    pDlg->m_bGotoTSRunThreadPsLog = FALSE;
    return 0;
}

void CR2DDlg::GotoTimeStampFDPwithPsLogIndex (int idx, BOOL bHighlight)
{
    if (m_bGotoTSRunThreadFdp)
    {
        m_bGotoTSRunThreadFdp = FALSE;
        Sleep (100);
    }
    if (m_psLogInfoList.size() == 0 || m_fdpMsgInfoList.size() <= 1)
    {
        return;
    }

    if (idx < 0)
    {
        return;
    }

    GOTO_TS_CNTX *cntx = (GOTO_TS_CNTX*)malloc (sizeof(GOTO_TS_CNTX));
    if (cntx)
    {
        PSP_MSG_INFO psp;
        m_psLogInfoList.get (&psp, idx);
        cntx->pDlg = this;
        cntx->time = psp.time;
        memcpy(cntx->str, psp.str, 8);
        cntx->str[8] = '\0';
        cntx->bHighlight = bHighlight;
        m_bGotoTSRunThreadFdp = TRUE;
        AfxBeginThread (GotoTimeStampThreadForFdp, cntx, THREAD_PRIORITY_NORMAL);
    }
}

void CR2DDlg::GotoTimeStampMDPwithPsLogIndex (int idx, BOOL bHighlight)
{
    if (m_bGotoTSRunThreadMdp)
    {
        m_bGotoTSRunThreadMdp = FALSE;
        Sleep (100);
    }
    
    if (m_psLogInfoList.size() == 0 || m_mdpMsgInfoList.size() <= 1)
    {
        return;
    }
    
    if (idx < 0)
    {
        return;
    }

    GOTO_TS_CNTX *cntx = (GOTO_TS_CNTX*)malloc (sizeof(GOTO_TS_CNTX));
    if (cntx)
    {
        PSP_MSG_INFO psp;
        m_psLogInfoList.get (&psp, idx);
        cntx->pDlg = this;
        cntx->time = psp.time;
        memcpy(cntx->str, psp.str, 8);
        cntx->str[8] = '\0';
        cntx->bHighlight = bHighlight;
        m_bGotoTSRunThreadMdp = TRUE;
        AfxBeginThread (GotoTimeStampThreadForMdp, cntx, THREAD_PRIORITY_NORMAL);
    }           
}

void CR2DDlg::GotoTimeStampPsLogWithMDPIndex (int idx, BOOL bHighlight)
{
    if (!m_dlgPsLog.IsWindowVisible())
    {
        return;
    }

    if (m_bGotoTSRunThreadPsLog)
    {
        m_bGotoTSRunThreadPsLog = FALSE;
        Sleep (100);
    }
    if (m_mdpMsgInfoList.size() == 0 || m_psLogInfoList.size() <= 1)
    {
        return;
    }

    if (idx < 0)
    {
        return;
    }

    GOTO_TS_CNTX *cntx = (GOTO_TS_CNTX*)malloc (sizeof(GOTO_TS_CNTX));
    if (cntx)
    {
        MDP_MSG_INFO mdp;
        GetMdpData (&mdp, idx);
        cntx->pDlg = this;
        cntx->time = mdp.time;
        memcpy(cntx->str, mdp.str, 8);
        cntx->str[8] = '\0';
        cntx->bHighlight = bHighlight;
        m_bGotoTSRunThreadPsLog = TRUE;
        AfxBeginThread (GotoTimeStampThreadForPsLog, cntx, THREAD_PRIORITY_NORMAL);
    }
}

void CR2DDlg::GotoTimeStampPsLogWithFDPIndex (int idx, BOOL bHighlight)
{
    if (!m_dlgPsLog.IsWindowVisible())
    {
        return;
    }

    if (m_bGotoTSRunThreadPsLog)
    {
        m_bGotoTSRunThreadPsLog = FALSE;
        Sleep (100);
    }
    
    if (m_fdpMsgInfoList.size() == 0 || m_psLogInfoList.size() <= 1)
    {
        return;
    }
    
    if (idx < 0)
    {
        return;
    }

    GOTO_TS_CNTX *cntx = (GOTO_TS_CNTX*)malloc (sizeof(GOTO_TS_CNTX));
    if (cntx)
    {
        FDP_MSG_INFO fdp;
        GetFdpData (&fdp, idx);
        cntx->pDlg = this;
        cntx->time = fdp.time;
        memcpy(cntx->str, fdp.str, 8);
        cntx->str[8] = '\0';
        cntx->bHighlight = bHighlight;
        m_bGotoTSRunThreadPsLog = TRUE;
        AfxBeginThread (GotoTimeStampThreadForPsLog, cntx, THREAD_PRIORITY_NORMAL);
    }           
}

void CR2DDlg::GotoTimeStampPsLogWithPsLog (PSP_MSG_INFO *psp, BOOL bHighlight)
{
    if (!m_dlgPsLog.IsWindowVisible())
    {
        return;
    }

    if (m_bGotoTSRunThreadPsLog)
    {
        m_bGotoTSRunThreadPsLog = FALSE;
        Sleep (100);
    }
    if (m_psLogInfoList.size() <= 1)
    {
        return;
    }

    if (psp == NULL)
    {
        return;
    }

    GOTO_TS_CNTX *cntx = (GOTO_TS_CNTX*)malloc (sizeof(GOTO_TS_CNTX));
    if (cntx)
    {
        cntx->pDlg = this;
        cntx->time = psp->time;
        memcpy(cntx->str, psp->str, 8);
        cntx->str[8] = '\0';
        cntx->bHighlight = bHighlight;
        m_bGotoTSRunThreadPsLog = TRUE;
        AfxBeginThread (GotoTimeStampThreadForPsLog, cntx, THREAD_PRIORITY_NORMAL);
    }
}
#endif // defined(PSASN1)

void CR2DDlg::OnDblclkListMdp(NMHDR* pNMHDR, LRESULT* pResult) 
{
    int temp = m_lstMdp.GetSelectionMark();
    
    if (temp < 0) return;

#if defined(INC_READ_ELF) // [LV]ELF
    #define SHIFTED 0x8000 
    if (GetAsyncKeyState (VK_CONTROL) && (GetAsyncKeyState (VK_LSHIFT) & SHIFTED))
    {
        char        buff[256];
        int         idx, cnt = 0;
        UINT32      addr;
        char        out[4096], *ptr = out, *funcName;
	    POSITION    pos;
	
        pos = m_lstMdp.GetFirstSelectedItemPosition();        
        if (pos == NULL)
        {
            return;
        }        
        while (pos != NULL)
        {   
            idx = m_lstMdp.GetNextSelectedItem (pos);
            cnt++;
        }
        pos = m_lstMdp.GetFirstSelectedItemPosition();                
        while (pos != NULL)
        {   
            idx = m_lstMdp.GetNextSelectedItem (pos);
            GetMdpData (buff, idx);
            if (cnt == 1)
            {
                m_dlgElfSym.FindFunction (buff, &addr, TRUE);
                return;
            }
            else
            {
                funcName = m_dlgElfSym.FindFunction (buff, &addr, FALSE);
                ptr += sprintf (ptr, "%08X: %s\r\n", addr, funcName);
                if (ptr-out > sizeof (out)-128)
                {
                    ptr += sprintf (ptr, "more...");
                }
            }
        }
        if (out != ptr)
        {
            AfxMessageBox (out);
        }
        return;
    }
#endif

    GotoTimeStampFDPwithMDPIndex (temp, TRUE);
#if defined(PSASN1) //ASN.1 For PS
    GotoTimeStampPsLogWithMDPIndex (temp, TRUE);
#endif
	*pResult = 0;
}

void CR2DDlg::OnDblclkListFdp(NMHDR* pNMHDR, LRESULT* pResult) 
{
    int temp = m_lstFdp.GetSelectionMark();

    if (temp < 0) return;
    GotoTimeStampMDPwithFDPIndex (temp, TRUE);
#if defined(PSASN1) //ASN.1 For PS
    GotoTimeStampPsLogWithFDPIndex (temp, TRUE);
#endif
	*pResult = 0;
}

#if defined(INC_OFFSET) // [LV]OFFSET
void CR2DDlg::OnBtnTimeOffset() 
{
	BOOL		isFirst = TRUE;
	UINT32		baseTime, curTime, offset, preTime;
	POSITION    pos;
    CString     temp, str;
    UINT        idx;
    CListCtrl   *pList;
	UINT32		maxCnt = 40;
    MDP_MSG_INFO mdp;
    FDP_MSG_INFO fdp;
	
    pList = m_bMdpSel ? &m_lstMdp : &m_lstFdp;
	
    pos = pList->GetFirstSelectedItemPosition();
	
    if (pos == NULL)
    {
		AfxMessageBox ("Not selected !!");
        return;
    }
    
    while (pos != NULL)
    {        		
        idx = pList->GetNextSelectedItem (pos);
		if (isFirst)
		{
			isFirst = FALSE;
			//baseTime = StrToHex ((char*)(LPCTSTR)pList->GetItemText (idx, 2));
			if (m_bMdpSel)
			{
                GetMdpData (&mdp, idx);
                baseTime = StrToHex (mdp.str);
			}
            else
            {
                GetFdpData (&fdp, idx);
                baseTime = StrToHex (fdp.str);
            }
            preTime = baseTime;
			str.Format ("Base Time = %08X (%u)\n", baseTime, baseTime);
			continue;
		}

		//curTime = StrToHex ((char*)(LPCTSTR)pList->GetItemText (idx, 2));
		if (m_bMdpSel)
		{
            GetMdpData (&mdp, idx);
            curTime = StrToHex (mdp.str);
		}
        else
        {
            GetFdpData (&fdp, idx);
            curTime = StrToHex (fdp.str);
        }
		offset = curTime - baseTime;
		temp.Format ("%08X offset = %08X (%u, %u)\n", curTime, offset, (UINT32)((float)offset*m_offsetScale), (UINT32)((float)(curTime-preTime)*m_offsetScale));
        preTime = curTime;
		str += temp;
		maxCnt--;

		if (maxCnt == 0)
		{
			str += "... (too many items)";
			break;
		}
    } 
	AfxMessageBox (str);
}
#endif

void CR2DDlg::OnBtnFind() 
{
	m_dlgFind.ShowWindow (SW_SHOW);
    m_dlgFind.SetFocus ();
    m_dlgFind.GetDlgItem(IDC_EDIT_FIND_STR)->SetFocus ();    
}

void CR2DDlg::GotoLine (int line)
{
    int idx = line;
    if (idx < 0)
    {
        idx = 0;
    }
    if (m_bTermSel)
    {
        if ((int)m_dlgTerm.m_termMsgList.size () <= idx)
        {
            idx = (int)(m_dlgTerm.m_termMsgList.size () - 1);
        }
        m_dlgTerm.m_lstTerm.SetItemState (idx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        m_dlgTerm.m_lstTerm.EnsureVisible (idx, TRUE);
    }
    else if (m_bMdpSel)
    {
        if ((int)m_mdpMsgInfoList.size () <= idx)
        {
            idx = (int)(m_mdpMsgInfoList.size () - 1);
        }
        m_lstMdp.SetItemState (idx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        m_lstMdp.EnsureVisible (idx, TRUE);
    }
    else if (m_bFdpSel)
    {
        if ((int)m_fdpMsgInfoList.size () <= idx)
        {
            idx = (int)(m_fdpMsgInfoList.size () - 1);
        }
        m_lstFdp.SetItemState (idx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        m_lstFdp.EnsureVisible (idx, TRUE);
    }
#if defined(PSASN1) //ASN.1 For PS
    else if (m_bPspSel)
    {
        if ((int)m_psLogInfoList.size () <= idx)
        {
            idx = (int)(m_psLogInfoList.size () - 1);
        }
        m_dlgPsLog.m_lstPsLog.SetItemState (idx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        m_dlgPsLog.m_lstPsLog.EnsureVisible (idx, TRUE);
    }
#endif
}

void CR2DDlg::StrToTime (CString str, TIME_INFO *time)
{
    int     curPos;
    UINT32  tmp[3];
    CString dateStr;
    CString timeStr;
    CString tokenStr;

    if (NULL == time)
    {
        return;
    }
    if (str.IsEmpty ())
    {
        return;
    }

    if (0 <= str.Find (_T('-')))
    {
        curPos = 0;
        dateStr = str.Tokenize (_T("-"), curPos);
        if (_T("") != dateStr)
        {
            timeStr = str.Tokenize (_T("-"), curPos);
        }
    }
    else
    {
        if (0 <= str.Find (_T('/')))
        {
            dateStr = str;
        }
        else if (0 <= str.Find (_T(':')))
        {
            timeStr = str;
        }
        else
        {
            timeStr = str;
        }
    }

    time->sec = 0;
    time->minute = 0;
    time->hour = 0;

    if (!dateStr.IsEmpty ())
    {
        curPos = 0;
        tokenStr = dateStr.Tokenize (_T("/"), curPos);
        if (_T("") != tokenStr)
        {
            tmp[0] = strtoul ((LPCTSTR)tokenStr, NULL, 10);
            tokenStr = dateStr.Tokenize (_T("/"), curPos);
            if (_T("") != tokenStr)
            {
                tmp[1] = strtoul ((LPCTSTR)tokenStr, NULL, 10);
                tokenStr = dateStr.Tokenize (_T("/"), curPos);
                if (_T("") != tokenStr)
                {
                    tmp[2] = strtoul ((LPCTSTR)tokenStr, NULL, 10);
                    time->year = (tmp[0] < 2000) ? tmp[0] : (tmp[0] - 2000);
                    time->month = tmp[1];
                    time->day = tmp[2];
                }
                else
                {
                    time->month = tmp[0];
                    time->day = tmp[1];
                }
            }
            else
            {
                time->day = tmp[0];
            }
        }
    }

    if (!timeStr.IsEmpty ())
    {
        curPos = 0;
        tokenStr = timeStr.Tokenize (_T(":"), curPos);
        if (_T("") != tokenStr)
        {
            time->hour = strtoul ((LPCTSTR)tokenStr, NULL, 10);
            tokenStr = timeStr.Tokenize (_T(":"), curPos);
            if (_T("") != tokenStr)
            {
                time->minute = strtoul ((LPCTSTR)tokenStr, NULL, 10);
                tokenStr = timeStr.Tokenize (_T(":"), curPos);
                if (_T("") != tokenStr)
                {
                    time->sec = strtoul ((LPCTSTR)tokenStr, NULL, 10);
                }
            }
        }
    }
}

void CR2DDlg::GotoTime (CString gotoStr)
{
    GOTO_TS_CNTX    *cntx;
    MDP_MSG_INFO    mdp;
    FDP_MSG_INFO    fdp;
#if defined(PSASN1) //ASN.1 For PS
    PSP_MSG_INFO    psp;
#endif

    if (_T("") == gotoStr)
    {
        return;
    }

    if (m_bMdpSel)
    {
        if (0 < m_mdpMsgInfoList.size())
        {
            if (m_bGotoTSRunThreadMdp)
            {
                m_bGotoTSRunThreadMdp = FALSE;
                Sleep(100);
            }
            cntx = (GOTO_TS_CNTX *)malloc(sizeof(GOTO_TS_CNTX));
            if (cntx)
            {
                GetMdpData(&mdp, 0);
                StrToTime(gotoStr, (TIME_INFO *)&mdp.time);
                cntx->pDlg = pMainDlg;
                cntx->time = mdp.time;
                strcpy_s(cntx->str, sizeof(cntx->str), "00000000");
                cntx->bHighlight = TRUE;
                m_bGotoTSRunThreadMdp = TRUE;
                AfxBeginThread(GotoTimeStampThreadForMdp, cntx, THREAD_PRIORITY_NORMAL);
            }
        }
    }
    else if (m_bFdpSel)
    {
        if (0 < m_fdpMsgInfoList.size())
        {
            if (m_bGotoTSRunThreadFdp)
            {
                m_bGotoTSRunThreadFdp = FALSE;
                Sleep(100);
            }
            cntx = (GOTO_TS_CNTX *)malloc(sizeof(GOTO_TS_CNTX));
            if (cntx)
            {
                GetFdpData(&fdp, 0);
                StrToTime(gotoStr, (TIME_INFO *)&fdp.time);
                cntx->pDlg = pMainDlg;
                cntx->time = fdp.time;
                strcpy_s(cntx->str, sizeof(cntx->str), "00000000");
                cntx->bHighlight = TRUE;
                m_bGotoTSRunThreadFdp = TRUE;
                AfxBeginThread(GotoTimeStampThreadForFdp, cntx, THREAD_PRIORITY_NORMAL);
            }
        }
    }
#if defined(PSASN1) //ASN.1 For PS
    else if (m_bPspSel)
    {
        if (0 < m_psLogInfoList.size())
        {
            if (m_bGotoTSRunThreadPsLog)
            {
                m_bGotoTSRunThreadPsLog = FALSE;
                Sleep(100);
            }
            cntx = (GOTO_TS_CNTX *)malloc(sizeof(GOTO_TS_CNTX));
            if (cntx)
            {
                m_psLogInfoList.get(&psp, 0);
                StrToTime(gotoStr, (TIME_INFO *)&psp.time);
                cntx->pDlg = pMainDlg;
                cntx->time = psp.time;
                strcpy_s(cntx->str, sizeof(cntx->str), "00000000");
                cntx->bHighlight = TRUE;
                m_bGotoTSRunThreadPsLog = TRUE;
                AfxBeginThread(GotoTimeStampThreadForPsLog, cntx, THREAD_PRIORITY_NORMAL);
            }
        }
    }
#endif
}

void CR2DDlg::OnBtnGoto() 
{
    m_dlgGoto.ShowWindow (SW_SHOW);
    m_dlgGoto.SetFocus ();
    m_dlgGoto.GetDlgItem(IDC_EDIT_GOTO_STR)->SetFocus ();    
}

#if defined(INC_BTN_COPY) // [LV]COPY
void CR2DDlg::OnBtnCopy() 
{
	Copy ();
}
#endif

#if defined(INC_OS_PROFILE) // [LV]PROFILE
void CR2DDlg::OnChkProfileView() 
{
	BOOL	chk = m_bProfileView;
	char	buff[128];
	int		size;
	
	size = sprintf (buff, "profile %s", chk?"on":"off");
	SendString (buff, size);	

    m_dlgVT100.ShowWindow ((m_bReportView||m_bProfileView)? SW_SHOW : SW_HIDE);        
}
#endif

void CR2DDlg::DisplayRs232BusLoad (UINT32 total, UINT32 dt)
{
	char buff[32];
	sprintf (buff, "%.2lf kbps", (double)total * 8.0 / (double)dt);
	GetDlgItem(IDC_LB_BUS_LOAD)->SetWindowText (buff);
}

void CR2DDlg::OnDestroy() 
{
    if (m_hSaveSema != INVALID_HANDLE_VALUE)
    {
        CloseHandle (m_hSaveSema);
    }
#if defined(INC_TERMINAL) // [LV]TERMINAL
    if (m_commTerm.m_hComm != INVALID_HANDLE_VALUE)
	{
		m_commTerm.StopMonitoring ();
		m_commTerm.PortClose (FALSE);
	}
#endif

    m_bScriptRun = FALSE;
    Sleep (10);
    
    OnBtnClose ();

    if (m_mdpMsgInfoList.m_bFileMode)
    {
        m_mdpMsgInfoList.close ();
        m_mdpMsgInfoBkList.close ();
        m_fdpMsgInfoList.close ();
        m_fdpMsgInfoBkList.close ();
    }

#if defined(PSASN1) //ASN.1 For PS
    if (NULL != m_psLogDataFile)
    {
        //m_psLogDataFile->ExitInstance ();
        m_psLogDataFile->PostThreadMessage (WM_QUIT, 0, 0);
    }

    if (m_psLogInfoList.m_bFileMode)
    {
        m_psLogInfoList.close ();
        m_psLogInfoBkList.close ();
    }
#endif

    if (m_fifo.buff_alloc_on)
    {
        os_pipe_close(&m_fifo);
    }
    
    GetWindowRect (&m_wndPosMain);
	SaveIni ();	
	CDialog::OnDestroy();	
}

void CR2DDlg::OnBtnFilter() 
{
	UINT iButtonID;
	UINT iButtonStyle;
	int  iButtonImage;

	m_dlgFilter.ShowWindow (SW_SHOW);
	//AfxMessageBox("[Filter] OnBtnFilter");
	m_wndToolBar.GetButtonInfo(14, iButtonID, iButtonStyle, iButtonImage);
	iButtonStyle = TBBS_CHECKED; // TBSTATE_ENABLED
	m_wndToolBar.SetButtonInfo(14, iButtonID, iButtonStyle, iButtonImage);

	m_dlgFilter.SetFocus ();
    m_dlgFilter.GetDlgItem(IDC_CBO_EDIT_FILTER_STRING)->SetFocus ();
}

BOOL CR2DDlg::CheckFilter (char *str)
{
	UINT32 i, len, pos;
    char   *ptr;
    UINT32 matchCnt = 0;
    BOOL   incMatch = FALSE, excMatch = FALSE;
	//AfxMessageBox("[Filter] CheckFilter");
	if (m_dlgFilter.m_fltStrCnt[0] == 0 &&
        m_dlgFilter.m_fltStrCnt[1] == 0)
	{
		return TRUE;
	}

    if (m_dlgFilter.m_fltStrCnt[0])
    {
        for (i = 0; i < m_dlgFilter.m_fltStrCnt[0] && i < MAX_FILTER_STR_LIST; i++)
    	{
    		if ((ptr = strstr (str, (LPCTSTR)m_dlgFilter.m_fltStrList[0][i])) != NULL)
    		{
                if (m_dlgFilter.m_bMatchWord)
                {
                    len = strlen (m_dlgFilter.m_fltStrList[0][i]);
                    pos = ptr - str;
                    if (!(
                        (pos == 0 && str[len] == ' ') || 
                        (pos && str[pos-1] == ' ' && (str[pos+len] == ' ' || str[pos+len] == 0))
                        ))
                    {
                        continue;
                    }
                }

                if (m_dlgFilter.m_bAndMode)
                {
                    matchCnt++;
                }
                else
                {
    			    incMatch = TRUE;
                    goto next;
                }
    		}
    	}
    	incMatch = matchCnt == m_dlgFilter.m_fltStrCnt[0];
    }
    else
    {
        incMatch = TRUE;
    }

next:;    
    matchCnt = 0;

    if (m_dlgFilter.m_fltStrCnt[1])
    {
        for (i = 0; i < m_dlgFilter.m_fltStrCnt[1] && i < MAX_FILTER_STR_LIST; i++)
        {
            if (strstr (str, (LPCTSTR)m_dlgFilter.m_fltStrList[1][i]) == NULL)
            {
                matchCnt++;
            }
        }
        excMatch = matchCnt == m_dlgFilter.m_fltStrCnt[1];
    }
    else
    {
        excMatch = TRUE;
    }

    return incMatch && excMatch;
}

#if defined(INC_TRIGGER) // [LV]TRIGGER
BOOL CR2DDlg::CheckTrigger (char *str)
{
	UINT32 i, len, pos;
    char   *ptr;

	if (m_dlgTrigger.m_trigStrCnt == 0)
	{
		return FALSE;
	}

	for (i = 0; i < m_dlgTrigger.m_trigStrCnt; i++)
	{
		if ((ptr = strstr (str, (LPCTSTR)m_dlgTrigger.m_trigStrList[i])) != NULL)
		{            
            if (m_dlgTrigger.m_bMatchWord)
            {
                len = strlen (m_dlgTrigger.m_trigStrList[i]);
                pos = ptr - str;
                if (!(
                    (pos == 0 && str[len] == ' ') || 
                    (pos && str[pos-1] == ' ' && (str[pos+len] == ' ' || str[pos+len] == 0))
                    ))
                {
                    continue;
                }
            }
            if (m_dlgTrigger.m_bModemAssert)
            {
                #define MODEM_ASSERT "debug assert"
                SendString (MODEM_ASSERT, sizeof (MODEM_ASSERT)-1);
            }            
            if (m_dlgTrigger.m_bSoundAlarm)
            {
                 m_dlgWaitOk.ShowWindow (SW_SHOW);
                 m_dlgWaitOk.PlayAlarm ();
            }
            if (m_dlgTrigger.m_bStopLogging)
            {               
                OnBtnClose ();
            }
			return TRUE;
		}
    }
	return FALSE;
}
#endif

void CR2DDlg::DoNowFiltering (void)
{
    UINT32 i, size;
    MDP_MSG_INFO mdp;
    FDP_MSG_INFO fdp;

    if (m_dlgFilter.m_bMdpFilter)
    {
        m_lstMdp.SetItemCount (0);        
        //m_mdpMsgInfoBkList = m_mdpMsgInfoList;
        m_mdpMsgInfoList.self_duplicate (&m_mdpMsgInfoBkList);
        if (!m_mdpMsgInfoBkList.m_bFileMode || !m_dlgFilter.m_bIndexMemory)
        {
            m_mdpMsgInfoList.reset ("f_mdp", sizeof (MDP_MSG_INFO));
        }
        else
        {
            m_mdpMsgInfoList.reset ("f_mdp", sizeof (UINT32));
            m_mdpMsgInfoList.SetFileMode ((LPCTSTR)m_appPath, "f_mdp", sizeof (UINT32), FALSE);
        }

        for (i = 0; m_dlgFilter.m_bRunThread; i++)
        {
            if (m_mdpMsgInfoBkList.size() <= i)
            {
                break;
            }
                
            m_mdpMsgInfoBkList.get (&mdp, i);
            
            if (CheckFilter (mdp.str))
            {
                if (!m_mdpMsgInfoBkList.m_bFileMode || !m_dlgFilter.m_bIndexMemory)
                {
                    m_mdpMsgInfoList.push_back (&mdp);
                }
                else
                {
                    m_mdpMsgInfoList.push_back (&i);
                }
            }
            
            size = m_mdpMsgInfoBkList.size();

            if (size)
            {
                m_filterProgress = i * 50 / size;
            }

            if (i >= size)
            {
                break;
            }            
        }
        m_lstMdp.SetItemCount (m_mdpMsgInfoList.size());
    }

    if (m_dlgFilter.m_bFdpFilter)
    {
        m_lstFdp.SetItemCount (0);
        //m_fdpMsgInfoBkList = m_fdpMsgInfoList;
        m_fdpMsgInfoList.self_duplicate (&m_fdpMsgInfoBkList);
        if (!m_fdpMsgInfoBkList.m_bFileMode || !m_dlgFilter.m_bIndexMemory)
        {
            m_fdpMsgInfoList.reset ("f_fdp", sizeof (FDP_MSG_INFO));
        }
        else
        {
            m_fdpMsgInfoList.reset ("f_fdp", sizeof (UINT32));
            m_fdpMsgInfoList.SetFileMode ((LPCTSTR)m_appPath, "f_fdp", sizeof (UINT32), FALSE);
        }

        for (i = 0; m_dlgFilter.m_bRunThread; i++)
        {
            if (m_fdpMsgInfoBkList.size() <= i)
            {
                break;
            }
            
            m_fdpMsgInfoBkList.get (&fdp, i);
            
            if (CheckFilter (fdp.str))
            {
                if (!m_fdpMsgInfoBkList.m_bFileMode || !m_dlgFilter.m_bIndexMemory)
                {
                    m_fdpMsgInfoList.push_back (&fdp);
                }
                else
                {
                    m_fdpMsgInfoList.push_back (&i);
                }
            }
            
            size = m_fdpMsgInfoBkList.size();
            
            if (size)
            {
                m_filterProgress = i * 50 / size + 50;
            }
            
            if (i >= size)
            {
                break;
            }
        }
        m_filterProgress = 100;
        m_lstFdp.SetItemCount (m_fdpMsgInfoList.size ());
    }
}

#if defined(INC_TRIGGER) // [LV]TRIGGER
void CR2DDlg::OnBtnTrigger() 
{
	m_dlgTrigger.ShowWindow (SW_SHOW);	
    m_dlgTrigger.SetFocus ();
    m_dlgTrigger.GetDlgItem(IDC_EDIT_TRIGGER_STRING)->SetFocus ();    
}
#endif
LRESULT CR2DDlg::OnMyDeviceChange(WPARAM wParam, LPARAM lParam)
{
	if (DBT_DEVICEARRIVAL == wParam || DBT_DEVICEREMOVECOMPLETE == wParam) 
    {
		PDEV_BROADCAST_HDR pHdr = (PDEV_BROADCAST_HDR)lParam;
		PDEV_BROADCAST_DEVICEINTERFACE pDevInf;
		PDEV_BROADCAST_HANDLE pDevHnd;
		PDEV_BROADCAST_OEM pDevOem;
		PDEV_BROADCAST_PORT pDevPort;
		PDEV_BROADCAST_VOLUME pDevVolume;
    
		switch( pHdr->dbch_devicetype ) 
        {
		case DBT_DEVTYP_DEVICEINTERFACE:
			pDevInf = (PDEV_BROADCAST_DEVICEINTERFACE)pHdr;
			if (m_bComCheck && wParam == DBT_DEVICEREMOVECOMPLETE /* 장치가 연결 해지되었을 때 */)
			{

				if (m_bConnCheck)
				{
					UpdateDevice(pDevInf, wParam);
				}
				else if (m_bComCheck)
				{
					SET_TB_ITEM(ID_TB_OPEN, 0);
					OnBtnClose();
					FindPort (SEARCH_ONE);
				}

				m_bDisConnection = ScanSerialCount();
			}

			if (m_bComCheck && wParam == DBT_DEVICEARRIVAL /* 장치가 연결되었을 때 */)
			{
                if(OldPortNumber && m_bConnCheck)
                {
                    int n = m_bDisConnection;
                    int m = 0;
					#define MAXCOUNT 100		
					int count = 0;
                    while (n >= m && count < MAXCOUNT)
                    {
                        Sleep(10);
                        m = ScanSerialCount();
						count++;
                    }
                    UpdateDevice(pDevInf, wParam);
				}
				else if(m_bComCheck)
				{
					SET_TB_ITEM(ID_TB_OPEN, 0);
					OnBtnClose();
					Sleep(10);
					FindPort (SEARCH_ONE);
				}
            }
			break;
			
		case DBT_DEVTYP_HANDLE:
			pDevHnd = (PDEV_BROADCAST_HANDLE)pHdr;
			break;
			
		case DBT_DEVTYP_OEM:
			pDevOem = (PDEV_BROADCAST_OEM)pHdr;
			break;
			
		case DBT_DEVTYP_PORT:
			pDevPort = (PDEV_BROADCAST_PORT)pHdr;
			break;
			
		case DBT_DEVTYP_VOLUME:
			pDevVolume = (PDEV_BROADCAST_VOLUME)pHdr;
			break;
		}
	}
	return 0;
}

#if defined(INC_GRAPH) // [LV]GRAPH
LRESULT CR2DDlg::OnCloseGraph(WPARAM wParam, LPARAM lParam)
{
    CDlgGraph *pDlg = (CDlgGraph *)lParam;
    vector <CDlgGraph *>::iterator iter;

    if (m_dlgGraphList.empty())
    {
        return 0;
    }

    iter = m_dlgGraphList.begin();
    while (iter != m_dlgGraphList.end())
    {
        if (*iter == pDlg)
        {
            pDlg->DestroyWindow ();
            iter = m_dlgGraphList.erase(iter);
            delete pDlg;
        }
        else
        {
            iter++;
        }
    }

    return 0;
}
#endif

#if defined(INC_MACRO) // [LV]MACRO
LRESULT CR2DDlg::OnCloseMacro(WPARAM wParam, LPARAM lParam)
{
    CDlgMacro *pDlg = (CDlgMacro *)lParam;
    vector <CDlgMacro *>::iterator iter;

    if (m_dlgMacroList.empty())
    {
        return 0;
    }

    iter = m_dlgMacroList.begin();
    while (iter != m_dlgMacroList.end())
    {
        if (*iter == pDlg)
        {
            pDlg->DestroyWindow ();
            iter = m_dlgMacroList.erase(iter);
            delete pDlg;
        }
        else
        {
            iter++;
        }
    }

    return 0;
}
#endif

#if defined(INC_GRAPH) // [LV]GRAPH
LRESULT CR2DDlg::OnCreateGraph (WPARAM wParam, LPARAM lParam)
{
    CDlgGraph *pDlg = (CDlgGraph *)lParam;

    if (lParam)
    {
        CreateGraph ((char*)lParam, TRUE);
    }
    else
    {
        CreateGraph ("<SCRIPT>", TRUE);
    }

    return 0;
}
#endif

LRESULT CR2DDlg::OnPortConnect (WPARAM wParam, LPARAM lParam)
{
    int port = (int)wParam;
    int baudrate = (int)lParam;

    if (m_bConnect)
    {
        return 0;
    }
    
    m_bConnect = TRUE;

    if (m_comm.PortOpen (port, baudrate))
    {
        m_comm.StartMonitoring (OM_DM, CM_SERIAL);
        SetControlEnable (FALSE);
        SetTimer (TIMER_ID_DISP_FILE_SIZE, 1000, NULL);
    }
    else
    {
        m_bConnect = FALSE;
    }

    return 0;
}

LRESULT CR2DDlg::OnPortDisconnect (WPARAM wParam, LPARAM lParam)
{
    if (!m_bConnect)
    {
        return 0;
    }

    KillTimer (TIMER_ID_DISP_FILE_SIZE);
    m_comm.StopMonitoring ();
    m_comm.PortClose (FALSE);
    SetControlEnable (TRUE);

    m_bConnect = FALSE;

    UpdateWindowCaption (_T(""));
    return 0;
}

void CR2DDlg::UpdateDevice (PDEV_BROADCAST_DEVICEINTERFACE pDevInf, WPARAM wParam)
{
    if (m_sockRemote.m_bConnect)
    {
        return;
    }
    
	ASSERT (lstrlen (pDevInf->dbcc_name) > 4);

	CString szDevId = pDevInf->dbcc_name + 4;
	szDevId.Replace(_T('#'), _T('\\'));
	szDevId.MakeUpper();

	if (szDevId.Find ("VID_0403") == -1 && !m_bConnCheck)
	{
		return;
	}

	if (m_comm.m_hComm != INVALID_HANDLE_VALUE)
	{
        SET_TB_ITEM (ID_TB_OPEN, 0);
		OnBtnClose ();
		if (FindPort (SEARCH_ONE))
		{
			OnBtnOpen ();
		}
	}
	else
	{
		if (m_bComCheck)
		{
			OnBtnClose();
			if (FindPort (SEARCH_ANY))
			{
				OnBtnOpen();
			}
		}
		else
		{
			FindPort (SEARCH_ONE);
		}
	}
}

#if defined(INC_FDP_MASK) // [LV]FDP
void CR2DDlg::OnBtnFdpMask() 
{
	//AfxMessageBox("[Filter] OnBtnFdpMask");
	m_dlgFdpMask.ShowWindow (SW_SHOW);
}
#endif

#if defined(INC_FDP_DESC) // [LV]FDP
void CR2DDlg::ChangeFdpSymToDesc (char *in, char *out)
{
    char    symbol[9];
    UINT32  i;

    for (i = 9; i < 9+8; i++)
    {
        if (in[i] == ' ')
        {
            break;
        }
        symbol[i-9] = in[i];
    }
    symbol[i-9] = 0;
    
    if (symbol[0])
    {
        char *desc = m_fdpDic.GetDescription (symbol);
                
        if (desc && desc[0])
        {
            char *ptr = out;            
            strncpy (out, in, 9);
            sprintf (&out[9], "%s %s", desc, &in[18]);
        }
        else
        {
            strcpy (out, in);
        }
    }
    else
    {
        out[0] = 0;
    }
}
#endif

void CR2DDlg::OnTbOpen() 
{
#if defined(INC_COM_CHECK)
#if defined(INC_COM_CHECK)
	m_bConnCheck = GET_ITEM(IDC_CONN_CHECK);
#endif
	if (m_bConnCheck)
	{
#if defined(INC_COM_CHECK)
		m_bComCheck = GET_ITEM(IDC_COM_CHECK);
#endif
		m_bComAutoConnection = TRUE;
		OldPortNumber = FALSE;
	}
	else
	{
#if defined(INC_COM_CHECK)
		m_bComCheck = GET_ITEM(IDC_COM_CHECK);
#endif
		m_bComAutoConnection = FALSE;
		OldPortNumber = FALSE;
	}
#endif

    if (!m_bConnect)
    {
        OnBtnOpen ();
    }
    else
    {
        OnBtnClose ();
    }

}

#if defined(INC_OFFSET) // [LV]OFFSET
void CR2DDlg::OnTbOffset() 
{
	OnBtnTimeOffset ();	
}
#endif

void CR2DDlg::OnTbLoad() 
{
    OnBtnLoad ();	
}

#if defined(INC_HEXDEC) // [LV]HEXDEC
void CR2DDlg::OnTbHexdec() 
{
    m_numViewMode = !m_numViewMode;	
    m_lstFdp.RedrawWindow();
}
#endif

void CR2DDlg::OnTbFind() 
{
	OnBtnFind ();	
}

void CR2DDlg::OnTbFilter() 
{
    OnBtnFilter ();
}

#if defined(INC_FDP_MASK) // [LV]FDP
void CR2DDlg::OnTbFdpmask() 
{
    OnBtnFdpMask ();
}
#endif

#if defined(INC_FDP_DESC) // [LV]FDP
void CR2DDlg::OnTbFdpDesc() 
{
    m_bViewFdpDesc = !m_bViewFdpDesc;
    m_lstFdp.RedrawWindow();
}
#endif

#if defined(INC_BTN_COPY) // [LV]COPY
void CR2DDlg::OnTbCopy() 
{
    OnBtnCopy ();
}
#endif

void CR2DDlg::OnTbClear() 
{
    OnBtnClear ();
}

void CR2DDlg::OnTbAutoscroll() 
{
	UINT iButtonID;
	UINT iButtonStyle;
	int  iButtonImage;

	//AfxMessageBox("[Filter] OnTbAutoscroll");
    m_bAutoScroll = !m_bAutoScroll;	
	if (m_bAutoScroll)
	{
		m_wndToolBar.GetButtonInfo(18, iButtonID, iButtonStyle, iButtonImage);
		iButtonStyle = TBBS_CHECKED; // TBSTATE_ENABLED
		m_wndToolBar.SetButtonInfo(18, iButtonID, iButtonStyle, iButtonImage);
#if defined(PSASN1) //ASN.1 For PS
#if !defined(PSLIGHT)
        m_dlgPsLog.m_chkScrollPs.SetCheck(BST_CHECKED);
#endif
#endif
    }
	else
	{
		m_wndToolBar.GetButtonInfo(18, iButtonID, iButtonStyle, iButtonImage);
		iButtonStyle = TBSTATE_ENABLED; // TBSTATE_ENABLED
		m_wndToolBar.SetButtonInfo(18, iButtonID, iButtonStyle, iButtonImage);
#if defined(PSASN1) //ASN.1 For PS
#if !defined(PSLIGHT)
        m_dlgPsLog.m_chkScrollPs.SetCheck(BST_UNCHECKED);
#endif
#endif
    }
}

#if defined(INC_TRIGGER) // [LV]TRIGGER
void CR2DDlg::OnTbTrigger() 
{
    OnBtnTrigger ();
}
#endif

void CR2DDlg::OnTbSave() 
{
    OnBtnSave ();
}

#if defined(INC_REPORT) // [LV]REPORT
void CR2DDlg::OnTbReport() 
{
    m_bReportView = !m_bReportView;	

    OnChkReportView ();
}
#endif

void CR2DDlg::OnTbPortScan() 
{
    FindPort (SEARCH_ONE);
}

#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
void CR2DDlg::OnTbOutdbgstring() 
{
    m_bOutDebug = !m_bOutDebug;
    m_dlgOutDebug.ShowWindow (m_bOutDebug ? SW_SHOW : SW_HIDE);
}
#endif

#if defined(INC_OS_PROFILE) // [LV]PROFILE
void CR2DDlg::OnTbOsProfile() 
{
    m_bProfileView = !m_bProfileView;

    OnChkProfileView ();	
}
#endif

BOOL CR2DDlg::OnToolTipText (UINT, NMHDR* pNMHDR, LRESULT* pResult)
{
    ASSERT(pNMHDR->code == TTN_NEEDTEXTA || pNMHDR->code == TTN_NEEDTEXTW);

    // if there is a top level routing frame then let it handle the message
    if (GetRoutingFrame() != NULL) return FALSE;

    // to be thorough we will need to handle UNICODE versions of the message also !!
    TOOLTIPTEXTA* pTTTA = (TOOLTIPTEXTA*)pNMHDR;
    TOOLTIPTEXTW* pTTTW = (TOOLTIPTEXTW*)pNMHDR;
    TCHAR szFullText[512];
    CString strTipText;
    UINT nID = pNMHDR->idFrom;

    if (pNMHDR->code == TTN_NEEDTEXTA && (pTTTA->uFlags & TTF_IDISHWND) ||
        pNMHDR->code == TTN_NEEDTEXTW && (pTTTW->uFlags & TTF_IDISHWND))
    {
        // idFrom is actually the HWND of the tool 
        nID = ::GetDlgCtrlID((HWND)nID);
    }

    if (nID != 0) // will be zero on a separator
    {
        AfxLoadString(nID, szFullText);
        strTipText=szFullText;

#ifndef _UNICODE
        if (pNMHDR->code == TTN_NEEDTEXTA)
        {
            lstrcpyn(pTTTA->szText, strTipText, sizeof(pTTTA->szText));
        }
        else
        {
            _mbstowcsz(pTTTW->szText, strTipText, sizeof(pTTTW->szText));
        }
#else
        if (pNMHDR->code == TTN_NEEDTEXTA)
        {
            _wcstombsz(pTTTA->szText, strTipText,sizeof(pTTTA->szText));
        }
        else
        {
            lstrcpyn(pTTTW->szText, strTipText, sizeof(pTTTW->szText));
        }
#endif

        *pResult = 0;

        // bring the tooltip window above other popup windows
        ::SetWindowPos(pNMHDR->hwndFrom, HWND_TOP, 0, 0, 0, 0,
            SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE|SWP_NOOWNERZORDER);
        
        return TRUE;
    }

    return FALSE;
}

#if defined(INC_TERMINAL) // [LV]TERMINAL
void CR2DDlg::RcvTermString (char *buff, int size)
{    
    static BOOL bPreCR = FALSE;
    int    i;
    char   data;

    if (m_dlgTerm.m_bBinMode)
    {
        char temp[TRM_MSG_SIZE];        
        temp[BIN_MODE_CODE_OFFSET] = (char)0xFF;

        while (size)
        {
            if (size > TRM_MSG_BIN_BUF_SIZE)
            {
                i = TRM_MSG_BIN_BUF_SIZE;
            }
            else
            {
                i = size;
            }
            temp[BIN_MODE_SIZE_OFFSET] = i;
            temp[BIN_MODE_DATA_OFFSET+i] = 0; /* null terminate for string print */
            memcpy (&temp[BIN_MODE_DATA_OFFSET], buff, i);
            buff += i;
            size -= i;
            m_dlgTerm.AddTermMsg (temp);
        }                
    }
    else
    {
        for (i = 0; i < size; i++)
        {
            data = buff[i];
            
            if (data == 0x08)    /* backspace */
            {
                if (m_inputCntx.wrPtr > 0)
                {
                    m_inputCntx.wrPtr--;
                }
            }
            else if (data == 0x0A || data == 0x0D)   /* newline */
            {
                if (buff[i] == 0x0D)
                {
                    bPreCR = TRUE;
                }
                else 
                {
                    if (bPreCR)
                    {
                        bPreCR = FALSE;
                        continue;
                    }
                }
                m_inputCntx.buff[m_inputCntx.wrPtr] = 0x00;
                m_inputCntx.wrPtr = 0;

                m_dlgTerm.AddTermMsg (m_inputCntx.buff);
            }
            else if (data >= ' ' && data < 128) /* valid character */
            {
                m_inputCntx.buff[m_inputCntx.wrPtr] = data;
                
                if (m_inputCntx.wrPtr < m_inputCntx.buffSize - 2)
                {
                    m_inputCntx.wrPtr++;
                }
                else
                {
                    m_inputCntx.buff[m_inputCntx.wrPtr+1] = 0x00;
                    m_inputCntx.wrPtr = 0;

                    m_dlgTerm.AddTermMsg (m_inputCntx.buff);                
                }
            }
        }
    }      
}   

void CR2DDlg::OnTbTerminal() 
{
    CString str;
    int     port;

    if (m_cboTermPort.GetCurSel () < 0)
    {
        return;
    }
    
    m_bTermView = !m_bTermView;

    if (m_bTermView)
    {
        pMainDlg->m_bWndOpenTerm = TRUE;
        m_dlgTerm.ShowWindow (SW_SHOW);
        m_dlgTerm.PostMessage (WM_SIZE, 0, 0);   
                
        m_cboTermPort.GetLBText (m_cboTermPort.GetCurSel (), str);
        port = atoi (str);

        if (m_commTerm.m_hComm == INVALID_HANDLE_VALUE)
        {
            int baudIdx = m_dlgTerm.m_cboBaudRate.GetCurSel ();
    	    if (m_commTerm.PortOpen(port, m_baudRateList[baudIdx]))
    	    {
                m_commTerm.StartMonitoring (OM_TERM, CM_SERIAL);    
    	    }
            else if(!m_bLoadLog)
            {
                AfxMessageBox ("Port Open Failed !!");
            }
        }
    }
    else
    {
        if (m_commTerm.m_hComm != INVALID_HANDLE_VALUE)
    	{
    		m_commTerm.StopMonitoring ();
    		m_commTerm.PortClose (FALSE);            
    	}
        m_dlgTerm.ShowWindow (SW_HIDE);                    
        pMainDlg->m_bWndOpenTerm = FALSE;
    }    
    m_bLoadLog = FALSE;
    SET_TB_ITEM (ID_TB_TERMINAL, m_commTerm.m_hComm != INVALID_HANDLE_VALUE);
}
#endif

void CR2DDlg::OnDropFiles (HDROP hdrop)
{
    char file[256];
    DragQueryFile (hdrop, 0, file, sizeof(file));

    if (strstr (file, ".adl") || 
        strstr (file, ".mdp") ||
        strstr (file, ".fdp") ||
#if defined(PSASN1) //ASN.1 For PS
        strstr (file, ".psp") ||
        strstr (file, ".db3") ||
#endif
        strstr (file, ".raw") ||
        strstr (file, ".trm") ||
        strstr (file, ".txt") ||
        strstr (file, ".doc") ||
        strstr (file, ".log"))
    {
        m_saveFileName = file;
        LogLoad (FALSE);
    }
    else if (strstr (file, ".bin"))
    {
        DispFwInfo (file);
    }
}

#if defined(INC_TIME_SYNC) // [LV]TIME_SYNC
void CR2DDlg::OnTbTimeSync() 
{
    m_bTimeSync = !m_bTimeSync;

    SET_TB_ITEM (ID_TB_TIME_SYNC, m_bTimeSync);

    if (m_bTimeSync)
    {
        SetTimer (TIMER_ID_TIME_SYNC, 200, NULL);
    }
    else
    {
        KillTimer (TIMER_ID_TIME_SYNC);
    }
}
#endif

#if defined(INC_SCRIPT) // [LV]SCRIPT
typedef enum
{
    SCR_CMD_WAIT,
    SCR_CMD_LOOP,
    SCR_CMD_LOOP_END,    
    SCR_CMD_SHELL,
    SCR_CMD_MAX
}
SCR_CMD_TYPE;

typedef struct
{
    SCR_CMD_TYPE    type;
    UINT32          param[4];
    char            shell[128];
}
SCRIPT_LIST;

static const char *cmdStr[] = { "WAIT", "LOOP", "ENDLOOP", "SHELL" };

BOOL AddScript (SCRIPT_LIST **pScrList, UINT32 maxNo, SCR_CMD_TYPE cmdType, UINT32 *param)
{
    SCRIPT_LIST *pList;
    UINT32      temp;
        
    if (*pScrList == NULL)
    {
        *pScrList = (SCRIPT_LIST*)malloc (sizeof (SCRIPT_LIST));
    }
    else
    {
        *pScrList = (SCRIPT_LIST*)realloc (*pScrList, sizeof (SCRIPT_LIST) * (maxNo+1));
    }

    if (*pScrList == NULL)
    {
        AfxMessageBox ("memory alloc failed !");
        return FALSE;
    }

    pList = *pScrList;
    pList = &pList[maxNo];

    pList->type = cmdType;
    switch (cmdType)
    {
    case SCR_CMD_WAIT:
        //DPRINT ("ADD: WAIT %d\n", param[0]);
        pList->param[0] = param[0]; /* delay time */
        break;
        
    case SCR_CMD_LOOP:
        //DPRINT ("ADD: LOOP id=%d count=%d\n", param[0], param[1]);
        pList->param[0] = param[0]; /* loop id */        
        pList->param[1] = param[1]; /* loop count */
        pList->param[2] = param[1]; /* loop count */        
        break;

    case SCR_CMD_LOOP_END:
        //DPRINT ("ADD: ENDLOOP id=%d\n", param[0]);
        pList->param[0] = param[0]; /* loop id */
        break;
                
    case SCR_CMD_SHELL:
        temp = strlen ((char*)param[0]);
        if(temp >= sizeof (pList->shell))
        {
            temp = sizeof (pList->shell) - 1;
        }
        pList->param[0] = temp;
        strncpy (pList->shell, (char*)param[0], temp);
        pList->shell[temp] = 0;
        
        //DPRINT ("ADD: SHELL = %s\n", pList->shell);
        break;
    }

    return TRUE;
}

UINT ScriptThread (LPVOID lparam)
{
    FILE    *fp;    
    char    buff[128], *ptr;   
    UINT32  i = 0, pc = 0;
    char    *name;
    char    *val;
    UINT32  param[2];
    UINT32  lineNo = 0;
    BOOL    bError = FALSE;
    UINT32  loopCntList[16][2];    
    SCRIPT_LIST *pScrList = NULL;
    
    if (pMainDlg->m_scriptFileName.Right(4) == ".dse")
    {
        pMainDlg->m_interp.loadAndRun ((char*)(LPCTSTR)pMainDlg->m_scriptFileName, 1);
        goto endthread;
    }
    else if (pMainDlg->m_scriptFileName.Right(4) == ".dsc")
    {
        picoc ((char*)(LPCTSTR)pMainDlg->m_scriptFileName, pMainDlg->m_argc, pMainDlg->m_argv);
        goto endthread;
    }

    if (!pMainDlg->m_bConnect)
    {
        AfxMessageBox ("Serial Port is not opened !!\n");
        goto endthread;
    }
    
    fp = fopen (pMainDlg->m_scriptFileName, "rb");
    
    if (!fp)
    {
        AfxMessageBox (pMainDlg->m_scriptFileName + " file open failed");
        return 0;
    }

    memset (loopCntList, 0x00, sizeof (loopCntList));    

    pMainDlg->ENA_TB_ITEM (ID_TB_SCRIPT, 0);

    while (!bError && pMainDlg->m_bConnect && !feof (fp))
    {
        if (fgets (buff, sizeof(buff), fp))
        {
            lineNo++;
            
            ptr = trimLeft (buff);
            trimRight (ptr);
            
            if (ptr[0] == 0 || ptr[0] == '#')
            {
                continue;
            }
            else if (!strncmp (ptr, "wait", 4))
            {
                name = strtok (ptr, " \x0d\x0a");
                val = strtok (NULL, " \x0d\x0a");

                if (val && isDigitString (val))
                {
                    param[0] = atoi (val);
                    bError = !AddScript (&pScrList, i, SCR_CMD_WAIT, param);
                    i++;
                    continue;                    
                }
                bError = TRUE;
                
            }
            else if (!strncmp (ptr, "loop", 4))
            {
                name = strtok (ptr, " \x0d\0x0a");
                val = strtok (NULL, " \x0d\0x0a");

                if (val && isDigitString (val))
                {
                    param[0] = atoi (val);
                    if (param[0] < 16)
                    {
                        loopCntList[param[0]][0] = i;
                        
                        val = strtok (NULL, " \x0d\0x0a");
                        if (val && isDigitString (val))
                        {
                            param[1] = atoi (val);                    
                            bError = !AddScript (&pScrList, i, SCR_CMD_LOOP, param);
                            i++;
                            continue;
                        }                        
                        else
                        {
                            AfxMessageBox ("There is no loop count value");
                        }
                    }                                        
                    else
                    {
                        AfxMessageBox ("Loop id must be 0~15 !");
                    }
                }       
                bError = TRUE;

            }
            else if (!strncmp (ptr, "endloop", 7))
            {
                name = strtok (ptr, " \x0d\0x0a");
                val = strtok (NULL, " \x0d\0x0a");
                
                if (val && isDigitString (val))
                {
                    param[0] = atoi (val);                    
                    if (param[0] < 16)
                    {
                        loopCntList[param[0]][1] = i;                    
                        bError = !AddScript (&pScrList, i, SCR_CMD_LOOP_END, param);
                        i++;
                        continue;
                    }
                    AfxMessageBox ("Loop id must be 0~15 !");
                }
                bError = TRUE;
            }
            else
            {
                param[0] = (UINT32)ptr;
                bError = !AddScript (&pScrList, i, SCR_CMD_SHELL, param);
                i++;                
            }            
        }
    }
    fclose (fp);

    if (!bError)
    {        
        while (pMainDlg->m_bScriptRun && pc < i && pMainDlg->m_bConnect)
        {
            SCRIPT_LIST *pList = &pScrList[pc];
            
            switch (pList->type)
            {
            case SCR_CMD_WAIT:
                Sleep (pList->param[0]);
                pc++;
                break;
                
            case SCR_CMD_LOOP:
                if (pList->param[2])
                {
                    pList->param[2]--;  /* decrease loop cnt */
                    pc++;
                    continue;
                }
                
                pList->param[2] = pList->param[1];  /* reset loop cnt */
                pc = loopCntList[pList->param[0]][1]+1;
                break;

            case SCR_CMD_LOOP_END:
                pc = loopCntList[pList->param[0]][0]; /* goto loop */
                break;
                
            case SCR_CMD_SHELL:
                pMainDlg->SendString (pList->shell, pList->param[0]);
                //pMainDlg->m_comm.WriteData ((UINT8*)pList->shell, pList->param[0]);
                //pMainDlg->m_comm.WriteBYTE (0x0d);  
                //Sleep (1);
                //DPRINT ("%s\n", pList->shell);
                pc++;
                break;
            }
            
            //DPRINT ("pc=%3d: cmd=%s, param1=%4d, param2=%4d, param3=%4d\n",  
            //    pc, cmdStr[pList->type], pList->param[0], pList->param[1], pList->param[2]);            
        }
    }
    else
    {
        sprintf (buff, "Line %d format error !", lineNo);
        AfxMessageBox (buff);
    }        
    
    if (pScrList)
    {
        free (pScrList);
    }

endthread:;
    //if (pMainDlg->m_bConnect)
    {
        pMainDlg->ENA_TB_ITEM (ID_TB_SCRIPT, 1);
    }
    
    pMainDlg->m_bScriptRun = FALSE;
    pMainDlg->m_hScrThread = NULL;
    
    return 0;
}

void CR2DDlg::OnTbScript() 
{
    char    szFilter[] = "AlphaDM Script file (*.ads,*.dse,*.dsc,*.txt)|*.ads;*.dse;*.dsc;*.txt||";

    if (m_scriptFileName == "")
    {
        CString appPath;
        m_scriptFileName = m_appPath +  "script\\*.ads;*.dse;*.dsc;*.txt";
    }
    
    CFileDialog fileDlg (TRUE, "dsc", m_scriptFileName, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

    if (IDOK == fileDlg.DoModal ())
    {
        m_scriptFileName = fileDlg.GetPathName ();        
    }
    else
    {
        return;
    }

    if(m_bScriptRun)
    {
        AddMdpMsg ("Now, script is running. so your request is canceled");
    }
    else
    {
        m_bScriptRun = TRUE;
        m_hScrThread = AfxBeginThread (ScriptThread,this,THREAD_PRIORITY_NORMAL);       	
    }
}
#endif

#if defined(INC_GRAPH) // [LV]GRAPH
void CR2DDlg::OnTbGraph() 
{
    CreateGraph (m_grpFdpSymbol, FALSE);
}
#endif

void CR2DDlg::OnRclickListFdp(NMHDR* pNMHDR, LRESULT* pResult) 
{
    char temp[sizeof(FDP_MSG_INFO)+4];
    char *str;    
    int itemid = m_lstFdp.GetSelectionMark ();

    if (itemid < 0)
    {
        return;
    }

    GetFdpData (temp, itemid);

    do 
    {
        /* time stamp */
        str = strtok (temp, " ");
        if (!str) return;

        /* string */
        str = strtok (NULL, " ");
        if (!str) return;
    }
    while (0);
    
    m_popupFdpString = str;

    CMenu menu;
    
    menu.CreatePopupMenu();
#if defined(INC_GRAPH) // [LV]GRAPH
    menu.AppendMenu (MF_STRING, ID_MENU_TO_GRAPH, "To Graph");
#endif
#if defined(INC_PLOT) // [LV]PLOT
    menu.AppendMenu (MF_STRING, ID_MENU_TO_PLOT, "To Plot");
#endif
#if defined(PSASN1) //ASN.1 For PS
#if !defined(PSLIGHT)
    menu.AppendMenu (MF_STRING, ID_MENU_TO_MEAS_PLOT, "To Cell Meas. Plot");
#endif
#endif
    menu.AppendMenu (MF_STRING, ID_MENU_TO_FIND, "To Find");
    menu.AppendMenu (MF_STRING, ID_MENU_TO_FILTER, "To Filter");        
#if defined(INC_TRIGGER) // [LV]TRIGGER
    menu.AppendMenu (MF_STRING, ID_MENU_TO_TRIGGER, "To Trigger");
#endif
#if defined(INC_OFFSET) // [LV]OFFSET
    menu.AppendMenu (MF_STRING, ID_MENU_CALC_OFFSET, "Calculate Offset");
#endif
        
    CPoint point;
    GetCursorPos(&point);
    
    menu.TrackPopupMenu (TPM_LEFTALIGN | TPM_TOPALIGN | TPM_LEFTBUTTON, point.x, point.y, this); 
	
	*pResult = 0;
}

void CR2DDlg::OnMenuToFind() 
{
    m_dlgFind.ShowWindow (SW_SHOW);
    m_dlgFind.GetDlgItem (IDC_EDIT_FIND_STR)->SetWindowText (m_popupFdpString);
    m_dlgFind.BringWindowToTop ();
}

#if defined(INC_GRAPH) // [LV]GRAPH
void CR2DDlg::CreateGraph (CString fdpStr, BOOL bAutoRealTime)
{
    CDlgGraph *dlg = new CDlgGraph;

    dlg->Create (CDlgGraph::IDD, this);
    dlg->ShowWindow (SW_SHOW);
    dlg->GetDlgItem (IDC_EDIT_FDP_SYMBOL)->SetWindowText (fdpStr);
    m_dlgGraphList.push_back(dlg);

    if (bAutoRealTime)
    {
        ((CButton*)dlg->GetDlgItem(IDC_CHK_REALTIME))->SetCheck(1);
        dlg->OnChkRealtime ();
    }
}

void CR2DDlg::OnMenuToGraph() 
{
    CreateGraph (m_popupFdpString, FALSE);
}
#endif

#if defined(INC_PLOT) // [LV]PLOT
void CR2DDlg::OnMenuToPlot()
{
    CDlgPlot *dlg = new CDlgPlot;

    dlg->Create (CDlgPlot::IDD, this);
    dlg->ShowWindow (SW_SHOW);
    dlg->SetDlgItemText (IDC_EDIT_SYMBOL, m_popupFdpString);

    m_dlgPlotList.push_back(dlg);    
}
#endif

#if defined(INC_TRIGGER) // [LV]TRIGGER
void CR2DDlg::OnMenuToTrigger() 
{
    m_dlgTrigger.ShowWindow (SW_SHOW);
    m_dlgTrigger.GetDlgItem (IDC_EDIT_TRIGGER_STRING)->SetWindowText (m_popupFdpString);
    m_dlgTrigger.BringWindowToTop ();
}
#endif

void CR2DDlg::OnMenuToFilter() 
{
    m_dlgFilter.ShowWindow (SW_SHOW);
	//AfxMessageBox("[Filter] OnMenuToFilter");
    m_dlgFilter.m_cboFilterString.SetCurSel (-1);    
    m_dlgFilter.GetDlgItem (IDC_CBO_EDIT_FILTER_STRING)->SetWindowText (m_popupFdpString);	
    m_dlgFilter.BringWindowToTop ();
}

#if defined(INC_OFFSET) // [LV]OFFSET
void CR2DDlg::OnMenuCalcOffset() 
{
    OnBtnTimeOffset ();	
}
#endif

#if defined(INC_MEM_DUMP) // [LV]DUMP
void CR2DDlg::OnTbDump() 
{
	m_dlgMemDump.ShowWindow (SW_SHOW);	
}
#endif

void CR2DDlg::OnClose() 
{
#if defined(INC_GRAPH) // [LV]GRAPH
    UINT32 i;

    for (i = 0; i < m_dlgGraphList.size(); i++)
    {
        m_dlgGraphList[i]->m_bDoPostProc = FALSE;
        m_dlgGraphList[i]->m_bDlgClosing = TRUE;
    }
#endif

    ToolPipeClose ();
	CDialog::OnClose();
}

int CR2DDlg::FindGraphFromFdpStr (char *fdpStr)
{
#if defined(INC_GRAPH) // [LV]GRAPH
    UINT32  i;
    CString dlgFdpStr;
	//UINT32  Temp = m_dlgGraphList.size();
    for (i = 0; i < m_dlgGraphList.size (); i++)
    {
        
		try {
			m_dlgGraphList[i]->GetDlgItem(IDC_EDIT_FDP_SYMBOL)->GetWindowText(dlgFdpStr);

			if (!strcmp(fdpStr, (LPCTSTR)dlgFdpStr))
			{
				return i;
			}
		}
		catch (CException* ex)
		{
			(void)ex;
			return -1;
		}
    }
#else
    (void)fdpStr;
#endif

    return -1;
}

#if defined(INC_EXCEL) // [LV]Excel
void CR2DDlg::OnTbExcel() 
{
    m_dlgExport.SetControlEnableForMDP (m_bMdpSel);
    m_dlgExport.ShowWindow (SW_SHOW);	
}
#endif

#if defined(INC_LMAC_TS) // [LV]LMAC_TIMESTAMP
void CR2DDlg::OnTbLmacTimestamp() 
{
    m_bLmacTimeStamp = !m_bLmacTimeStamp;  	
    SetLmacTimeStamp ();
}
#endif

#if defined(INC_EXPLORER) // [LV]FILE_EXPLORER 
void CR2DDlg::OnTbFileExplorer() 
{
    if (m_saveFileName == "")
    {        
        ShellExecute (NULL, "open", m_appPath, NULL, NULL, SW_SHOW);	
    }
    else
    {
        CString str = m_saveFileName;

        int nPos = str.ReverseFind('\\');
        if (nPos > 0)
        {
            str = str.Left(nPos+1);
        }        
        ShellExecute (NULL, "open", str, NULL, NULL, SW_SHOW);    
    }
}
#endif

void CR2DDlg::OnChkHighCapa() 
{
    BOOL flag = GET_ITEM (IDC_CHK_HIGH_CAPA);

    if (flag)
    {
        m_bLogFragment = FALSE;
        SET_ITEM (IDC_CHK_LOG_FRAGMENT, 0);
    }
    SET_ITEM_ENA (IDC_CHK_LOG_FRAGMENT, !flag);

    if ((0 < m_mdpMsgInfoList.size ())
        || (0 < m_fdpMsgInfoList.size ())
#if defined(PSASN1) //ASN.1 For PS
        || (0 < m_psLogInfoList.size ())
#endif
#if defined(INC_TERMINAL) // [LV]TERMINAL
        || (0 < m_dlgTerm.m_termMsgList.size ())
#endif
        )
    {
        OnBtnClear ();
    }

    m_mdpMsgInfoBkList.close ();
    m_fdpMsgInfoBkList.close ();
    m_mdpMsgInfoList.SetFileMode ((LPCTSTR)m_appPath, "mdp", sizeof (MDP_MSG_INFO), flag);
    m_fdpMsgInfoList.SetFileMode ((LPCTSTR)m_appPath, "fdp", sizeof (FDP_MSG_INFO), flag);
#if defined(PSASN1) //ASN.1 For PS
#if defined(PSLIGHT)
    SetPsLogFilter(CPsLogDlg::ShowAll);
#endif
    m_psLogInfoBkList.close ();
    m_psLogInfoList.SetFileMode ((LPCTSTR)m_appPath, "psp", sizeof (PSP_MSG_INFO), flag);
    if (NULL != m_psLogDataFile)
    {
        if (flag)
        {
            m_psLogDataFile->SetFileMode ((LPCTSTR)m_appPath, "db3", flag);
        }
        else
        {
            m_psLogDataFile->SetFileMode (_T(":memory:"), "db3", TRUE);
        }
    }
#if defined(PSLIGHT)
    m_dlgPsLog.m_filterMode = CPsLogDlg::OnlyAir;
    SetPsLogFilter(CPsLogDlg::OnlyAir);
#endif
#endif

    KillTimer (TIMER_ID_UPDATE);
    
    SetTimer (TIMER_ID_UPDATE, flag?300:100, NULL);
}


void CR2DDlg::OnSelchangeCboSpeed() 
{   
    //UpdateData (FALSE);
    
    if (m_comm.m_hComm != INVALID_HANDLE_VALUE)
    {
        char    str[128];
        DWORD   baud = m_baudRateList[m_cboSpeed.GetCurSel ()];
        int     size;
        
        size = sprintf (str, "uart baud %d", baud);
        SendString (str, size);
        Sleep (200);
        m_comm.SetCommPort (baud, 1);
    }
}

#if defined(INC_SAVE_LINE) // [LV]SAVE_LINE
void CR2DDlg::OnTbSaveLine() 
{
	m_dlgSaveLine.ShowWindow (SW_SHOW);	
}
#endif

void CR2DDlg::OnTbSimulConnect() 
{
    if (m_comMode == CM_PIPE)
    {
        m_comMode = CM_SERIAL;
        SET_TB_ITEM (ID_TB_SIMUL_CONNECT, FALSE);
        SET_TB_ITEM (ID_TB_TCP_CONNECT, FALSE);        
    }
    else
    {
        m_comMode = CM_PIPE;
        SET_TB_ITEM (ID_TB_SIMUL_CONNECT, TRUE);        
        SET_TB_ITEM (ID_TB_TCP_CONNECT, FALSE);        
    }
}

void CR2DDlg::OnTbFirmware() 
{
    char szFilter[] = "Alphabeam Firmware File (*.bin)|*.bin||";
    UINT8   *buff, *buff2 = NULL;
    UINT32  size, size2 = 0;
    FILE    *fp;
    CString tmpName;
        
    if (m_fwFileName == "")
    {
        CString appPath;
        m_fwFileName = m_appPath +  "*.bin";
    }
    
    CFileDialog fileDlg (TRUE, "bin", m_fwFileName, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

    if (IDOK == fileDlg.DoModal ())
    {
        m_fwFileName = fileDlg.GetPathName ();        
    }
    else
    {
        return;
    }

    if (m_bFwUpLteRfic)
    {
        tmpName = m_fwFileName.Left(m_fwFileName.GetLength()-8);
        m_fwFileName = tmpName + "data.bin";
    }
    
    fp = fopen (m_fwFileName, "rb");
    if (!fp)
    {
        AfxMessageBox ("File open error !!");
        return;
    }
    
    fseek (fp, 0, SEEK_END);
    size = ftell (fp);
    fseek (fp, 0, SEEK_SET);

    //DPRINT ("firmware size = %d\n", size);

    buff = (UINT8*)malloc (size+1024);
    if (!buff)
    {
        AfxMessageBox ("memory allocation failed !!");
        fclose (fp);
        return;
    }
        
    memset (buff, 0x00, size+1024);

    fread (buff, size, 1, fp);
    fclose (fp);

    if (m_bFwUpLteRfic)    
    {
        m_fwFileName = tmpName + "text.bin";
        
        fp = fopen (m_fwFileName, "rb");
        if (!fp)
        {
            AfxMessageBox ("File open error !!");
            free (buff);
            return;
        }
        
        fseek (fp, 0, SEEK_END);
        size2 = ftell (fp);
        fseek (fp, 0, SEEK_SET);
    
        //DPRINT ("firmware size = %d\n", size2);
    
        buff2 = (UINT8*)malloc (size2+1024);
        if (!buff2)
        {
            AfxMessageBox ("memory allocation failed !!");
            fclose (fp);
            free (buff);
            return;
        }
            
        memset (buff2, 0x00, size2+1024);
    
        fread (buff2, size2, 1, fp);
        fclose (fp);
    }

    m_xmodem.StartFirmwareDownload ("flash xmodem", buff, buff2, size, size2);
}

#if defined(INC_CHK_FWUP)
void CR2DDlg::OnChkFwupNopreset() 
{
	m_bFwUpNoPreset = GET_ITEM (IDC_CHK_FWUP_NOPRESET);
}

void CR2DDlg::OnChkFwupLterfic() 
{
	m_bFwUpLteRfic = GET_ITEM (IDC_CHK_FWUP_LTERFIC);        
}
#endif

LRESULT CR2DDlg::OnSocketControl(WPARAM wParam, LPARAM lParam)
{
    if (wParam == 1)
    {
        UINT32 *param = (UINT32*)lParam;

        if (m_sock.m_bConnect)
        {
            m_sock.Close ();    
        }
        Sleep (100);
        m_sock.Create ();
        m_sock.Connect ((char*)param[0], param[1]);
    }
    else if (wParam == 0)
    {
        m_sock.Close (); 
        Sleep (100);
    }
    if (wParam == 3)
    {
        UINT32 *param = (UINT32*)lParam;

        m_sockUdp.m_rxPort = param[1];
        m_sockUdp.m_txPort = param[2];
        
        if (!m_sockUdp.m_bConnect)
        {
            BOOL bTrue;
            extern void PlatformDbgPrintf(const char *Format, ...);
            
            m_sockUdp.m_bConnect = TRUE;
            m_sockUdp.Create (m_sockUdp.m_rxPort, SOCK_DGRAM);

            /* broadcast 허용 */
            bTrue = TRUE;
        	m_sockUdp.SetSockOpt (SO_BROADCAST, &bTrue, sizeof(BOOL), SOL_SOCKET); 
        }
        strcpy (m_sockUdp.m_IpAddr, (char*)param[0]);
    }
    else if (wParam == 2)
    {
        m_sockUdp.Close (); 
    }    
    else if (wParam == 4)
    {
        OnBtnClose ();
    }
    return 0;
}

#if defined(INC_READ_ELF) // [LV]ELF
void CR2DDlg::OnTbReadElf() 
{
    pMainDlg->m_bWndOpenElf = TRUE;    
    m_dlgElfSym.ShowWindow (SW_SHOW);	
    m_dlgListViewer.PostMessage (WM_SIZE, 0, 0);
}
#endif

#if defined(INC_NVM_ANAL) // [LV]NVM
void CR2DDlg::OnTbNvmAnal() 
{
    pMainDlg->m_bWndOpenNvm = TRUE;
    m_dlgNvmAnal.ShowWindow (SW_SHOW);	
}
#endif

BOOL CR2DDlg::IsInSplitBar (CPoint point)
{
    CRect rc;
    POINT MousePosition = point;
    
    m_splitBar.GetWindowRect (&rc);
    ScreenToClient (&rc);
    
    return PtInRect(&rc, MousePosition); 
}

void CR2DDlg::OnMouseMove(UINT nFlags, CPoint point) 
{
    HCURSOR hcur = NULL;

    if (IsInSplitBar (point))
	{
		hcur = AfxGetApp()->LoadStandardCursor (IDC_SIZEWE);		        
	}	
	else
	{			
       hcur = AfxGetApp()->LoadStandardCursor (IDC_ARROW);	
	}	
    SetCursor(hcur);

    if (m_bLBtnDown)
    {
        UINT32 dx = point.x - m_posSplitBar.x;
        CRect  rc;

        if (dx)
        {
            m_posSplitBar = point;
            m_mdpWndSzMargin += dx;
            m_splitBar.GetWindowRect(&rc);
            ScreenToClient (&rc);
            rc.left += dx;
            rc.right += dx;                
            m_splitBar.MoveWindow(&rc);                

            OnSizing ();                
        }
    }    
   
	CDialog::OnMouseMove(nFlags, point);
}

void CR2DDlg::OnLButtonDown(UINT nFlags, CPoint point) 
{    
    if (IsInSplitBar (point))
    {
        SetCapture ();        
	    m_bLBtnDown = TRUE;
        m_posSplitBar = point;
    }
	
	CDialog::OnLButtonDown(nFlags, point);
}

void CR2DDlg::OnLButtonUp(UINT nFlags, CPoint point) 
{
    if (m_bLBtnDown)
    {
        ReleaseCapture ();
    }
 	m_bLBtnDown = FALSE;
    	
	CDialog::OnLButtonUp(nFlags, point);
}

#if defined(INC_MACRO) // [LV]MACRO
void CR2DDlg::OnTbMacro() 
{
    CDlgMacro *dlg = new CDlgMacro;

    dlg->Create (CDlgMacro::IDD, this);
    dlg->ShowWindow (SW_SHOW);

    m_dlgMacroList.push_back (dlg);
}
#endif

#if defined(INC_PLOT) // [LV]PLOT
void CR2DDlg::OnTbPlot() 
{
    CDlgPlot *dlg = new CDlgPlot;

    dlg->Create (CDlgPlot::IDD, this);
    dlg->ShowWindow (SW_SHOW);

    m_dlgPlotList.push_back(dlg);
}

LRESULT CR2DDlg::OnAddPlotFromInterp (WPARAM wParam, LPARAM lParam)
{
    long        *param = (long*)lParam;
    char        *windName = (char*)param[0];
    char        *plotName = (char*)param[1];
    double      *x = (double*)param[2];
    double      *y = (double*)param[3]; 
    UINT32      size = param[4];
    UINT32      i;
    CDlgPlot    *pDlg = NULL;
    char        buff[128];

    for (i = 0; i < m_dlgPlotList.size (); i++)
    {
        ((CButton*)m_dlgPlotList[i]->GetDlgItem (IDC_EDIT_SYMBOL))->GetWindowText (buff, sizeof (buff));
        if (!strcmp (windName, buff))
        {
            pDlg = m_dlgPlotList[i];
            break;
        }
    }
    if (!pDlg)
    {
        pDlg = new CDlgPlot;
        pDlg->Create (CDlgPlot::IDD, this);
        m_dlgPlotList.push_back(pDlg);
    }
    pDlg->AddPlotForInterpreter (windName, plotName, x, y, size);
    pDlg->ShowWindow (SW_SHOW);        
    return 0;
}

LRESULT CR2DDlg::OnClearPlotFromInterp (WPARAM wParam, LPARAM lParam)
{
    UINT32      i;
    CDlgPlot    *pDlg = NULL;
    char        buff[128];
    
    for (i = 0; i < m_dlgPlotList.size (); i++)
    {
        ((CButton*)m_dlgPlotList[i]->GetDlgItem (IDC_EDIT_SYMBOL))->GetWindowText (buff, sizeof (buff));
        if (!strcmp ((char*)lParam, buff))
        {
            pDlg = m_dlgPlotList[i];
        }
    }

    if (pDlg)
    {
        pDlg->m_LinePlot.Clear ();
        pDlg->m_colorIdx = 0;
        pDlg->EnablePlotVisibleControl ();
    }
    return 0;
}

LRESULT CR2DDlg::OnClosePlot(WPARAM wParam, LPARAM lParam)
{
    CDlgPlot *pDlg = (CDlgPlot *)lParam;
    vector <CDlgPlot *>::iterator iter;

    if (m_dlgPlotList.empty())
    {
        return 0;
    }

    iter = m_dlgPlotList.begin();
    while (iter != m_dlgPlotList.end())
    {
        if (*iter == pDlg)
        {
            pDlg->m_LinePlot.Clear ();
            pDlg->DestroyWindow ();
            iter = m_dlgPlotList.erase(iter);
            delete pDlg;
        }
        else
        {
            iter++;
        }
    }

    return 0;
}
#endif

void CR2DDlg::OnChkUtf8() 
{
	m_bUTF8 = GET_ITEM (IDC_CHK_UTF8);	
}

void CR2DDlg::OnTbTcpConnect() 
{
    if (m_comMode == CM_TCP)
    {
        m_comMode = CM_SERIAL;
        SET_TB_ITEM (ID_TB_SIMUL_CONNECT, FALSE);
        SET_TB_ITEM (ID_TB_TCP_CONNECT, FALSE);           
    }
    else
    {
        SET_TB_ITEM (ID_TB_TCP_CONNECT, TRUE);
        SET_TB_ITEM (ID_TB_SIMUL_CONNECT, FALSE);        
        m_comMode = CM_TCP;
        m_dlgTcpSvrInf.ShowWindow (SW_SHOW);
    }
}


void CR2DDlg::OnTbThemeColor() 
{
    m_theme =  m_theme == THM_WHITE ? THM_BLACK : THM_WHITE;
    m_lstMdp.Invalidate ();
    m_lstFdp.Invalidate ();
#if defined(PSASN1) //ASN.1 For PS
    m_dlgPsLog.ThemeColor ();
#endif
}



void ProcessWindowMessage()
{
	MSG msg;

	while (::PeekMessage(&msg, NULL, NULL, NULL, PM_REMOVE))
	{
		::SendMessage(msg.hwnd, msg.message, msg.wParam, msg.lParam);
	}
}

#if defined(PSASN1) //ASN.1 For PS
void CR2DDlg::OnTbPsLogButton()
{
    if (!m_dlgPsLog.IsWindowVisible())
    {
        m_dlgPsLog.ShowWindow(SW_SHOW);
    }
    else
    {
        m_dlgPsLog.ShowWindow(SW_HIDE);
    }
}

#if !defined(PSLIGHT)
void CR2DDlg::OnTbMeasPlot() 
{
    CDlgMeasPlot *dlg = new CDlgMeasPlot;

    dlg->Create (CDlgMeasPlot::IDD, this);
    dlg->ShowWindow (SW_SHOW);

    m_dlgMeasPlotList.push_back(dlg);
}

void CR2DDlg::OnMenuToMeasPlot()
{
    CDlgMeasPlot *dlg = new CDlgMeasPlot;

    dlg->Create (CDlgMeasPlot::IDD, this);
    dlg->ShowWindow (SW_SHOW);
    dlg->SetDlgItemText (IDC_EDIT_SYMBOL, m_popupFdpString);

    m_dlgMeasPlotList.push_back(dlg);
}

LRESULT CR2DDlg::OnAddMeasPlotFromInterp (WPARAM wParam, LPARAM lParam)
{
    long        *param = (long*)lParam;
    char        *windName = (char*)param[0];
    char        *plotName = (char*)param[1];
    double      *x = (double*)param[2];
    double      *y = (double*)param[3]; 
    UINT32      size = param[4];
    UINT32      i;
    CDlgMeasPlot    *pDlg = NULL;
    char        buff[128];

    for (i = 0; i < m_dlgMeasPlotList.size (); i++)
    {
        ((CButton*)m_dlgMeasPlotList[i]->GetDlgItem (IDC_EDIT_SYMBOL))->GetWindowText (buff, sizeof (buff));
        if (!strcmp (windName, buff))
        {
            pDlg = m_dlgMeasPlotList[i];
            break;
        }
    }
    if (!pDlg)
    {
        pDlg = new CDlgMeasPlot;
        pDlg->Create (CDlgMeasPlot::IDD, this);
        m_dlgMeasPlotList.push_back(pDlg);
    }
    pDlg->AddPlotForInterpreter (windName, plotName, x, y, size);
    pDlg->ShowWindow (SW_SHOW);
    return 0;
}

LRESULT CR2DDlg::OnClearMeasPlotFromInterp (WPARAM wParam, LPARAM lParam)
{
    UINT32      i;
    CDlgMeasPlot    *pDlg = NULL;
    char        buff[128];
    
    for (i = 0; i < m_dlgMeasPlotList.size (); i++)
    {
        ((CButton*)m_dlgMeasPlotList[i]->GetDlgItem (IDC_EDIT_SYMBOL))->GetWindowText (buff, sizeof (buff));
        if (!strcmp ((char*)lParam, buff))
        {
            pDlg = m_dlgMeasPlotList[i];
        }
    }

    if (pDlg)
    {
        pDlg->m_LinePlot.Clear ();
        pDlg->m_colorIdx = 0;
        pDlg->EnablePlotVisibleControl ();
    }
    return 0;
}

LRESULT CR2DDlg::OnCloseMeasPlot(WPARAM wParam, LPARAM lParam)
{
    CDlgMeasPlot *pDlg = (CDlgMeasPlot *)lParam;
    vector <CDlgMeasPlot *>::iterator iter;

    if (m_dlgMeasPlotList.empty())
    {
        return 0;
    }

    iter = m_dlgMeasPlotList.begin();
    while (iter != m_dlgMeasPlotList.end())
    {
        if (*iter == pDlg)
        {
            pDlg->m_LinePlot.Clear ();
            pDlg->DestroyWindow ();
            iter = m_dlgMeasPlotList.erase(iter);
            delete pDlg;
        }
        else
        {
            iter++;
        }
    }

    return 0;
}
#endif // !defined(PSLIGHT)

void CR2DDlg::OnTbAtCommand()
{
    if (!m_dlgAtCommand.IsWindowVisible())
    {
        m_dlgAtCommand.ShowWindow(SW_SHOW);
        m_dlgAtCommand.SetFocus();
    }
    else
    {
        m_dlgAtCommand.ShowWindow(SW_HIDE);
    }
}

void CR2DDlg::OnTbUeStatus()
{
    if (!m_dlgUeStatus.IsWindowVisible())
    {
        m_dlgUeStatus.ShowWindow(SW_SHOW);
    }
    else
    {
        m_dlgUeStatus.ShowWindow(SW_HIDE);
    }
}
#endif // defined(PSASN1)

#if defined(INC_WIRESHARK) // [LV]LMAC_WIRE
void CR2DDlg::OnTbWireshark() 
{
    m_dlgWiresharkOpt.ShowWindow (SW_SHOW);
}
#endif

void CR2DDlg::OnStnClickedSplitBar()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
}

#if defined(MACCHECK)
#include "CLICDialog.h"
void CR2DDlg::OnBnClickedButton1()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	CLICDialog *pDlg = new CLICDialog;
	pDlg->Create(IDD_DIALOG1);
	pDlg->ShowWindow(SW_SHOW);

}
#endif

void CR2DDlg::ClickStateClear(void)
{
	//extern CToolBar m_wndToolBar;
	//extern CDlgFilter m_dlgFilter;
	UINT iButtonID;
	UINT iButtonStyle;
	int  iButtonImage;

	m_dlgFilter.ShowWindow(SW_SHOW);
	m_wndToolBar.GetButtonInfo(14, iButtonID, iButtonStyle, iButtonImage);
	iButtonStyle = TBSTATE_ENABLED; // TBSTATE_ENABLED
	m_wndToolBar.SetButtonInfo(14, iButtonID, iButtonStyle, iButtonImage);
}

void CR2DDlg::OnAccelerator32828()
{
	// TODO: 여기에 명령 처리기 코드를 추가합니다.
	//AfxMessageBox("[Filter] OnAccelerator32828");
}

void CR2DDlg::OnAccelerator32831()
{
	// TODO: 여기에 명령 처리기 코드를 추가합니다.
	//AfxMessageBox("[Filter] OnAccelerator32828");
}


void CR2DDlg::OnLvnItemchangedListMdp(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	*pResult = 0;
}


void CR2DDlg::OnIdrAccelerator1()
{
	AfxMessageBox("[Filter] OnAccelerator32828");
	// TODO: 여기에 명령 처리기 코드를 추가합니다.
}


void CR2DDlg::OnDevModeChange(LPTSTR lpDeviceName)
{
	CDialog::OnDevModeChange(lpDeviceName);

	// TODO: 여기에 메시지 처리기 코드를 추가합니다.
}


void CR2DDlg::OnCbnSelchangeCboPort()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
}

#if defined(INC_COM_CHECK)
void CR2DDlg::OnBnClickedComCheck()
{
#if defined(INC_COM_CHECK)
	m_bComCheck = GET_ITEM(IDC_COM_CHECK);
#endif
	if (m_bComCheck)
	{
		m_CConnCheck.ShowWindow(SW_SHOW);
		m_bComAutoConnection	= FALSE;
		OldPortNumber			= FALSE;
		m_bConnCheck			= FALSE;
		m_CConnCheck.SetCheck(FALSE);
	}
	else
	{
		m_CConnCheck.ShowWindow(SW_HIDE);
		m_bComAutoConnection	= FALSE;
		OldPortNumber			= FALSE;
		m_bConnCheck			= FALSE;
		m_CConnCheck.SetCheck(FALSE);
	}
}
#endif

void CR2DDlg::OnLvnItemchangedListFdp(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	*pResult = 0;
}


void CAboutDlg::OnBnClickedOk()
{
#if defined(SHOWLICENSE)
    if (NULL != m_pLicDlg)
    {
        delete m_pLicDlg;
    }
#endif
	CDialog::OnOK();
}


void CAboutDlg::OnClose()
{
#if defined(SHOWLICENSE)
    if (NULL != m_pLicDlg)
    {
        delete m_pLicDlg;
    }
#endif
	CDialog::OnClose();
}

#if defined(SHOWLICENSE)
void CAboutDlg::OnBnClickedLicense()
{
    if (NULL != m_pLicDlg)
    {
        m_pLicDlg->ShowWindow(SW_SHOW);
    }
}
#endif

BOOL CAboutDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

    CWnd *verText = GetDlgItem(IDC_ABOUT_VERSION);
    if (NULL != verText)
    {
        CString caption(CAPTIONNAME);
        int pos = caption.Find(_T("AlphaDM"));
        if (0 <= pos)
        {
            verText->SetWindowText(caption.Mid(pos));
        }
        else
        {
            verText->SetWindowText(caption);
        }
    }

#if defined(SHOWLICENSE)
    if (NULL == m_pLicDlg)
    {
        m_pLicDlg = new License;
        if (NULL != m_pLicDlg)
        {
            m_pLicDlg->Create(IDD_DLG_LICENSE);
        }
    }
	GetDlgItem(IDC_LICENSE)->ShowWindow(SW_SHOW);
#else
	GetDlgItem(IDC_LICENSE)->ShowWindow(SW_HIDE);
#endif
	return TRUE;  // return TRUE unless you set the focus to a control
				  // 예외: OCX 속성 페이지는 FALSE를 반환해야 합니다.
}

#if defined(INC_COM_CHECK)
void CR2DDlg::OnBnClickedConnCheck()
{
	m_bComAutoConnection = TRUE;
	OldPortNumber = FALSE;
#if defined(INC_COM_CHECK)
	m_bConnCheck = GET_ITEM(IDC_CONN_CHECK);
#endif
}
#endif

void CR2DDlg::OnBnClickedChkLogFragment()
{
    m_bLogFragment = GET_ITEM(IDC_CHK_LOG_FRAGMENT);
    
    if (m_bLogFragment)
    {
        char    szFilter[] = "AlphaDM Log file(*.mdp)|*.mdp||";

        CFileDialog fileDlg (FALSE, NULL, m_saveFileName, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

        if (IDOK == fileDlg.DoModal ())
        {
            m_saveFileName = fileDlg.GetPathName ();
        }
        else
        {
            CTime ti = CTime::GetCurrentTime();
            m_saveFileName.Format ("%salpha_%02d%02d_%02d%02d%02d", 
                m_appPath, ti.GetMonth(), ti.GetDay(), ti.GetHour(), ti.GetMinute(),ti.GetSecond()); 
        }
        m_logFragCnt = 1;
    }
}

#if defined(PSASN1) //ASN.1 For PS
// add a PS log to the file vector
void CR2DDlg::AddPsLog(UINT32 dataSize, UINT8 *data, UINT8 frameType, UINT32 frameIdx, UINT32 frameTime)
{
    PSP_MSG_INFO psp;
    if (0 == dataSize || NULL == data)
        return;

    // save raw data
    if (NULL != m_psLogDataFile)
    {
        if (!m_psLogDataFile->AddTail(dataSize, data))
        {
            return;
        }
    }

    // fill message information
    if (!pslogtitle(dataSize, data, frameType, frameIdx, frameTime, psp.str, sizeof(psp.str)))
    {
        return;
    }
    SetTime(&psp.time);
    memcpy_s(psp.hdr, sizeof(psp.hdr), &data[4], (sizeof(psp.hdr) <= dataSize - 4) ? sizeof(psp.hdr) : dataSize - 4);
    memcpy_s(psp.ftr, sizeof(psp.ftr), &data[dataSize - sizeof(psp.ftr)], sizeof(psp.ftr));
    if (strlen(psp.str) < sizeof(psp.str))
    {
        memset(&psp.str[strlen(psp.str)], 0, sizeof(psp.str) - strlen(psp.str));
    }
    else
    {
        psp.str[sizeof(psp.str) - 1] = '\0';
    }

    UINT32 oldStartIdx, newStartIdx;
    PSP_MSG_INFO psp0;

    // add to the list or the filtered list
    EnterCriticalSection(&m_csPsLogFilter);
    if (m_bLogFragment)
    {
        LogFragment();
    }

    if (CPsLogDlg::ShowAll != m_dlgPsLog.m_filterMode)
    {
        oldStartIdx = m_psLogInfoBkList.m_startIdx;
        m_psLogInfoBkList.push_back(&psp);
        newStartIdx = m_psLogInfoBkList.m_startIdx;
        if (m_dlgPsLog.CheckFilter(psp.str))
        {
            m_psLogInfoList.push_back(&psp);
        }
        if (newStartIdx != oldStartIdx)
        {
            m_psLogInfoBkList.get(&psp0, 0);
        }
    }
    else
    {
        oldStartIdx = m_psLogInfoList.m_startIdx;
        m_psLogInfoList.push_back(&psp);
        newStartIdx = m_psLogInfoList.m_startIdx;
        if (newStartIdx != oldStartIdx)
        {
            m_psLogInfoList.get(&psp0, 0);
        }
    }
    LeaveCriticalSection(&m_csPsLogFilter);

    if (newStartIdx != oldStartIdx)
    {
        m_psLogDataFile->RemoveUntil(sizeof(psp0.hdr), psp0.hdr, sizeof(psp0.ftr), psp0.ftr);
    }
}

// set 'buff' as text string of the PS log
void CR2DDlg::GetPsLogString(UINT32 idx, char *buff, UINT32 size)
{
    PSP_MSG_INFO psp;
    if (NULL == buff || 0 == size)
        return;
    if (0 < m_psLogInfoList.size())
    {
        m_psLogInfoList.get(&psp, idx);
    }
    strncpy_s(buff, size, psp.str, _TRUNCATE);
}

// set filter to the PS log
void CR2DDlg::SetPsLogFilter(UINT8 filter)
{
    UINT32 i;
    UINT8 prevFilter = m_psLogFilterMode;
    PSP_MSG_INFO psp;
    EnterCriticalSection(&m_csPsLogFilter);
    switch (filter)
    {
    case CPsLogDlg::ShowAll:
        if (filter == prevFilter)
            break;
        m_psLogInfoList.close();
        m_psLogInfoBkList.self_duplicate(&m_psLogInfoList);
        memset(&m_psLogInfoBkList, 0, sizeof(m_psLogInfoBkList));
        break;
    case CPsLogDlg::OnlyAir:
        switch (prevFilter)
        {
        case CPsLogDlg::ShowAll:
            m_psLogInfoList.self_duplicate(&m_psLogInfoBkList);
            m_psLogInfoList.reset("f_psp", sizeof(PSP_MSG_INFO));
            for (i = 0; i < m_psLogInfoBkList.size(); i++)
            {
                m_psLogInfoBkList.get(&psp, i);
                if (m_dlgPsLog.CheckFilter(psp.str))
                {
                    m_psLogInfoList.push_back(&psp);
                }
            }
            break;
        case CPsLogDlg::TextMatch:
            m_psLogInfoList.close();
            m_psLogInfoBkList.self_duplicate(&m_psLogInfoList);
            m_psLogInfoList.reset("f_psp", sizeof(PSP_MSG_INFO));
            for (i = 0; i < m_psLogInfoBkList.size(); i++)
            {
                m_psLogInfoBkList.get(&psp, i);
                if (m_dlgPsLog.CheckFilter(psp.str))
                {
                    m_psLogInfoList.push_back(&psp);
                }
            }
            break;
        default:
            break;
        }
        break;
    case CPsLogDlg::TextMatch:
        switch (prevFilter)
        {
        case CPsLogDlg::ShowAll:
            m_psLogInfoList.self_duplicate(&m_psLogInfoBkList);
            m_psLogInfoList.reset("f_psp", sizeof(PSP_MSG_INFO));
            for (i = 0; i < m_psLogInfoBkList.size(); i++)
            {
                m_psLogInfoBkList.get(&psp, i);
                if (m_dlgPsLog.CheckFilter(psp.str))
                {
                    m_psLogInfoList.push_back(&psp);
                }
            }
            break;
        case CPsLogDlg::OnlyAir:
        case CPsLogDlg::TextMatch:
            m_psLogInfoList.close();
            m_psLogInfoBkList.self_duplicate(&m_psLogInfoList);
            m_psLogInfoList.reset("f_psp", sizeof(PSP_MSG_INFO));
            for (i = 0; i < m_psLogInfoBkList.size(); i++)
            {
                m_psLogInfoBkList.get(&psp, i);
                if (m_dlgPsLog.CheckFilter(psp.str))
                {
                    m_psLogInfoList.push_back(&psp);
                }
            }
            break;
        default:
            break;
        }
        break;
    default:
        break;
    }
    m_psLogFilterMode = filter;
    LeaveCriticalSection(&m_csPsLogFilter);
}

// request the update of PS log detail
void CR2DDlg::RequestPsLogDetail(UINT32 idx)
{
    PSP_MSG_INFO psp;
    if (0 < m_psLogInfoList.size() && NULL != m_psLogDataFile)
    {
        if (!m_psLogInfoList.get(&psp, idx))
        {
            return;
        }
        if (!m_psLogDataFile->GetData(&psp, idx, (m_psLogInfoList.size() - 1),
                (CPsLogDlg::ShowAll != m_dlgPsLog.m_filterMode)))
        {
            return;
        }
    }
}

// update the PS log detail
void CR2DDlg::UpdatePsLogDetail(UINT32 dataSize, UINT8 *data)
{
#define MAX_TEXT_SIZE   (64 * 1024)     // 64KB
    char *text;
    int textSize;
    if (0 == dataSize || NULL == data)
    {
        return;
    }
    text = new char[MAX_TEXT_SIZE];
    if (NULL == text)
    {
        TRACE(_T("Malloc error at '%s'\n"), _T("CR2DDlg::UpdatePsLogDetail"));
        return;
    }
    textSize = pslogtext(dataSize, data, text, MAX_TEXT_SIZE);
    if (0 == textSize)
    {
        return;
    }
    m_dlgPsLog.PostMessage(PSLOG_POST_TEXT, (WPARAM)textSize, (LPARAM)text);
}

// get near range from backup ps log for the designated timestamp
void CR2DDlg::GetNearRangeFromBackupPsLog(UINT32 targetTime, UINT32 *minIdx, UINT32 *maxIdx)
{
#define MAX_LOOP_CNT    (10)
    int             i;
    UINT32          min;
    UINT32          max;
    UINT32          mid;
    UINT32          midTime;
    PSP_MSG_INFO    psp;
    UINT32          cnt;
    UINT32          part;

    cnt = m_psLogInfoBkList.size();
    min = 0;
    if (0 < cnt)
    {
        max = (UINT32)(cnt - 1);
    }
    else
    {
        max = 0;
    }

    for (i = 0; i < MAX_LOOP_CNT; i++)
    {
        mid = (UINT32)((min + max) / 2);
        m_psLogInfoBkList.get(&psp, mid);
        midTime = psp.time;

        if ((max - min) <= 1)
        {
            break;
        }
        else if (targetTime < midTime)
        {
            max = mid;
        }
        else if (midTime < targetTime)
        {
            min = mid;
        }
        else
        {
            break;
        }
    }

    if (midTime == targetTime)
    {
        if (20 <= cnt)
        {
            part = (UINT32)(cnt / 20);
        }
        else
        {
            part = 1;
        }
        if (minIdx)
        {
            if (part <= min)
            {
                *minIdx = (UINT32)(min - part);
            }
            else
            {
                *minIdx = 0;
            }
        }
        if (maxIdx)
        {
            if ((max + part) < cnt)
            {
                *maxIdx = (UINT32)(max + part);
            }
            else
            {
                *maxIdx = (UINT32)(cnt - 1);
            }
        }
    }
    else
    {
        if (minIdx)
        {
            *minIdx = min;
        }
        if (maxIdx)
        {
            *maxIdx = max;
        }
    }
}
#endif // defined(PSASN1)
