// R2DDlg.h : header file
//

#if !defined(AFX_R2DDLG_H__8DA3F7FB_E2CF_4357_9727_E70DCC0ED041__INCLUDED_)
#define AFX_R2DDLG_H__8DA3F7FB_E2CF_4357_9727_E70DCC0ED041__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MDP_MSG_SIZE    128 // 512
typedef struct
{
    char    str[MDP_MSG_SIZE];  
    UINT32  time;
}
MDP_MSG_INFO;

#define FDP_MSG_SIZE    64
#define FDP_NUM_UNKNOWN 0
#define FDP_NUM_DEC     1
#define FDP_NUM_HEX     2
typedef struct
{
    char    str[FDP_MSG_SIZE];  // available size will be FDP_MSG_SIZE - 1
                                // the last byte indicates the number format (decimal or hexadecimal)
    UINT32  time;
}
FDP_MSG_INFO;

#define PSP_MSG_SIZE    128
#define PSP_HDR_SIZE    28
#define PSP_FTR_SIZE    16
typedef struct
{
    char    str[PSP_MSG_SIZE];
    UINT32  time;
    UINT8   hdr[PSP_HDR_SIZE];
    UINT8   ftr[PSP_FTR_SIZE];
}
PSP_MSG_INFO;

typedef union
{
    struct
    {
        unsigned sec : 6;
        unsigned minute : 6;
        unsigned hour : 5;
        unsigned day : 5;
        unsigned month : 4;
        unsigned year : 6;
    };
    UINT32 data;
}
TIME_INFO;

/////////////////////////////////////////////////////////////////////////////
// CR2DDlg dialog
#include "Define.h"

#include <vector>
#include "listctrlex.h"
#include "dlgvt100.h"
#include "find.h"
#include "comm.h"
#include "dlgfilter.h"
#include "dlgtrigger.h"
#include "dlgfdpmask.h"
#include "setupapi.h"
#include "Dbt.h"
#include "MsgCodeParser.h"
#include "FdpDic.h"
#include "dlgTerm.h"
#include "DlgGoto.h"
#include "dlggraph.h"
#include "DlgMemDump.h"
#include "DlgExportData.h"
#include "filevector.h"
#include "DlgProgress.h"
#include "DlgSaveLine.h"
#include "DlgOutDebug.h"
#include "DlgElfSymbol.h"
#include "DlgNvmAnal.h"
#include "DlgWaitOk.h"
#include "DlgMacro.h"
#include "DlgListViewer.h"
#include "DlgTcpServerInfo.h"
#include "DlgInterpWindow.h"
#include "DlgWiresharkOption.h"
#include "DlgLogin.h"
#include "xmodem.h"
#include "Interpreter.h"
#include "clientsocket.h"
#include "DlgPlot.h"
#include "os_fifo.h"
#include "time.h"

#include "Aria.h"

#if defined(PSASN1) //ASN.1 For PS
#include "PsLogFile.h"
#include "PsLogDlg.h"
#include "DlgMeasPlot.h"
#include "DlgAtCommand.h"
#include "DlgUeStatus.h"
#endif

#define MEGA250	(128*1024*1024)
#define MEGA8 	(4*1024*1024)

#define GET_ITEM(a)		    ((CButton*)GetDlgItem(a))->GetCheck()
#define SET_ITEM(a, b)	    ((CButton*)GetDlgItem(a))->SetCheck(b)
#define SET_ITEM_ENA(a, b)	((CButton*)GetDlgItem(a))->EnableWindow (b)
#define GET_ITEM_ENA(a)	    ((CButton*)GetDlgItem(a))->IsWindowEnabled ()
#define SET_TEXT(a, b)	    ((CButton*)GetDlgItem(a))->SetWindowText(b)
#define GET_TEXT(a, b)	    ((CButton*)GetDlgItem(a))->GetWindowText(b, sizeof(b)-1)
#define SET_TB_ITEM(a, b)	m_wndToolBar.SendMessage(TB_CHECKBUTTON, a, b)
#define ENA_TB_ITEM(a,e)    m_wndToolBar.SendMessage(TB_ENABLEBUTTON, a, e);
#define HID_TB_ITEM(a,e)    m_wndToolBar.SendMessage(TB_HIDEBUTTON, a, e);

