// DlgWiresharkOption.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgWiresharkOption.h"
#include "r2ddlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgWiresharkOption dialog
/*

04/22-22:34:17 $ 3D95B42D T:SNIFF PKT (size=123)
04/22-22:34:17 3D95B44B T:    7B 61 DC 6F 77 88 26 02 01 07 72 84 00 00 27 02  .a.ow.&...r...'.
04/22-22:34:17 3D95B477 T:    01 07 72 84 00 00 C0 6B A8 52 78 F5 01 11 3F 00  ..r....k.Rx...?.
04/22-22:34:17 3D95B49F T:    00 00 00 00 00 00 00 27 12 27 12 00 5E 90 9E 91  .......'.'..^...
04/22-22:34:17 3D95B4C7 T:    99 00 01 71 7D 00 00 00 00 00 00 00 01 00 00 84  ...q............
04/22-22:34:17 3D95B4F0 T:    72 07 01 02 27 00 00 84 72 07 01 02 26 10 00 17  r...'...r...&...
04/22-22:34:17 3D95B518 T:    00 00 30 81 00 03 20 07 00 0F 00 00 84 72 07 01  ..0... ......r..
04/22-22:34:17 3D95B541 T:    02 27 00 00 60 08 01 00 03 10 02 00 09 00 00 84  .'..`...........
04/22-22:34:17 3D95B568 T:    72 07 01 02 27 00 30 02 00 09 F6                 r...'.0....     
*/

typedef struct 
{
    UINT32 magic_number;   /* magic number */
    UINT16 version_major;  /* major version number */
    UINT16 version_minor;  /* minor version number */
    UINT32 thiszone;       /* GMT to local correction */
    UINT32 sigfigs;        /* accuracy of timestamps */
    UINT32 snaplen;        /* max length of captured packets, in octets */
    UINT32 network;        /* data link type */
} 
PCAP_HDR;
        
typedef struct pcaprec_hdr_s {
    UINT32 ts_sec;         /* timestamp seconds */
    UINT32 ts_usec;        /* timestamp microseconds */
    UINT32 incl_len;       /* number of octets of packet saved in file */
    UINT32 orig_len;       /* actual length of packet */
} 
PCAPREC_HDR;

typedef struct
{
    UINT16  idx;
    char    name[32];
    UINT16  value;
}
LINK_TYPE_INFO;
    
#define SNIFF_STR   "SNIFF PKT (size="

extern CR2DDlg *pMainDlg;

