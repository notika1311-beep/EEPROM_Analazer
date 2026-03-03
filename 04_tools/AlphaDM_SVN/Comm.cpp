// Comm.cpp: implementation of the CComm class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Resource.h"
#include "Define.h"

#include "r2ddlg.h"
#include "mmsystem.h"
#include "math.h"
#include "os_pipe.h"

#if defined(PSASN1) //ASN.1 For PS
#include "./PS/dec_util.h"
#include "./PS/pslogapi.h"
#endif

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif


typedef enum
{
    FD_CODE_MCFD0 = 0,
    FD_CODE_MCFD1,
    FD_CODE_MCFD2,
    FD_CODE_MCFD3,
    FD_CODE_MCFD4,    
    FD_CODE_INVALID,

    /* big endian system */
    FD_BCODE_MCFD0,
    FD_BCODE_MCFD1,
    FD_BCODE_MCFD2,
    FD_BCODE_MCFD3,
    FD_BCODE_MCFD4,
    
    FD_BCODE_INVALID
}
FD_CODE;

typedef struct
{
    UINT32  type;
    UINT32  time;
    UINT32  str[2];
    UINT32  val1;
    UINT32  val2;
    UINT32  val3;
    UINT32  val4;    
}
FDP_DATA;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
extern CR2DDlg *pMainDlg;
CComm *pComm = NULL;

// IPV6 TCP Socket
SOCKET ConnSocket = INVALID_SOCKET;
extern int m_ipv6;

CComm::CComm()
{
	m_EOS = 0;
	m_hMessagedWnd = 0;
	m_hComm = INVALID_HANDLE_VALUE;
	m_bThreadFlag = false;
	m_QueTail = 0;
	m_EOS_position = 0;
    m_parseMode = PM_BIN;
    m_startCode = 0xFF;
    m_opMode = OM_DM;
    m_comMode = CM_SERIAL;
    m_thread = NULL;
    m_baudrate = 115200;
    m_portnum = -1;
    pComm = this;
}

CComm::~CComm()
{
	m_bThreadFlag = false;
	PortClose(FALSE);
}

void CComm::SetParseMode (PARSE_MODE pm)
{
    /* 
     * always use BIN mode 
     * txt mode deprecated 
     */
    m_parseMode = PM_BIN;//pm;

    if (m_parseMode == PM_TEXT)
    {
        m_startCode = '`';
    }
    else
    {
        m_startCode = 0xFF;
    }
}

UINT8 fdpPattern[5][5] = 
{
    {0xFF, 0x00, 0x00, 0x00, 0x00},
    {0xFF, 0x01, 0x00, 0x00, 0x00},
    {0xFF, 0x02, 0x00, 0x00, 0x00},
    {0xFF, 0x03, 0x00, 0x00, 0x00},
    {0xFF, 0x04, 0x00, 0x00, 0x00}
};

static UINT32 mi = 0, fi = 0, ai = 0;
static char mdp[512];
static char fdp[128];
static char aibuff[2048];
static UINT32 mode = 0;
static UINT32 waitlen = 0;

#define BG_LE(X)    (((X)>>24)&0xff) | (((X)>>8)&0xff00) | (((X)&0xff00)<<8) | (((X)&0xff)<<24)