using namespace std;

#define WM_VT100_STRING_RCVED   (WM_USER+1)
#define WM_CLOSE_GRAPH          (WM_USER+2)
#define WM_CREATE_GRAPH         (WM_USER+3)
#define WM_SOCKET_CONTROL       (WM_USER+4)
#define WM_CLOSE_MACRO          (WM_USER+5)
#define WM_PORT_CONNECT         (WM_USER+100)
#define WM_PORT_DISCONNECT      (WM_USER+101)
#define WM_ADD_PLOT             (WM_USER+102)
#define WM_CLEAR_PLOT           (WM_USER+103)
#define WM_CLOSE_PLOT           (WM_USER+104)
#define WM_ADD_MEAS_PLOT        (WM_USER+105)
#define WM_CLEAR_MEAS_PLOT      (WM_USER+106)
#define WM_CLOSE_MEAS_PLOT      (WM_USER+107)

typedef enum
{
    X_BY_LINE_NUMBER,
    X_BY_TIME_OFFSET
}
PLOT_X_TYPE;

typedef enum
{
    THM_WHITE,
    THM_BLACK
}
THEME;

typedef struct
{
    UINT32  buffSize;
    UINT32  wrPtr;
    char    buff[128];
}
INPUT_CNTX;

typedef struct
{
    int     keyCode;
    char    shellCmd[128];
}
HOTKEY_CNTX;

#define SHELL_HIS_DEPTH     20
#define SHELL_IN_SIZE       128
#define HOTKEY_MAX          16
#define MAX_NO_OF_BAUD      64

/* Search type for FindPort () */
#define SEARCH_ONE          FALSE
#define SEARCH_ANY          TRUE

extern double GetPrecisionTime(void) ;
extern void DPRINT (char *fmt,...);
extern void MSGOUTF (char *fmt,...);
extern BOOL isDigitString (char *str);
extern char *trimLeft (char *str);
extern void trimRight (char *str);
extern BOOL isNumber (char *str, int *val);
extern void StrnCpyWithoutCrLf (char *dst, char *src, int len);

class CR2DDlg : public CDialog
{
// Construction
public:
	CR2DDlg(CWnd* pParent = NULL);	// standard constructor
	