LINK_TYPE_INFO linkInf[] = 
{
    0, "BSD Loopback Encaps.",     0,
    1, "IEEE 802.3/Ethernet",      1,
    2, "AX.25",                    3,
    3, "IEEE 802.5/Token Ring",    6,
    4, "ARCNET BSD",               7,
    5, "SLIP",                     8,
    6, "PPP",                      9,
    7, "FDDI",                     10,
    8, "PPP in HDLC",              50,
    9, "PPPoE",                    51,
    10, "ATM RFC1483",              100,
    11, "IPv4 or IPv6",             101,
    12, "Cisco PPP with HDLC",      104,
    13, "IEEE 802.11",              105,
    14, "Frame Relay",              107,
    15, "OpenBSD Loopback Encaps.", 108,
    16, "Linux cooked cap. encaps.",113,
    17, "Apple Localtalk",          114,
    18, "OpenBSD pflog",            117,
    19, "IEEE 802.11 prism mon. mode",119,
    20, "IP over Fibre Channel",    122,
    21, "SunATM",                   123,
    22, "IEEE 802.11 radiotap",     127,
    23, "ARCNET Linux",             129,
    24, "Apple IP over IEEE 1394",  138,
    25, "MTP2 with Pesudo Header",  139,
    26, "MTP2",                     140,
    27, "MTP3",                     141,
    28, "SCCP",                     142,
    29, "DOCSIS MAC",               143,
    30, "Linux-IrDA",               144,
    31, "IEEE 802.11 AVS mon. mode",163,
    32, "BACnet MS/TP",             165,
    33, "PPP in HDLC(addr 0xff)",   166,
    34, "GPRS LLC",                 169,
    35, "Tranparent Mapped GPF",    170,
    36, "Frame Mapped GPF",         171,
    37, "Linux LAPD",               177,
    38, "Blutooth HCI",             187,
    39, "USB Linux",                189,
    40, "PPI",                      192,
    41, "IEEE 802.15.4 with FCS",   195,
    42, "SITA",                     196,
    43, "ERF",                      197,
    44, "Blutooth HCI with PHDR",   201,
    45, "AX.25 with KISS",          202,
    46, "LAPD",                     203,
    47, "PPP with DIR",             204,
    48, "Cisco PPP with HDLC/DIR",  205,
    49, "Frame Relay with DIR",     206,
    50, "IPMB over I2C(linux)",     209,
    51, "IEEE 802.15.4 NonASK PHY", 215,
    52, "USB Linux MMAPPED",        220,
    53, "Fibre Channel 2",          224,
    54, "Fibre Channel 2 with DELIMS", 225,
    55, "IPNET",                    226,
    56, "CAN Socket-CAN",           227,
    57, "IPv4",                     228,
    58, "IPv6",                     229,
    59, "IEEE 802.15.4 NoFCS",      230,
    60, "D-BUS Message",            231,
    61, "DVB-CI",                   235,
    62, "3GPP TS27.010 MUX",        236,
    63, "STANG 5066 D-PDU",         237,
    64, "NFLOG socket log",         239,
    65, "Net Analyzer",             240,
    66, "Net Analyzer Transparent", 241,
    67, "IP over InfiniBand",       242,
    68, "MPEG2-TS",                 243,
    69, "NG40",                     244,
    70, "NFC LLCP",                 245,
    71, "InfiniBand",               247,
    72, "SCTP",                     248,
    73, "USBPcap",                  249,
    74, "RTAC Serial",              250,
    75, "Bluetooth LE LL",          251,
    76, "Linux Netlink",            253,
    77, "Bluetooth Linux Monitor",  254,
    78, "Bluetooth BREDR BB",       255,
    79, "Bluetooth LE LL with PHDR",256,
    80, "Profibus Data Link Layer", 257,
    81, "Apple PKTAP",              258,
    82, "EPON",                     259,
    83, "IPMI HPM 2",               260,
    84, "ZWAVE profile R1/R2",      261,
    85, "ZWAVE profile R3",         262,
    86, "WattStopper DLM",          263,
    87, "ISO 14443",                264,
    88, "RDS",                      265,
    89, "USB Darwin",               266,
    90, "SDLC",                     268,
};


CDlgWiresharkOption::CDlgWiresharkOption(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgWiresharkOption::IDD, pParent)
{
    m_bRealtime = FALSE;
    m_filename = "";
    m_hThread = NULL;
    m_hPipe = INVALID_HANDLE_VALUE;
    
	//{{AFX_DATA_INIT(CDlgWiresharkOption)
	m_pipe_name = _T("\\\\.\\pipe\\wireshark");
	//}}AFX_DATA_INIT
}


void CDlgWiresharkOption::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgWiresharkOption)
	DDX_Control(pDX, IDC_LINK_TYPE, m_cboLinkType);
	DDX_Text(pDX, IDC_EDIT_PIPE_NAME, m_pipe_name);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgWiresharkOption, CDialog)
	//{{AFX_MSG_MAP(CDlgWiresharkOption)
	ON_BN_CLICKED(IDC_BTN_SAVE, OnBtnSave)
	ON_BN_CLICKED(IDC_CHK_REALTIME, OnChkRealtime)
	ON_WM_DESTROY()
	ON_CBN_SELCHANGE(IDC_LINK_TYPE, OnSelchangeLinkType)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgWiresharkOption message handlers

BOOL str_to_hex (char *str, UINT32 *value)
{
    UINT32 i = 0;
    UINT32 ret = 0;

    while (str[i] && i < 8)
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
            return FALSE;
        }
        i++;
    }
    *value = ret;
    return TRUE;
}