void AddFdpMsg (char *outstr)
{
    FDP_DATA *pFdp = (FDP_DATA*)fdp;
    char     strb[9];

    memcpy (strb, pFdp->str, 8);
    strb[8] = 0;
    
    mode = 0;
    fi = 0;
    waitlen = 0;

    switch (pFdp->type)
    {
    case FD_BCODE_MCFD4:    pFdp->val4 = BG_LE (pFdp->val4);
    case FD_BCODE_MCFD3:    pFdp->val3 = BG_LE (pFdp->val3);
    case FD_BCODE_MCFD2:    pFdp->val2 = BG_LE (pFdp->val2);
    case FD_BCODE_MCFD1:    pFdp->val1 = BG_LE (pFdp->val1);
    case FD_BCODE_MCFD0:    pFdp->time = BG_LE (pFdp->time);        
                            pFdp->type -= FD_BCODE_MCFD0;
    }        

    pMainDlg->ResetModemTimeStamp (0, pFdp->time);

    if (pMainDlg->m_numViewMode && !pMainDlg->m_numSaveAsHex)
    {
        switch (pFdp->type)
        {
        case FD_CODE_MCFD0: 
            _snprintf (outstr, FDP_MSG_SIZE-1, "%08X %-8s\n", pFdp->time, strb); 
            break;
        case FD_CODE_MCFD1: 
            _snprintf (outstr, FDP_MSG_SIZE-1, "%08X %-8s %10d", pFdp->time, strb, pFdp->val1); 
            break;
        case FD_CODE_MCFD2: 
            _snprintf (outstr, FDP_MSG_SIZE-1, "%08X %-8s %10d %10d", pFdp->time, strb, pFdp->val1, pFdp->val2); 
            break;
        case FD_CODE_MCFD3: 
            _snprintf (outstr, FDP_MSG_SIZE-1, "%08X %-8s %10d %10d %10d", pFdp->time, strb, pFdp->val1, pFdp->val2, pFdp->val3); 
            break;
        case FD_CODE_MCFD4: 
            _snprintf (outstr, FDP_MSG_SIZE-1, "%08X %-8s %10d %10d %10d %10d", pFdp->time, strb, pFdp->val1, pFdp->val2, pFdp->val3, pFdp->val4); 
            break;
        default:
            return;
        }
    }
    else
    {
        switch (pFdp->type)
        {
        case FD_CODE_MCFD0: 
            _snprintf (outstr, FDP_MSG_SIZE-1, "%08X %-8s\n", pFdp->time, strb); 
            break;
        case FD_CODE_MCFD1: 
            _snprintf (outstr, FDP_MSG_SIZE-1, "%08X %-8s %08X", pFdp->time, strb, pFdp->val1); 
            break;
        case FD_CODE_MCFD2: 
            _snprintf (outstr, FDP_MSG_SIZE-1, "%08X %-8s %08X %08X", pFdp->time, strb, pFdp->val1, pFdp->val2); 
            break;
        case FD_CODE_MCFD3: 
            _snprintf (outstr, FDP_MSG_SIZE-1, "%08X %-8s %08X %08X %08X", pFdp->time, strb, pFdp->val1, pFdp->val2, pFdp->val3); 
            break;
        case FD_CODE_MCFD4: 
            _snprintf (outstr, FDP_MSG_SIZE-1, "%08X %-8s %08X %08X %08X %08X", pFdp->time, strb, pFdp->val1, pFdp->val2, pFdp->val3, pFdp->val4); 
            break;
        default:
            return;
        }
    }
    pMainDlg->AddFdpMsg (outstr);

#if defined(PSASN1) //ASN.1 For PS
    pMainDlg->m_dlgUeStatus.CheckUeStatus(strb, pFdp->type, pFdp->val1, pFdp->val2, pFdp->val3, pFdp->val4);
#endif
}

void CheckAndAdd (void)
{   
    if (fi)
    {    
        char outstr[1024];
        AddFdpMsg (outstr);
    }
#if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
    if (ai)
    {
        if (ai < 1024)
        {
            char temp[1024];
            
            memset (temp, 0x00, sizeof(temp));
            memcpy (temp, aibuff, ai);
            pMainDlg->m_dlgVT100.ParseVT100 (temp, ai);
        }  
    }
#endif
}

void ContextReset (void)
{
    fi = 0;
    ai = 0;
    mode = 0;
    waitlen = 0;
}

void FdpReset (void)
{
    fi = 0;    
    ai = 0;
    waitlen = 0; 
    mode = 1;    
}

void AnsiReset (void)
{
    fi = 0;    
    ai = 0;
    waitlen = 0; 
    mode = 2; 
}

BOOL isHexValue (char *str)
{
    UINT32 i;
    for (i = 0; i < 8; i++)
    {
        if (!((str[i] >= '0' && str[i] <= '9') || (str[i] >= 'A' && str[i] <= 'F')))
        {
            return FALSE;
        }
    }
    return TRUE;
}

void CheckAndAddMdpMsg (char *msg)
{
    if (strstr (msg, "ict>"))
    {
        char temp;
        if (isHexValue (&msg[4]))
        {
            temp = msg[4];
            msg[4] = 0;
            pMainDlg->AddMdpMsg (msg);
            msg[4] = temp;
            pMainDlg->AddMdpMsg (&msg[4]);
            return;
        }            
    }

    pMainDlg->AddMdpMsg (msg);
}