	// MAC Address Check
#if defined(MACCHECK)
	int  SetLoadLicenseMacListFile(void);
	void SetUpdateLicenseFile(CString str_lecese_file);
	BOOL GetNetworkInfo(void);
	BOOL GetYourMacAddressCheck(void);
#endif
	void ClickStateClear(void);
	void AddMdpMsg (char *msg);
    void AddFdpMsg (char *msg);
    void ConvFdpString (char *str);
    void PrintfMDP (char *fmt,...);
    void DispFwInfo (char *filename);
    void KeyInProc (void);
    void GetApplicationDir (CString &str);
    void LogSave (BOOL bSaveAs);
    void LogSaveAndClear (void);
    void LogLoad (BOOL bViewDiag);
    BOOL FindPort (BOOL bSearchAny);
    void GetMdpString (UINT32 idx, char *buff, UINT32 size);
    void GetFdpString (UINT32 idx, char *buff, UINT32 size);
    BOOL GetMdpData (void *data, UINT32 index);
    BOOL GetFdpData (void *data, UINT32 index);
    void Copy (void);
    BOOL ToClipboard (LPCTSTR lpszBuffer);
    void Find (BOOL dir, char item[16][128], UINT32 itemNo);
#if defined(INC_LIST_FDP) // [LV]FDP
    void FdpOn (void);
#endif
    void OnSizing (void);
	void SetControlEnable (BOOL enable);
	void SendString (char *str, int len);
	UINT32 StrToHex (char *str);
    UINT32 StrToHexBytes (char *str, UINT32 bytes);
	void ReSizeColume (void);
    void DisplayRs232BusLoad (UINT32 total, UINT32 dt);
    void LoadIni (void);
    void SaveIni (void);
    void DoNowFiltering (void);
	BOOL CheckFilter (char *str);
#if defined(INC_TRIGGER) // [LV]TRIGGER
    BOOL CheckTrigger (char *str);
#endif
	BOOL InitUsbNoti (void);
#if defined(INC_FDP_MASK) // [LV]FDP
    void SetFdpMask (void);
#endif
	void UpdateDevice (PDEV_BROADCAST_DEVICEINTERFACE pDevInf, WPARAM wParam);
#if defined(INC_FDP_DESC) // [LV]FDP
    void ChangeFdpSymToDesc (char *in, char *out);
#endif
    void LoadToolBarInDialog (void);
#if defined(INC_TERMINAL) // [LV]TERMINAL
    void RcvTermString (char *buff, int size);
#endif
    void GotoTimeStampFDPwithMDPIndex (int idx, BOOL bHighlight);
    void GotoTimeStampMDPwithFDPIndex (int idx, BOOL bHighlight);
    int  FindGraphFromFdpStr (char *fdpStr);
#if defined(INC_GRAPH) // [LV]GRAPH
    void CreateGraph (CString fdpStr, BOOL bAutoRealTime);
#endif
    void ResetModemTimeStamp (char *str, UINT32 val);
    UINT32 GetModemTimeStamp (void);
    void SetLmacTimeStamp (void);
    BOOL DoAltHotKeyHandler (int key);
    void LoadHotKeyInfo (void);
#if defined(INC_SCRIPT) // [LV]SCRIPT
    void ScriptProc (char *str);
    void ScriptDisplayAllFiles (char *path, CString *fList, UINT32 *size);
#endif
    void DisplayLogFileSize (void);
    void LogLoadOldVersion (void);
    void LogLoadFromTextFile (void);
    void LogLoadFromRawFile (void);
    void SetMdpDebugLevel (UINT32 level);
    void SetTime (UINT32 *pTime);
    BOOL SetTimeFromText (char *pLog, UINT32 *pTime);
#if defined(INC_SCRIPT) // [LV]SCRIPT
    BOOL ScriptCmdCheck (void);
#endif
    BOOL IsInSplitBar (CPoint point);
    UINT32 MultiByte2UTF8 (char *strMultibyte, char *strUtf8);
#if defined(INC_SCRIPT) // [LV]SCRIPT
    void DispScriptTitle (char *path, char *file);
#endif
    void ShellProc (BOOL bMdp, char *cmd, int size);
    time_t Time2EpochTime (UINT32 time);
    void ShellXmodem (char *file, int size);
    void CheckAndSetWindowPos (void);
    void LogFragment (void);
    void UpdateWindowCaption (CString title);

#if defined(PSASN1) //ASN.1 For PS
    void AddPsLog (UINT32 dataSize, UINT8 *data, UINT8 frameType, UINT32 frameIdx, UINT32 frameTime);
    void GetPsLogString (UINT32 idx, char *buff, UINT32 size);
    void SetPsLogFilter (UINT8 filter);
    void RequestPsLogDetail (UINT32 idx);
    void UpdatePsLogDetail (UINT32 dataSize, UINT8 *data);
    void GetNearRangeFromBackupPsLog (UINT32 targetTime, UINT32 *minIdx, UINT32 *maxIdx);
    void GotoTimeStampFDPwithPsLogIndex (int idx, BOOL bHighlight);
    void GotoTimeStampMDPwithPsLogIndex (int idx, BOOL bHighlight);
    void GotoTimeStampPsLogWithMDPIndex (int idx, BOOL bHighlight);
    void GotoTimeStampPsLogWithFDPIndex (int idx, BOOL bHighlight);
    void GotoTimeStampPsLogWithPsLog (PSP_MSG_INFO *psp, BOOL bHighlight);
#endif