UINT32 get_hex_array_from_str (char *str, char* sperator, void *pOut, UINT32 outUnitByteSize, UINT32 maxOutCount)
{
    char    *tok;    
    UINT32  idx = 0, out;
    UINT8   *pOutB = (UINT8*)pOut;
    
    if (!str || !pOut)
    {        
        return 0;
    }

    tok = strtok (str, sperator);
    
    while (maxOutCount-- && tok && *tok != 0)
    {
        if (!str_to_hex (tok, &out))
        {
            return idx;
        }

        switch (outUnitByteSize)
        {
        case 1:
            pOutB[idx] = (UINT8)out;
            break;            
        case 2:
            *(UINT16*)&pOutB[idx<<1] = (UINT16)out;
            break;
            
        case 4:
            *(UINT32*)&pOutB[idx<<2] = out;
            break;
            
        default:
            break;
        }
       
        tok = strtok (NULL, sperator);
        idx++;
    }

    return idx;
}

void CDlgWiresharkOption::CreateWiresharkPipe (void)
{
    char pipe_name[128];
    GET_TEXT (IDC_EDIT_PIPE_NAME, pipe_name);

    if (m_hPipe != INVALID_HANDLE_VALUE)
    {
        FlushFileBuffers (m_hPipe);
        DisconnectNamedPipe (m_hPipe); 
        CloseHandle (m_hPipe); 
        m_hPipe = INVALID_HANDLE_VALUE;
    }
        
    m_hPipe = CreateNamedPipe (
                pipe_name,
                PIPE_ACCESS_OUTBOUND,
                PIPE_TYPE_MESSAGE | PIPE_WAIT,
                1, 65536, 65536,
                300,
                NULL);

    if (m_hPipe == INVALID_HANDLE_VALUE) 
    {
        AfxMessageBox ("Wireshark pipe creation failed");
        return;
    }

    BOOL fConnected = ConnectNamedPipe (m_hPipe, NULL) ? 
                   TRUE : (GetLastError() == ERROR_PIPE_CONNECTED); 
        
    if (!fConnected) 
    { 
        FlushFileBuffers (m_hPipe);
        DisconnectNamedPipe (m_hPipe); 
        CloseHandle (m_hPipe); 
        m_hPipe = INVALID_HANDLE_VALUE;
        return;
    }
}

BOOL CDlgWiresharkOption::PipeWrite (void *data, UINT32 size)
{
    DWORD cbWritten = 0;
    int error;

    if (m_hPipe != INVALID_HANDLE_VALUE) 
    {
        WriteFile (m_hPipe, data, size, &cbWritten, NULL);
    }
    error = GetLastError ();
    if (error == ERROR_NO_DATA || error == ERROR_BROKEN_PIPE)
    {
        return FALSE;
    }
    
    //FlushFileBuffers (m_hPipe); 

    return TRUE;
}

void CDlgWiresharkOption::ExitRealtimePcapThread (void)
{
    DWORD dwExitCode;

    if (m_hPipe != INVALID_HANDLE_VALUE)
    {
        FlushFileBuffers (m_hPipe);
        DisconnectNamedPipe (m_hPipe); 
        CloseHandle (m_hPipe);
        m_hPipe = INVALID_HANDLE_VALUE;
    }

    if (!m_hThread) return;
    
    GetExitCodeThread (m_hThread->m_hThread, &dwExitCode);
    
    if (dwExitCode == STILL_ACTIVE)
    {            
        TerminateThread (m_hThread->m_hThread, dwExitCode);
    }
    m_hThread = NULL;
}