void DmProc(char *buff, UINT32 size)
{
	static BOOL bPreCR = FALSE;
	UINT32  i;
	char   outstr[1024];
	BOOL   bRetry = FALSE;
	UINT32 maxSchIdx = 0;

	{
		for (i = 0; i < size; i++)
		{
            if (mi >= MDP_MSG_SIZE-1)
            {
                while (mi >= MDP_MSG_SIZE-1)
                {
                    char temp[MDP_MSG_SIZE];
                    memcpy (temp, mdp, MDP_MSG_SIZE-1);
                    temp[MDP_MSG_SIZE-1] = 0;
                    CheckAndAddMdpMsg (temp);
                    mi -= MDP_MSG_SIZE-1;
                    memmove (mdp, &mdp[MDP_MSG_SIZE], mi);
                }
            }
			else if (fi >= sizeof(fdp) || waitlen >= sizeof(fdp))
			{
				CheckAndAdd();
				ContextReset();
				return;
			}

			if (mode == 0 && (BYTE)buff[i] == pComm->m_startCode) /* begin for FDP */
			{
				CheckAndAdd();
				FdpReset();
			}
			else if (mode == 1)	/* middle and end for FDP */
			{
				if (pComm->m_parseMode == PM_BIN)
				{
					if (waitlen == 0)
					{
						if ((unsigned char)buff[i] < FD_CODE_INVALID)
						{
							waitlen = 4 * 4 + (buff[i] - FD_CODE_MCFD0) * 4 - 1;
							fdp[fi++] = buff[i];
							bRetry = FALSE;
						}
						else if ((unsigned char)buff[i] < FD_BCODE_INVALID)
						{
							waitlen = 4 * 4 + (buff[i] - FD_BCODE_MCFD0) * 4 - 1;
							fdp[fi++] = buff[i];
							bRetry = FALSE;
						}
						else
						{
							mode = 0;
						}
						continue;
					}
					fdp[fi++] = buff[i];
					waitlen--;
					if (!waitlen)
					{
						AddFdpMsg(outstr);

#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
						if (pMainDlg->m_bOutDebug && pMainDlg->m_bOutDebugType[1])
						{
							char out[128];
							sprintf(out, "[FDP] %s\n", outstr);
							OutputDebugString(out);
						}
#endif
						ContextReset();
					}
				}
				else if (buff[i] == 0x0A) /* end for FDP */
				{
					mode = 0;
					fdp[fi++] = 0x00;
					pMainDlg->AddFdpMsg(fdp);

#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
					if (pMainDlg->m_bOutDebug && pMainDlg->m_bOutDebugType[1])
					{
						sprintf(outstr, "[FDP] %s\n", fdp);
						OutputDebugString(outstr);
					}
#endif
					ContextReset();
				}
				else /* middle for FDP */
				{
					fdp[fi++] = buff[i];
				}
			}
			else if (mode == 0 && buff[i] == 28) /* begin for ANSI escape */
			{
				CheckAndAdd();
				AnsiReset();
			}
			else if (mode == 2 && buff[i] == 29) /* end for ANSI escape */
			{
#if defined(INC_OS_PROFILE) || defined(INC_REPORT) // [LV]PROFILE or [LV]REPORT
				if (ai < 1024)
				{
					char temp[1024];

					memset(temp, 0x00, sizeof(temp));
					memcpy(temp, aibuff, ai);
					pMainDlg->m_dlgVT100.ParseVT100(temp, ai);
				}
#endif
				ContextReset();
			}
			else if (mode == 2) /* middle for ANSI */
			{
				if ((BYTE)buff[i] == pComm->m_startCode) /* begin for FDP */
				{
					CheckAndAdd();
					FdpReset();
					continue;
				}

				if (ai < sizeof(aibuff))
				{
					aibuff[ai++] = buff[i];
				}
				else
				{
					CheckAndAdd();
					ContextReset();
				}
			}
			else /* for MDP */
			{
				if ((BYTE)buff[i] == pComm->m_startCode) /* begin for FDP */
				{
					CheckAndAdd();
					FdpReset();
					continue;
				}
				else if (buff[i] == 0x08)
				{
					if (mi > 0)
					{
						mi--;
					}
				}
				else if (buff[i] == 0x0D || buff[i] == 0x0A)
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
					mdp[mi++] = 0x00;

					CheckAndAddMdpMsg(mdp);

#if defined(INC_OUTDBGSTR) // [LV]OUTDBGSTRING
					if (pMainDlg->m_bOutDebug && pMainDlg->m_bOutDebugType[0])
					{
						sprintf(outstr, "[MDP] %s\n", mdp);
						OutputDebugString(outstr);
					}
#endif
					mi = 0;
					ContextReset();
				}
				else if (buff[i] == 0x09) /* tab --> 4 space*/
				{
					int space = 4 - (mi & 0x03);
					while (space--)
					{
						mdp[mi++] = ' ';
					}
				}
				else if (buff[i] <= 128 && buff[i] >= ' ')
				{
					mdp[mi++] = buff[i];

					if (mi >= sizeof(mdp) - 3)
					{
						mi--;
					}
				}
				else if (!bRetry && i > maxSchIdx)
				{
					int j, k;

					mi = 0;
					ContextReset();

					if (i > 16 && i + 5 < size)
					{
						for (j = i - 1; j > (int)(i - 29); j--) // warning C4018: '>': signed/unsigned mismatch
						{
							for (k = 0; k < 5; k++)
							{
								if (!memcmp(&buff[j], fdpPattern[k], 5))
								{
									bRetry = TRUE;
									i = j - 1;
									maxSchIdx = i + 30;
									goto extLoop;
								}
							}
						}
						//DPRINT ("%02X, invalid case, %p\n", buff[i], &buff[i]);
					}
				extLoop:;
				}
			}
		}
	}
}