    void ToolPipeInit (void);
    void ToolPipeClose (void);
    void ToolPipeSend (char *data, int size);
    void ToolPipeReceive (char *data, int *size);
#if defined(INC_REPORT) // [LV]REPORT
    void OnChkReportView();
#endif
#if defined(INC_OS_PROFILE) // [LV]PROFILE
	void OnChkProfileView();
#endif
    void ClearLog();
    void ClearLogIfNotTempFile();
    void OnBtnClear();
    void OnBtnSave();
	void OnBtnLoad();
	void OnBtnOpen();
	void OnBtnClose();
#if defined(INC_OFFSET) // [LV]OFFSET
	void OnBtnTimeOffset();
#endif
    void OnBtnFilter();
#if defined(INC_TRIGGER) // [LV]TRIGGER
	void OnBtnTrigger();
#endif
#if defined(INC_FDP_MASK) // [LV]FDP
    void OnBtnFdpMask();
#endif
	void OnBtnFind();
    void GotoLine (int line);
    void StrToTime (CString str, TIME_INFO *time);
    void GotoTime (CString gotoStr);
    void OnBtnGoto();
#if defined(INC_BTN_COPY) // [LV]COPY
	void OnBtnCopy();
#endif
    void CalcPosShellHistory(int n, CRect &r, CFont **pf);
    void PopupShellHistory(BOOL listAll);
    void MoveUpShellHistory();
    void MoveDownShellHistory();
    void LookForShellHistory(CString str);
    void GetCurShellHistory(CString &str);
    void ShowOrNotShellHistory();
    void DismissShellHistory();

    OS_PIPE                 m_fifo;        
    CClientSocket           m_sock;
    CClientSocket           m_sockUdp;
    CClientSocket           m_sockRemote;
	CComm                   m_comm;
#if defined(INC_TERMINAL) // [LV]TERMINAL
    CComm                   m_commTerm;
#endif
    CFind                   m_dlgFind;
#if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
	CDlgVT100				m_dlgVT100;
#endif
	CDlgFilter				m_dlgFilter;
#if defined(INC_TRIGGER) // [LV]TRIGGER
    CDlgTrigger             m_dlgTrigger;
#endif
#if defined(INC_FDP_MASK) // [LV]FDP
	CDlgFdpMask				m_dlgFdpMask;
#endif
    CDlgTerm                m_dlgTerm;
#if 0
    CMsgCodeParser          m_msgParser;
#endif
#if defined(INC_FDP_DESC) // [LV]FDP
    CFdpDic                 m_fdpDic;
#endif
#if defined(INC_MEM_DUMP) // [LV]DUMP
    CDlgMemDump             m_dlgMemDump;
#endif
#if defined(INC_EXCEL) // [LV]Excel
    CDlgExportData          m_dlgExport;
#endif
    CDlgProgress            m_dlgProgress;
#if defined(INC_SAVE_LINE) // [LV]SAVE_LINE
    CDlgSaveLine            m_dlgSaveLine;
#endif
#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
    CDlgOutDebug            m_dlgOutDebug;
#endif
#if defined(INC_READ_ELF) // [LV]ELF
    CDlgElfSymbol           m_dlgElfSym;
#endif
#if defined(INC_NVM_ANAL) // [LV]NVM
    CDlgNVMAnal             m_dlgNvmAnal;
#endif
#if defined(INC_TRIGGER) // [LV]TRIGGER
    CDlgWaitOk              m_dlgWaitOk;
#endif
#if defined(INC_READ_ELF) // [LV]ELF
    CDlgListViewer          m_dlgListViewer;
#endif
    CDlgGoto                m_dlgGoto;
#if defined(PSASN1) //ASN.1 For PS
    CDlgAtCommand           m_dlgAtCommand;
    CDlgUeStatus            m_dlgUeStatus;
#endif
    CDlgTcpServerInfo       m_dlgTcpSvrInf;
    CDlgInterpWindow        m_dlgInterpWin[5];
#if defined(INC_WIRESHARK) // [LV]LMAC_WIRE
    CDlgWiresharkOption     m_dlgWiresharkOpt;
#endif
    CToolBar                m_wndToolBar;  
#if defined(INC_SCRIPT) // [LV]SCRIPT
    CWinThread              *m_hScrThread;
#endif
    CXmodem                 m_xmodem;
#if defined(INC_SCRIPT) // [LV]SCRIPT
    CInterpreter            m_interp;
    CString                 m_scCmpString;
    CString                 m_scHdrString;
    int                     m_preFIdx;
#endif
    CString                 m_tcpSvrIpAddr;
    UINT32                  m_tcpSvrPortNo;