BOOL CDlgWiresharkOption::BuildPacket (BUILD_CNTX *pCntx, UINT32 i)
{
    char *ptr, *ts_ptr;
    MDP_MSG_INFO mdp;
    
    pMainDlg->GetMdpData (&mdp, i);
    ts_ptr = ptr = strstr (mdp.str, SNIFF_STR);
    if (ptr)
    {
        ptr += sizeof (SNIFF_STR)-1;
        ptr = strtok (ptr, ")");
        if (!ptr) return FALSE;
        
        /* 3D95B42D T:SNIFF PKT (size=123) */
        m_curTimeStamp = pMainDlg->StrToHex (ts_ptr-11);
        m_curTime = mdp.time;
        
        if (!m_bBaseTimeSet)
        {
            m_bBaseTimeSet = TRUE;
            m_preTimeStamp = m_curTimeStamp;
            m_preTime = m_curTime;
        }
        
        pCntx->dataCnt = atoi (ptr);
        pCntx->lineCount = (pCntx->dataCnt + 15) / 16;
        pCntx->bStart = TRUE;
        pCntx->curCnt = sizeof(PCAPREC_HDR);
        return FALSE;
    }
    
    if (pCntx->bStart)
    {
        ptr = strstr (mdp.str, "T:");
        if (!ptr) return FALSE;
        ptr = trimLeft (ptr+2);//+= 2;  // ( 6 - >  2 ) 이세학 선임 요청 

        ptr[16*3-1] = 0;
        pCntx->curCnt += get_hex_array_from_str (ptr, " ", &pCntx->buff[pCntx->curCnt], 1, 16);
        pCntx->lineCount--;
        if (pCntx->lineCount == 0)
        {
            pCntx->bStart = FALSE;
            if (pCntx->dataCnt+sizeof(PCAPREC_HDR) == pCntx->curCnt)
            {
                PCAPREC_HDR *ph = (PCAPREC_HDR*)pCntx->buff;
                UINT32      timeStampDiff = m_curTimeStamp - m_preTimeStamp, preEpochTime, curEpochTime;
                UINT64      time;

                preEpochTime = (UINT32)(pMainDlg->Time2EpochTime (m_preTime)); // warning C4244: '=': conversion from 'time_t' to 'UINT32', possible loss of data
                time = (UINT64)preEpochTime * (UINT64)1000000 + (UINT64)timeStampDiff;

                ph->ts_sec = (UINT32)(time / 1000000); // warning C4244: '=': conversion from 'UINT64' to 'UINT32', possible loss of data
                ph->ts_usec = (time % 1000000) * 1000; /* 실제는 nsec */
                ph->incl_len = pCntx->dataCnt;
                ph->orig_len = ph->incl_len;

                curEpochTime = (UINT32)(pMainDlg->Time2EpochTime (m_curTime) - preEpochTime); // warning C4244: '=': conversion from 'time_t' to 'UINT32', possible loss of data
                timeStampDiff /= 1000000;

                #define TIME_ERROR_SEC  5
                /*  실제시간과 timestamp로 calc한 시간보다 5초이상 차이가 나면 다시 재설정  */ 
                if ((timeStampDiff > TIME_ERROR_SEC && curEpochTime < timeStampDiff - TIME_ERROR_SEC) || curEpochTime > timeStampDiff + TIME_ERROR_SEC)
                {
                    m_preTimeStamp = m_curTimeStamp;
                    m_preTime = m_curTime;
                }
                
                return TRUE;
            }
        }
    }
    return FALSE;
}

UINT CDlgWiresharkOption::RealtimePcapThread (LPVOID param)
{
    CDlgWiresharkOption *pCntx = (CDlgWiresharkOption*)param;
    PCAP_HDR hdr;
    UINT32 preIdx, curIdx;
    BUILD_CNTX cntx;
    
    memset (&hdr, 0x00, sizeof (hdr));
    hdr.magic_number = 0xa1b23c4d;
    hdr.version_major = 2;
    hdr.version_minor = 4;
    hdr.snaplen = 128;
    hdr.network = linkInf[pMainDlg->m_curLinkType].value;
 
    pCntx->CreateWiresharkPipe ();
    pCntx->PipeWrite (&hdr, sizeof (hdr));
    preIdx = pMainDlg->m_mdpMsgInfoList.size ();
    pCntx->m_bBaseTimeSet = FALSE;
    
    while (pCntx->m_bRealtime)
    {
        curIdx = pMainDlg->m_mdpMsgInfoList.size ();
        if (preIdx > curIdx) preIdx = curIdx;
        
        while (preIdx < curIdx)
        {
            if (pCntx->BuildPacket (&cntx, preIdx))
            {
                if (!pCntx->PipeWrite(cntx.buff, cntx.curCnt))
                {
                    pCntx->CreateWiresharkPipe ();
                    pCntx->PipeWrite (&hdr, sizeof (hdr));
                    preIdx = pMainDlg->m_mdpMsgInfoList.size ();
                    goto next;
                }
            }
            preIdx++;
        }
next:;        
        Sleep (10);
    }
    pCntx->m_hThread = NULL;
    pCntx->ExitRealtimePcapThread ();
    return 0;
}