#if defined(PSASN1) //ASN.1 For PS
static UINT8    PSBuf[2 * PSLOG_MAX_SIZE];
static UINT32   PSBufLength = 0;
static BOOL     PSBufUsed = FALSE;
static UINT32   PSBufSize = 0;
static UINT8    PSBufType = 0;
static UINT32   PSBufTime = 0;
static UINT32   PSBufIndex = 0;
#endif

void AllContextReset (void)
{
    mi = 0;
    ContextReset ();
#if defined(PSASN1) //ASN.1 For PS
    PSBufLength = 0;
    PSBufUsed = FALSE;
    PSBufSize = 0;
    PSBufType = 0;
    PSBufTime = 0;
    PSBufIndex = 0;
#endif
}

void CComm::DataProc (char *buff, UINT32 size)
{
#if defined(PSASN1) //ASN.1 For PS
    UINT32  DMStart = 0;
    UINT32  DMLength = 0;
    UINT32  PSStart = 0;
    UINT32  PSLength = 0;

    UINT32  PSLogSize = 0;
    UINT8   PSLogType = 0;
    UINT32  PSLogTime = 0;
    UINT32  PSLogIdx = 0;

    if (NULL == buff || 0 == size)
        return;

    for (UINT32 i = 0; i < size; i++)
    {
        if (PSBufUsed) // buffer remains
        {
            switch (PSBufLength)
            {
            case 0: // start of frame header
            case 1:
            case 2:
            case 3:
                if (0x7F == (UINT8)buff[i]) // check delimiter
                {
                    PSBuf[PSBufLength] = buff[i];
                    PSBufLength++;
                }
                else
                {
                    if (0 < PSBufLength)
                        DmProc((char *)PSBuf, PSBufLength);
                    PSBufUsed = FALSE;
                    PSBufLength = 0;
                    DMStart = i;
                    DMLength = 1;
                }
                break;

            case 4:
            case 5:
            case 6:
                PSBuf[PSBufLength] = buff[i];
                PSBufLength++;
                break;

            case 7: // end of frame header
                PSBuf[PSBufLength] = buff[i];
                PSBufLength++;
                PSBufSize = dec_ulong_value(&PSBuf[PSBufLength - 4]);
                if (PSLOG_MAX_SIZE < FRAME_HEADER_LEN + PSBufSize) // too long
                {
                    DmProc((char *)PSBuf, PSBufLength);
                    PSBufUsed = FALSE;
                    PSBufLength = 0;
                    DMStart = i + 1;
                    DMLength = 0;
                }
                break;

            case 8: // start of common header
            case 9:
                PSBuf[PSBufLength] = buff[i];
                PSBufLength++;
                if (0x00 != (UINT8)buff[i] && 0xFF != (UINT8)buff[i]) // check more
                {
                    DmProc((char *)PSBuf, PSBufLength);
                    PSBufUsed = FALSE;
                    PSBufLength = 0;
                    DMStart = i + 1;
                    DMLength = 0;
                }
                break;

            case 10:
                PSBufType = buff[i];
                PSBuf[PSBufLength] = buff[i];
                PSBufLength++;
                break;

            case 11:
            case 12:
            case 13:
                PSBuf[PSBufLength] = buff[i];
                PSBufLength++;
                break;

            case 14:
                PSBuf[PSBufLength] = buff[i];
                PSBufLength++;
                PSBufTime = dec_ulong_value(&PSBuf[PSBufLength - 4]);
                break;

            case 15:
            case 16:
            case 17:
                PSBuf[PSBufLength] = buff[i];
                PSBufLength++;
                break;

            case 18: // end of common header
                PSBuf[PSBufLength] = buff[i];
                PSBufLength++;
                PSBufIndex = dec_ulong_value(&PSBuf[PSBufLength - 4]);
                break;

            default: // log body
                PSBuf[PSBufLength] = buff[i];
                PSBufLength++;
                if (FRAME_HEADER_LEN + PSBufSize <= PSBufLength) // process PS log
                {
                    if (pMainDlg)
                    {
                        pMainDlg->AddPsLog(PSBufLength, PSBuf, PSBufType, PSBufIndex, PSBufTime);
                    }
                    PSBufUsed = FALSE;
                    PSBufLength = 0;
                    DMStart = i + 1;
                    DMLength = 0;
                }
                break;
            }
        }
        else // buffer processed
        {
            switch (PSLength)
            {
            case 0: // start of frame header
            case 1:
            case 2:
            case 3:
                if (0x7F == (UINT8)buff[i]) // check delimiter
                    PSLength++;
                else
                {
                    DMLength += 1 + PSLength;
                    PSLength = 0;
                }
                break;

            case 4:
            case 5:
            case 6:
                PSLength++;
                break;

            case 7: // end of frame header
                PSLength++;
                PSLogSize = dec_ulong_value((UINT8 *)&buff[i - 3]);
                if (PSLOG_MAX_SIZE < FRAME_HEADER_LEN + PSLogSize) // discard too long frame
                {
                    DMLength += PSLength;
                    PSLength = 0;
                }
                PSStart = i - 7;
                break;

            case 8: // start of common header
            case 9:
                if (0x00 == (UINT8)buff[i] || 0xFF == (UINT8)buff[i]) // check more
                    PSLength++;
                else // discard
                {
                    DMLength += 1 + PSLength;
                    PSLength = 0;
                }
                break;

            case 10:
                PSLogType = buff[i];
                PSLength++;
                break;

            case 11:
            case 12:
            case 13:
                PSLength++;
                break;

            case 14:
                PSLength++;
                PSLogTime = dec_ulong_value((UINT8 *)&buff[i - 3]);
                break;

            case 15:
            case 16:
            case 17:
                PSLength++;
                break;

            case 18: // end of common header
                PSLength++;
                PSLogIdx = dec_ulong_value((UINT8 *)&buff[i - 3]);
                if (0 < DMLength) // process DM log
                {
                    DmProc(&buff[DMStart], DMLength);
                    DMLength = 0;
                }
                break;

            default: // log body
                PSLength++;
                if (FRAME_HEADER_LEN + PSLogSize <= PSLength) // process PS log
                {
                    if (pMainDlg)
                    {
                        pMainDlg->AddPsLog(PSLength, (UINT8 *)&buff[PSStart], PSLogType, PSLogIdx, PSLogTime);
                    }
                    PSLength = 0;
                    DMStart = i + 1;
                    DMLength = 0;
                    PSStart = i + 1;
                }
                break;
            }
        }
    }

    if (!PSBufUsed)
    {
        if (0 < DMLength) // process DM log
        {
            DmProc(&buff[DMStart], DMLength);
        }
        if (0 < PSLength) // copy to buffer; process later
        {
            memcpy_s(PSBuf, sizeof(PSBuf), &buff[size - PSLength], PSLength);
            PSBufLength = PSLength;
            PSBufUsed = TRUE;
            PSBufSize = PSLogSize;
            PSBufType = PSLogType;
            PSBufTime = PSLogTime;
            PSBufIndex = PSLogIdx;
        }
    }
#else
	DmProc(buff, size);
#endif // defined(PSASN1)
}