    HANDLE                  m_hSaveSema;
    BOOL                    m_bGotoTSRunThreadMdp;
    BOOL                    m_bGotoTSRunThreadFdp;    
    BOOL                    m_bAutoScroll;
#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
    BOOL                    m_bOutDebug, m_bOutDebugType[3];
#endif
    BOOL                    m_bMdpSel;
    BOOL                    m_bTermSel;
    BOOL                    m_bFdpSel;
#if defined(PSASN1) //ASN.1 For PS
    BOOL                    m_bPspSel;
#endif
    BOOL                    m_numViewMode;
    BOOL                    m_numSaveAsHex;
#if defined(INC_FDP_DESC) // [LV]FDP
    BOOL                    m_bViewFdpDesc;
#endif
    BOOL                    m_bReportView;
    BOOL                    m_bProfileView;
    BOOL                    m_bLmacTimeStamp;
    BOOL                    m_bDumpView;    
#if defined(INC_TERMINAL) // [LV]TERMINAL
    BOOL                    m_bTermView;
    BOOL                    m_bLoadLog;
#endif
#if defined(INC_TIME_SYNC) // [LV]TIME_SYNC
    BOOL                    m_bTimeSync;
#endif
    BOOL                    m_bFindRun;
    BOOL                    m_bConnect;
    BOOL                    m_bFwUpNoPreset;
    BOOL                    m_bScriptRun;
    BOOL                    m_bFwUpLteRfic;
    BOOL                    m_bLBtnDown;
    BOOL                    m_bToolPipeRxThread;
    BOOL                    m_bToolPipeConnected;
    BOOL                    m_bChkAlphaBeam;
    BOOL                    m_bXmodemRun;
    BOOL                    m_bLogFragment;
    UINT32                  m_logFragCnt;
    CString                 m_boardId;

    COM_MODE                m_comMode;

    THEME                   m_theme;
    
    CPoint                  m_posSplitBar;
    RECT                    m_mainWndPreRect;
        
    CString                 m_popupFdpString;
    INT32                  m_mdpWndSzMargin;
    UINT32                  m_findItemIdxMdp;
    UINT32                  m_findItemIdxFdp;
    UINT32                  m_findItemIdxTerm;    
    UINT32                  m_syncItemIdxMdp;
    UINT32                  m_syncItemIdxFdp;
    
    UINT32                  m_shellHisPtr;
    UINT32                  m_shellHisSize;
    CString                 m_appPath;
    CString                 m_nvmFile;
    CString                 m_udmFile;
    BOOL                    m_bUseUdmFile;
    char                    m_preShellInput[SHELL_HIS_DEPTH][SHELL_IN_SIZE];
    CString                 m_saveFileName;
#if defined(INC_SCRIPT) // [LV]SCRIPT
    CString                 m_scriptFileName;
#endif
    int                     m_argc;
    char                    *m_argv[64];
    char                    m_argv_data[64][128];
    CString                 m_fwFileName;
#if defined(INC_SCRIPT) // [LV]SCRIPT
    CString                 m_scriptEditor;
#endif
    CListBox                *m_lbShellHistory;
    BOOL                    m_bNoShellHistory;

#if defined(PSASN1) //ASN.1 For PS
    CPsLogDlg               m_dlgPsLog;
    CPsLogFile              *m_psLogDataFile;
    CPsLogVector            m_psLogInfoList;
    CPsLogVector            m_psLogInfoBkList;
    CRITICAL_SECTION        m_csPsLogFilter;
    UINT8                   m_psLogFilterMode;
    RECT                    m_wndPosPsLog;
    BOOL                    m_bWndOpenPsLog;
    BOOL                    m_bGotoTSRunThreadPsLog;
    UINT32                  m_syncItemIdxPsLog;
#if !defined(PSLIGHT)
    vector<CDlgMeasPlot*>   m_dlgMeasPlotList;
#endif
    CString                 m_strAtCommandToWake;
    UINT32                  m_xAtCommandDelay_ms;
#endif

    PLOT_X_TYPE             m_plotXType;

    CString                 m_elfFile;    
    CFileVector             m_mdpMsgInfoList;
    CFileVector             m_fdpMsgInfoList;
    CFileVector             m_mdpMsgInfoBkList;
    CFileVector             m_fdpMsgInfoBkList;
#if defined(INC_GRAPH) // [LV]GRAPH
    vector<CDlgGraph*>      m_dlgGraphList;
#endif
#if defined(INC_PLOT) // [LV]PLOT
    vector<CDlgPlot*>       m_dlgPlotList;
#endif
#if defined(INC_MACRO) // [LV]MACRO
    vector<CDlgMacro*>      m_dlgMacroList;
#endif