UINT CDlgWiresharkOption::SavePcapThread (LPVOID param)
{
    CDlgWiresharkOption *pCntx = (CDlgWiresharkOption*)param;
    UINT32      i, pre_per = 0, per;
    UINT32      size = pMainDlg->m_mdpMsgInfoList.size ();
    PCAP_HDR    hdr;
    BUILD_CNTX  cntx;
    
    FILE   *fp = fopen (pCntx->m_filename, "wb");
    if (!fp)
    {
        AfxMessageBox ("File open error!");
        return 0;
    }

    pMainDlg->m_dlgProgress.ShowWindow (SW_SHOW);
    pMainDlg->m_dlgProgress.m_progress.SetPos (0);
    
    memset (&hdr, 0x00, sizeof (hdr));
    hdr.magic_number = 0xa1b23c4d;
    hdr.version_major = 2;
    hdr.version_minor = 4;
    hdr.snaplen = 128;
    hdr.network = linkInf[pMainDlg->m_curLinkType].value;
    fwrite (&hdr, sizeof (hdr), 1, fp);

    pCntx->m_bBaseTimeSet = FALSE;
    
    for (i = 0; i < size; i++)
    {
        per = i * 100 / size;
        if (pre_per != per)
        {
            pre_per = per;
            pMainDlg->m_dlgProgress.m_progress.SetPos (per);
        }
        
        if (pCntx->BuildPacket (&cntx, i))
        {
            fwrite (cntx.buff, cntx.curCnt, 1, fp);
        }
    }

    fclose (fp);

    pMainDlg->m_dlgProgress.ShowWindow (SW_HIDE);
    return 0;
}

void CDlgWiresharkOption::OnBtnSave() 
{
    char    szFilter[] = "Wireshark pcap file (*.pcap)|*.pcap||";

    if (m_filename == "")
    {
        CString appPath;
        m_filename = pMainDlg->m_appPath +  "sniff.pcap";
    }
    
    CFileDialog fileDlg (FALSE, "pcap", m_filename, OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

    if (IDOK == fileDlg.DoModal ())
    {
        m_filename = fileDlg.GetPathName ();        
    }
    else
    {
        return;
    }
    
    AfxBeginThread (SavePcapThread, this, THREAD_PRIORITY_NORMAL);
}

void CDlgWiresharkOption::OnChkRealtime() 
{
    m_bRealtime = GET_ITEM(IDC_CHK_REALTIME) == 1;

    if (m_bRealtime)
    {
        m_hThread = AfxBeginThread (RealtimePcapThread, this, THREAD_PRIORITY_NORMAL);
    }
    else
    {
        Sleep (100);
        ExitRealtimePcapThread ();
    }
}

void CDlgWiresharkOption::OnDestroy() 
{
	CDialog::OnDestroy();

    ExitRealtimePcapThread ();
}

BOOL CDlgWiresharkOption::OnInitDialog() 
{
	CDialog::OnInitDialog();

    UINT32 i;
    char str[64];
    for (i = 0; i < sizeof(linkInf) / sizeof(LINK_TYPE_INFO); i++)
    {
        sprintf (str, "[%d] %s (%d)", i, linkInf[i].name, linkInf[i].value);
        m_cboLinkType.AddString (str);
        m_cboLinkType.SetCurSel (pMainDlg->m_curLinkType);
    }
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}


void CDlgWiresharkOption::OnSelchangeLinkType() 
{
	pMainDlg->m_curLinkType = m_cboLinkType.GetCurSel ();
}