//#define FILE_LOG_TEST

UINT CComm::WatchCommThread(LPVOID lparam)
{
#define BUF_SIZE	(512*1024)
	char	buff[BUF_SIZE];
	UINT32	cTime;
	UINT32	total = 0, pTime = 0;

	CComm	*pComm=(CComm*)lparam;
	CString str;
	int		noOfRead;
	
	pTime = timeGetTime ();

#ifdef FILE_LOG_TEST
    FILE *fp = fopen ("d:\\teraterm.log", "rb");
#endif

    if (pComm->m_comMode == CM_PIPE)
    {
        if (!os_pipe_server_create (PIPE_SIM_PORT))
        {
            AfxMessageBox ("Cannot create pipe !");
            pComm->m_bThreadFlag = FALSE;
        }
    }

	while(pComm->m_bThreadFlag)
	{
        noOfRead = 0;
#ifdef FILE_LOG_TEST
        if (fp)
        {
            noOfRead = fread (&buff[0], 1, BUF_SIZE, fp);
            if (noOfRead == 0)
            {
                fclose (fp);
            }
        }
        else
#endif            
        if (pComm->m_comMode == CM_PIPE)
        {
            noOfRead = BUF_SIZE;
            if (!os_pipe_read (PIPE_SIM_PORT, S_READ, &buff[0], (int*)&noOfRead))
            {
                if (pComm->m_bThreadFlag)
                {
                    os_pipe_server_create (PIPE_SIM_PORT);
                }
                else
                {
                    break;
                }
            }

            if (!noOfRead)
            {
                Sleep (1);
            }
        }
        else if (pComm->m_comMode == CM_TCP)
        {
			if (m_ipv6)
			{
				extern int  RetVal, AddrLen, AmountToSend;

				int AmountRead;
				memset(buff, 0x00, BUF_SIZE);
				if (ConnSocket == INVALID_SOCKET)
				{
					//AfxMessageBox(_T("INVALID_SOCKET"));
					AmountRead = 0;
				}
				else
				{
					AmountRead = recv(ConnSocket, buff, BUF_SIZE, 0);
					if (AmountRead > 1024 * 10)
						AmountRead = SOCKET_ERROR;
				}

				if (AmountRead == SOCKET_ERROR) {
					closesocket(ConnSocket);
					AmountRead = 0;
					ConnSocket = INVALID_SOCKET;
				}

				if (AmountRead == 0) {

				}
				else
				{
					noOfRead = sizeof(buff);
					os_pipe_receive(&pMainDlg->m_fifo, buff, (UINT32*)&noOfRead);
					noOfRead = AmountRead;
				}

			}
			else
			{
				if (pMainDlg->m_sockRemote.m_bConnect)
				{
					noOfRead = sizeof(buff);
					os_pipe_receive(&pMainDlg->m_fifo, buff, (UINT32*)&noOfRead);
				}
			}
		}
		else
		{
			ReadFile(pComm->m_hComm, &buff[0], BUF_SIZE, (DWORD*)&noOfRead, NULL);
		}


        if (pComm->m_opMode == OM_DM)
        {
    		if (noOfRead)
    		{			
    			DataProc (buff, noOfRead);			
    			total += noOfRead;			
    		}
    		else
    		{			
    			Sleep (10);
    		}

    		cTime = timeGetTime ();
    		if (cTime - pTime >= 1000)
    		{			
    			pMainDlg->DisplayRs232BusLoad (total, cTime - pTime);
    			pTime = cTime;
    			total = 0;
    		}
        }
        else /* for OP_TERM */
        {
            if (noOfRead)
            {                           
#if defined(INC_TERMINAL) // [LV]TERMINAL
                pMainDlg->RcvTermString (buff, noOfRead);
#endif
            }
            else
            {         
                Sleep (10);
            }
        }
        
#if 0 // test
		if (1)
		{
			static UINT32	cnt1 = 0, cnt2 = 0;
			UINT32			i, sz;
            char            str[128];
			
			char			level[6] = {'I', 'N', 'T', 'W', 'E', 'C'};
			char			level2[8] = {'~', '!', '@', '*', '-', ' ','&','#'};

            #define NO1 10 
            #define NO2 1000000            

			for (i = 0; i < NO1; i++)
			{
				sprintf (str, "%08X %c:Example Test %d", cnt1, level[rand()%6], cnt1);			
				pMainDlg->AddMdpMsg (str);

                sz = sprintf (str, "This is an test ...%d\r", rand());
                pMainDlg->RcvTermString (str, sz);
                cnt1++;
			}

			for (i = 0; i < NO2; i++)
			{
				sprintf (str, "%09X%cTEST%03d 12345678 22222222 33333333 44444444", cnt2, level2[rand()%8], cnt2&0xFFFF);
				pMainDlg->AddFdpMsg (str);
                cnt2++;
			}
			
		}
        else
        {
            static UINT32 cnt = 0;
            char    str[128];
            float   val = sin ((float)cnt/10.0f)*100.0f+rand()/655;
            float   val1 = sin ((float)cnt/3.0f)*100.0f+rand()/655;
            float   val2 = sin ((float)cnt/15.0f)*100.0f+rand()/655;
            float   val3 = sin ((float)cnt/55.0f)*100.0f+rand()/655;            
            
//            sprintf (str, "%08X GRAPH   %08X %08X %08X %08X", cnt++, (int)val,(int)val1,(int)val2,(int)val3);
            sprintf (str, "%08X GRAPH%d   %d %d %d %d", cnt++, cnt%10,(int)val,(int)val1,(int)val2,(int)val3);            
            pMainDlg->AddFdpMsg (str);
            Sleep (10);
        }
#endif
	}

    os_pipe_server_close (PIPE_SIM_PORT);
	return true;
}