    INPUT_CNTX              m_inputCntx;

    CRITICAL_SECTION        m_csMdpMsgList;
    CRITICAL_SECTION        m_csFdpMsgList;
    CRITICAL_SECTION        m_csFilter;

    UINT32                  m_port;
#if defined(INC_TERMINAL) // [LV]TERMINAL
    UINT32                  m_termPort;
    UINT32                  m_termBaudRate;
#endif
    UINT32                  m_speed;
#if defined(INC_FDP_MASK) // [LV]FDP
	UINT32					m_fdpMask;
    UINT32                  m_udFdpMask;
#endif
    UINT32                  m_mdpDbgLevel;

#if defined(INC_GRAPH) // [LV]GRAPH
    CString                 m_grpFdpSymbol;
    float                   m_grpYMax, m_grpYMin;
    char                    m_grpMul[128], m_grpDiv[128], m_grpLPF[128];
    BOOL                    m_grpGrid;
    UINT32                  m_xInterval;   
#endif

#if defined(INC_MEM_DUMP) // [LV]DUMP
    UINT32                  m_memBits;    
    UINT32                  m_memStAddr;
    UINT32                  m_memSize;
    UINT32                  m_memPeriod;
    UINT32                  m_memAddrList[10];
    UINT32                  m_memWrAddr;
    UINT32                  m_memWrData;
#endif
    UINT32                  m_refModemTimeStamp;
    double                  m_winPreTimeStamp;
#if defined(INC_OFFSET) // [LV]OFFSET
    double                  m_offsetScale;
#endif

    HOTKEY_CNTX             m_hotKeyList[HOTKEY_MAX];
    UINT32                  m_hotKeyMax;

    volatile UINT32         m_filterProgress;
    UINT32                  m_noOfBaud;
    UINT32                  m_baudRateList[MAX_NO_OF_BAUD];

    RECT                    m_wndPosMain;
#if defined(INC_TERMINAL) // [LV]TERMINAL
    RECT                    m_wndPosTerm;
#endif
#if defined(INC_NVM_ANAL) // [LV]NVM
    RECT                    m_wndPosNvm;
#endif
    RECT                    m_wndPosElf;
#if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
    RECT                    m_wndPosReport;
#endif
    RECT                    m_wndPosFind;
    RECT                    m_wndPosFilter;
#if defined(INC_FDP_MASK) // [LV]FDP
    RECT                    m_wndPosFdpMask;
#endif
#if defined(INC_EXCEL) // [LV]Excel
    RECT                    m_wndPosExportData;
#endif
#if defined(INC_MEM_DUMP) // [LV]DUMP
    RECT                    m_wndPosMemDump;
#endif
    RECT                    m_wndPosProgress;
#if defined(INC_SAVE_LINE) // [LV]SAVE_LINE
    RECT                    m_wndPosSaveLine;
#endif
#if defined(INC_TRIGGER) // [LV]TRIGGER
    RECT                    m_wndPosTrigger;
    RECT                    m_wndPosWaitOk;
#endif
#if defined(INC_READ_ELF) // [LV]ELF
    RECT                    m_wndPosListViewer;
#endif
    RECT                    m_wndPosGoto;
#if defined(PSASN1) //ASN.1 For PS
    RECT                    m_wndPosAtCommand;
    RECT                    m_wndPosUeStatus;
#endif
#if defined(INC_TERMINAL) // [LV]TERMINAL
    BOOL                    m_bWndOpenTerm;
#endif
#if defined(INC_NVM_ANAL) // [LV]NVM
    BOOL                    m_bWndOpenNvm;
#endif
#if defined(INC_READ_ELF) // [LV]ELF
    BOOL                    m_bWndOpenElf;
#endif
#if defined(INC_MACRO) // [LV]MACRO
    BOOL                    m_macroOut;
#endif
    BOOL                    m_bUTF8;
#if defined(INC_MACRO) // [LV]MACRO
    CString                 m_macroFile;
#endif
    UINT32                  m_curLinkType;

#if defined(PSASN1) //ASN.1 For PS
    CDlgLogin               m_dlgLogin;
    UINT8                   m_showLogin;
    UINT8                   m_doingLogin;
#endif