bool CComm::PortOpen(int port, int brate)
{
	DWORD dwError;
	CString str;

    if (m_comMode != CM_SERIAL)
    {
        AfxMessageBox ("Current Mode is not serial Mode, Cannot open serial port !!");
        return FALSE;
    }

	str.Format("\\\\.\\COM%d",port);
	
	m_hComm = CreateFile(str,GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);

   	if(m_hComm == INVALID_HANDLE_VALUE)
    {
		dwError = GetLastError();
		//AfxMessageBox("시리얼 포트가 이미 사용중이거나 열수가 없습니다. 다른포트를 설정하여주세요",MB_OK); 
	    return false;
	} 

	if (!SetCommPort(brate, 1))
	{        
		return false;
	}
    m_portnum = port;
    m_baudrate = brate;
	//SetCommMask (m_hComm, EV_RXCHAR);
	SetupComm (m_hComm, 512*1024, 40960);
	PurgeComm (m_hComm, PURGE_TXABORT|PURGE_TXCLEAR|PURGE_RXABORT|PURGE_RXCLEAR);
		
	return true;
	
}

bool CComm::ChangeBaudRate (int baud)
{
    if (!SetCommPort (baud, 1))
    {        
        return false;
    }
    m_baudrate = baud;
    return true;
}

void CComm::PortClose(BOOL bSendClose)
{
	if (m_comMode == CM_PIPE)
    {
        os_pipe_server_close (PIPE_SIM_PORT);
        m_comMode = CM_SERIAL;
	}
    else if (m_comMode == CM_TCP)
    {
		if (m_ipv6)
		{
			closesocket(ConnSocket);
		}
		else
		{
			pMainDlg->m_sockRemote.Close();
		}
        m_comMode = CM_SERIAL;
    }
    else if (m_hComm != INVALID_HANDLE_VALUE)
	{
        if (bSendClose)
        {
            #define FDP_OFF  "debug fd off\r"
            WriteData ((BYTE*)FDP_OFF, sizeof(FDP_OFF)-1);
        }
        
		StopMonitoring();
        SetCommMask(m_hComm, 0);
        PurgeComm(m_hComm, PURGE_TXABORT | PURGE_TXCLEAR | PURGE_RXABORT | PURGE_RXCLEAR);
		CloseHandle(m_hComm);
		m_hComm = INVALID_HANDLE_VALUE;

	}
}

bool CComm::SetCommPort(DWORD Baudrate, DWORD Timeout)
{
	int fSuccess;
	COMMTIMEOUTS CommTimeOut;	

	DCB LdpDcb;

	LdpDcb.DCBlength = sizeof(LdpDcb);
	GetCommState(m_hComm, &LdpDcb);

	LdpDcb.BaudRate = Baudrate;
	LdpDcb.ByteSize = 8;
	LdpDcb.fDtrControl = DTR_CONTROL_DISABLE;
    LdpDcb.fRtsControl = RTS_CONTROL_DISABLE; 
    LdpDcb.StopBits = ONESTOPBIT;
    LdpDcb.Parity = NOPARITY;
	LdpDcb.fDsrSensitivity = 0;
    LdpDcb.fOutxCtsFlow = 0;
	LdpDcb.fOutxDsrFlow = 0;
	LdpDcb.fInX = 0;
	LdpDcb.fOutX = 0;

	
	fSuccess = SetCommState (m_hComm, &LdpDcb);		
		
	if (!fSuccess) 
	{
		//AfxMessageBox(" Error : Setting the ComPort for LDP ",MB_OK); 
		AfxMessageBox ("설정할수 없는 값으로 설정을 시도 했습니다. (예,속도 230400bps)");
		false;
	}
     
	CommTimeOut.ReadIntervalTimeout = 0;
	CommTimeOut.ReadTotalTimeoutMultiplier = 0;
	CommTimeOut.ReadTotalTimeoutConstant = Timeout;
    CommTimeOut.WriteTotalTimeoutMultiplier = 0;
	CommTimeOut.WriteTotalTimeoutConstant = 0;	
	
	fSuccess = SetCommTimeouts (m_hComm, &CommTimeOut);

	if(!fSuccess)
	{
//		AfxMessageBox(" Error : Setting the Timeout of the ComPort for LDP",MB_OK); 
		return false;
	}
	return true;
}

DWORD CComm::WriteData(BYTE *data,int len)
{
	DWORD dwBytesWritten;

    if (m_comMode == CM_SERIAL && m_hComm == INVALID_HANDLE_VALUE)
    {
        return 0;
    }

    if (m_comMode == CM_PIPE)
    {
        os_pipe_write (PIPE_SIM_PORT, S_WRITE, (char*)data, len);
    }
	else if (m_comMode == CM_TCP)
	{

		if (m_ipv6)
		{
			int RetVal,  AmountToSend;
			char Buffer[512];

			if (ConnSocket == INVALID_SOCKET)
			{
				//AfxMessageBox(_T("INVALID_SOCKET"));
			}
			else
			{
				//memcpy(Buffer, data, len);
				AmountToSend = sprintf_s(Buffer, sizeof(Buffer), "%s", data);
				RetVal = send(ConnSocket, Buffer, AmountToSend, 0);
				if (RetVal == SOCKET_ERROR) {
					//AfxMessageBox(_T("SOCKET_ERROR [Send]"));
					ConnSocket = INVALID_SOCKET;
					closesocket(ConnSocket);
				}
			}

		}else
		{
			if (pMainDlg->m_sockRemote.m_bConnect)
			{
				pMainDlg->m_sockRemote.Send(data, len);
			}
		}
	}
    else
    {
        if (m_baudrate < 3500000)
        {
        	WriteFile(m_hComm,data,len,&dwBytesWritten,NULL);
        	return dwBytesWritten;
        }
        else
        {
        	while (len--)
        	{
        		WriteFile (m_hComm,data++,1,&dwBytesWritten,NULL);
        	}
        }
    }
	return 1;
}