    CString                 m_strCaption;

// Dialog Data
	//{{AFX_DATA(CR2DDlg)
	enum { IDD = IDD_R2D_DIALOG };
	CStatic	m_splitBar;
#if defined(INC_TERMINAL) // [LV]TERMINAL
	CComboBox	m_cboTermPort;
#endif
	CComboBox	m_cboSpeed;
	CComboBox	m_cboPort;
	CListCtrlEx	m_lstMdp;
	CListCtrlEx	m_lstFdp;
	CString	m_shellInput;
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CR2DDlg)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
//protected:
public:
	HICON m_hIcon;

	// Generated message map functions
	//{{AFX_MSG(CR2DDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnGetdispinfoListFdp(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnGetdispinfoListMdp(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnChangeEditInput();
    afx_msg void OnKillfocusEditInput();
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnClickListMdp(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnClickListFdp(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnDblclkListMdp(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDblclkListFdp(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDestroy();	
	afx_msg LRESULT OnMyDeviceChange(WPARAM wParam, LPARAM lParam);	
#if defined(INC_GRAPH) // [LV]GRAPH
    afx_msg LRESULT OnCloseGraph(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnCreateGraph (WPARAM wParam, LPARAM lParam);
#endif
    afx_msg LRESULT OnPortConnect (WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnPortDisconnect (WPARAM wParam, LPARAM lParam);        
#if defined(INC_PLOT) // [LV]PLOT
    afx_msg LRESULT OnAddPlotFromInterp (WPARAM wParam, LPARAM lParam);        
    afx_msg LRESULT OnClearPlotFromInterp (WPARAM wParam, LPARAM lParam);            
    afx_msg LRESULT OnClosePlot(WPARAM wParam, LPARAM lParam);
#endif
#if defined(INC_MACRO) // [LV]MACRO
    afx_msg LRESULT OnCloseMacro(WPARAM wParam, LPARAM lParam);
#endif
	afx_msg void OnTbOpen();
#if defined(INC_OFFSET) // [LV]OFFSET
	afx_msg void OnTbOffset();
#endif
	afx_msg void OnTbLoad();
#if defined(INC_HEXDEC) // [LV]HEXDEC
	afx_msg void OnTbHexdec();
#endif
	afx_msg void OnTbFind();
	afx_msg void OnTbFilter();
#if defined(INC_FDP_MASK) // [LV]FDP
	afx_msg void OnTbFdpmask();
#endif
#if defined(INC_FDP_DESC) // [LV]FDP
	afx_msg void OnTbFdpDesc();
#endif
#if defined(INC_BTN_COPY) // [LV]COPY
	afx_msg void OnTbCopy();
#endif
	afx_msg void OnTbClear();
	afx_msg void OnTbAutoscroll();
#if defined(INC_TRIGGER) // [LV]TRIGGER
	afx_msg void OnTbTrigger();
#endif
	afx_msg void OnTbSave();
#if defined(INC_REPORT) // [LV]REPORT
	afx_msg void OnTbReport();
#endif
	afx_msg void OnTbPortScan();
#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
	afx_msg void OnTbOutdbgstring();
#endif
#if defined(INC_OS_PROFILE) // [LV]PROFILE
	afx_msg void OnTbOsProfile();
#endif
    afx_msg BOOL OnToolTipText(UINT nID, NMHDR* pNMHDR, LRESULT* pResult);  
#if defined(INC_TERMINAL) // [LV]TERMINAL
	afx_msg void OnTbTerminal();
#endif
    afx_msg void OnDropFiles (HDROP hdrop);
#if defined(INC_TIME_SYNC) // [LV]TIME_SYNC
    afx_msg void OnTbTimeSync();
#endif
#if defined(INC_SCRIPT) // [LV]SCRIPT
	afx_msg void OnTbScript();
#endif
#if defined(INC_GRAPH) // [LV]GRAPH
	afx_msg void OnTbGraph();
#endif	
	afx_msg void OnRclickListFdp(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnMenuToFind();
#if defined(INC_GRAPH) // [LV]GRAPH
	afx_msg void OnMenuToGraph();
#endif
#if defined(INC_PLOT) // [LV]PLOT
	afx_msg void OnMenuToPlot();
#endif
#if defined(INC_TRIGGER) // [LV]TRIGGER
    afx_msg void OnMenuToTrigger();
#endif
	afx_msg void OnMenuToFilter();
#if defined(INC_OFFSET) // [LV]OFFSET
	afx_msg void OnMenuCalcOffset();
#endif
#if defined(INC_MEM_DUMP) // [LV]DUMP
	afx_msg void OnTbDump();
#endif
	afx_msg void OnClose();
#if defined(INC_EXCEL) // [LV]Excel
	afx_msg void OnTbExcel();
#endif
#if defined(INC_LMAC_TS) // [LV]LMAC_TIMESTAMP
	afx_msg void OnTbLmacTimestamp();
#endif
#if defined(INC_EXPLORER) // [LV]FILE_EXPLORER 
	afx_msg void OnTbFileExplorer();
#endif    
	afx_msg void OnChkHighCapa();
	afx_msg void OnSelchangeCboSpeed();
#if defined(INC_SAVE_LINE) // [LV]SAVE_LINE
	afx_msg void OnTbSaveLine();
#endif
	afx_msg void OnTbSimulConnect();
	afx_msg void OnTbFirmware();
#if defined(INC_CHK_FWUP)
	afx_msg void OnChkFwupNopreset();
	afx_msg void OnChkFwupLterfic();
#endif
    afx_msg LRESULT OnSocketControl(WPARAM wParam, LPARAM lParam);
#if defined(INC_READ_ELF) // [LV]ELF
	afx_msg void OnTbReadElf();
#endif
#if defined(INC_NVM_ANAL) // [LV]NVM
	afx_msg void OnTbNvmAnal();
#endif
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
#if defined(INC_MACRO) // [LV]MACRO
	afx_msg void OnTbMacro();
#endif
#if defined(INC_PLOT) // [LV]PLOT
	afx_msg void OnTbPlot();
#endif
	afx_msg void OnChkUtf8();
	afx_msg void OnTbTcpConnect();
	afx_msg void OnTbThemeColor();
#if defined(PSASN1) //ASN.1 For PS
	afx_msg void OnTbPsLogButton();
#if !defined(PSLIGHT)
    afx_msg void OnTbMeasPlot();
    afx_msg void OnMenuToMeasPlot();
    afx_msg LRESULT OnAddMeasPlotFromInterp (WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnClearMeasPlotFromInterp (WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnCloseMeasPlot(WPARAM wParam, LPARAM lParam);
#endif
    afx_msg void OnTbAtCommand();
    afx_msg void OnTbUeStatus();
#endif
#if defined(INC_WIRESHARK) // [LV]LMAC_WIRE
	afx_msg void OnTbWireshark();
#endif
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
	afx_msg void OnStnClickedSplitBar();
#if defined(MACCHECK)
	afx_msg void OnBnClickedButton1();
#endif
	afx_msg void OnAccelerator32828();
	afx_msg void OnAccelerator32831();
	HACCEL m_hAccelTable;
	afx_msg void OnLvnItemchangedListMdp(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnIdrAccelerator1();
	afx_msg void OnDevModeChange(LPTSTR lpDeviceName);
	afx_msg void OnCbnSelchangeCboPort();
	BOOL m_bComCheck;
	BOOL m_bComAutoConnection;
	// NOT USED: int m_bConnection;
	int m_bDisConnection;
#if defined(INC_COM_CHECK)
	afx_msg void OnBnClickedComCheck();
#endif
	afx_msg void OnLvnItemchangedListFdp(NMHDR *pNMHDR, LRESULT *pResult);
	BOOL m_bConnCheck;
#if defined(INC_COM_CHECK)
	afx_msg void OnBnClickedConnCheck();
#endif
	CButton m_CConnCheck;
    afx_msg void OnBnClickedChkLogFragment();
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_R2DDLG_H__8DA3F7FB_E2CF_4357_9727_E70DCC0ED041__INCLUDED_)