DWORD CComm::WriteDataNoDelay (BYTE *data,int len)
{
	DWORD dwBytesWritten;

    if (m_comMode == CM_SERIAL && m_hComm == INVALID_HANDLE_VALUE)
    {
        return 0;
    }

    if (m_comMode == CM_PIPE)
    {
        os_pipe_write (PIPE_SIM_PORT, S_WRITE, (char*)data, len);
    }
	else if (m_comMode == CM_TCP)
	{
		//if (pMainDlg->m_sockRemote.m_bConnect)
#if 0
		{
			pMainDlg->m_sockRemote.Send(data, len);
		}
#else
		{
			pMainDlg->m_sockRemote.Send(data, len, 0);
		}
#endif
	}
    else
    {
    	WriteFile(m_hComm,data,len,&dwBytesWritten,NULL);
    }
    return 1;
}

bool CComm::WriteBYTE(BYTE data)
{
    return WriteData(&data,1) == 1;
}

void CComm::StopMonitoring(void)
{
    DWORD dwExitCode;
    
	m_bThreadFlag = false;
    Sleep (100);

    if (m_thread)
    {
        GetExitCodeThread (m_thread->m_hThread, &dwExitCode);
        if (dwExitCode == STILL_ACTIVE)
        {            
            TerminateThread (m_thread->m_hThread, dwExitCode);
        }
        m_thread = NULL;
    }
}

void CComm::StartMonitoring(OP_MODE opMode, COM_MODE comMode)
{
    if ((comMode == CM_SERIAL && m_hComm == INVALID_HANDLE_VALUE) || m_bThreadFlag)
    {
        return;
    }    
    m_comMode = comMode;
	m_bThreadFlag = true;
    m_opMode = opMode;
	m_thread = AfxBeginThread (WatchCommThread,this,THREAD_PRIORITY_NORMAL);
}

void CComm::SetEOS(BYTE bEOS)
{
	m_EOS = bEOS;
}


void CComm::SetMessagedWnd(HWND hwnd)
{
	m_hMessagedWnd = hwnd;
}

DWORD CComm::GetDataALL(BYTE *data)
{
	DWORD dsize;

	memcpy(data,InQUE,m_QueTail);
	dsize = m_QueTail;
	m_QueTail=0;
	return dsize;
}

DWORD CComm::GetDataToEOS(BYTE *data)
{
	DWORD dsize;

	if(!isInEOS()) return 0;
	
	memcpy(data,InQUE,m_EOS_position);
	dsize = m_QueTail-m_EOS_position;
	memmove(InQUE, InQUE+m_EOS_position, dsize);
	m_QueTail -= m_EOS_position;

	return m_EOS_position;
}

DWORD CComm::isInEOS(void)
{
	DWORD i;
	
	if(!m_EOS) return 0;

	for(i=0;i<m_QueTail;i++){
		if(InQUE[i]==m_EOS){
			m_EOS_position = i+1;
			return i+1;
		}
	}
	return 0;
}

BOOL CComm::ReadByte (BYTE *data)
{
	ULONG readed;

	ReadFile (m_hComm, data,1, &readed, NULL);
	return readed > 0;
}

void CComm::Flush (void)
{
	BYTE temp[4096];
	ULONG readed;
    UINT32 to = 100;

    do
    {
        readed = 0;
	    ReadFile (m_hComm, temp, sizeof(temp), &readed ,NULL);
    }
    while (readed && to--);
}

int CComm::GetPortNum()
{
    if (m_comMode == CM_SERIAL && m_hComm != INVALID_HANDLE_VALUE)
    {
        return m_portnum;
    }
    return -1;
}

UINT32 CComm::GetBaudRate()
{
    if (m_comMode == CM_SERIAL && m_hComm != INVALID_HANDLE_VALUE)
    {
        return m_baudrate;
    }
    return 0;
}
