#include "stdafx.h"
#include "picoc.h"
#include "interpreter.h"

#include "..\resource.h"
#include "..\R2DDlg.h"

extern CR2DDlg *pMainDlg;

#ifdef USE_READLINE
#include <readline/readline.h>
#include <readline/history.h>
#endif

/* mark where to end the program for platforms which require this */
jmp_buf         PicocExitBuf;
static char     printfBuff[4096];
static int      printfPtr = 0;
static OUT_DIR  printfDir = CONSOLE;
static char     printfOpt[256] = "alphadm_stdout.txt";
static char     ipAddr[32];
static int      ipPort;
unsigned long   mdpLine = 0;
static long     graphData[4];
static long     graphIdx = 0;
static char     graphOpt[256] = "<SCRIPT>";
static TERM_DIR termDir = TD_DM;
static int      commPort;
static int      commBaudRate;

UINT32 termGetSize (void)
{
    switch (termDir)
    {
    case TD_DM:
        return pMainDlg->m_mdpMsgInfoList.size ();
        
    case TD_TERM:
        return pMainDlg->m_dlgTerm.m_termMsgList.size ();
    }

    return 0;
}

void termAddMsg (char *msg)
{
    switch (termDir)
    {
    case TD_DM:
        pMainDlg->AddMdpMsg (msg);
        return;
        
    case TD_TERM:
        pMainDlg->m_dlgTerm.AddTermMsg (msg);
        return;
    }
}

void termSendString (char *str, int size)
{
    switch (termDir)
    {
    case TD_DM:
        pMainDlg->SendString (str, size);
        return;
        
    case TD_TERM:
        pMainDlg->m_dlgTerm.SendString (str, size);
        return;
    }
}

void termGetString (char *str, int line)
{
    char temp[sizeof(MDP_MSG_INFO)];
    
    switch (termDir)
    {
    case TD_DM:    
        pMainDlg->m_mdpMsgInfoList.get (temp, line);
        strncpy (str, temp, 127);
        str[127] = 0;
        return;
        
    case TD_TERM:
        strncpy (str, pMainDlg->m_dlgTerm.m_termMsgList[line].str, 127);
        str[127] = 0;
        return;
    }        
}

void PlatformSetInputDirection (int dir)
{
    termDir = (TERM_DIR)dir;
}

void PlatformInit (void)
{
    printfPtr = 0;
    printfDir = CONSOLE;
    mdpLine = 0;
    graphIdx = 0;
    termDir = TD_DM;
}

char *PlatformGetPrintfOption (void)
{
    return printfOpt;
}

int PlatformGetPrintDirection (void)
{
    return printfDir;
}

void PlatformSetGraphData (long val, int bDisp)
{
    if (!graphIdx && bDisp)
    {
        return;
    }

    if (!bDisp)
    {
        graphData[graphIdx++] = val;
    }
    
    if (graphIdx == 4 || bDisp)
    {    
        char buff[128];
        
        if (pMainDlg->FindGraphFromFdpStr (graphOpt) < 0)
        {
            pMainDlg->SendMessage (WM_CREATE_GRAPH, 0, (long)graphOpt);
        }
        if (pMainDlg->m_numViewMode && !pMainDlg->m_numSaveAsHex)
        {
            switch (graphIdx)
            {
            case 1:
                sprintf (buff, "%08X %-8s %10d", 
                pMainDlg->GetModemTimeStamp (), graphOpt, graphData[0]);
                break;                
                
            case 2:
                sprintf (buff, "%08X %-8s %10d %10d", 
                pMainDlg->GetModemTimeStamp (), graphOpt, graphData[0], graphData[1]);
                break;

            case 3:
                sprintf (buff, "%08X %-8s %10d %10d %10d", 
                pMainDlg->GetModemTimeStamp (), graphOpt, graphData[0], graphData[1], graphData[2]);
                break;
                
            case 4:
                sprintf (buff, "%08X %-8s %10d %10d %10d %10d", 
                pMainDlg->GetModemTimeStamp (), graphOpt, graphData[0], graphData[1], graphData[2], graphData[3]);
                break;
            }
        }
        else
        {
            switch (graphIdx)
            {
            case 1:
                sprintf (buff, "%08X %-8s %08X", 
                pMainDlg->GetModemTimeStamp (), graphOpt, graphData[0]);
                break;

            case 2:
                sprintf (buff, "%08X %-8s %08X %08X", 
                pMainDlg->GetModemTimeStamp (), graphOpt, graphData[0], graphData[1]);
                break;

            case 3:
                sprintf (buff, "%08X %-8s %08X %08X %08X", 
                pMainDlg->GetModemTimeStamp (), graphOpt, graphData[0], graphData[1], graphData[2]);
                break;
                
            case 4:
                sprintf (buff, "%08X %-8s %08X %08X %08X %08X", 
                pMainDlg->GetModemTimeStamp (), graphOpt, graphData[0], graphData[1], graphData[2], graphData[3]);
                break;
            }
        }
        pMainDlg->AddFdpMsg (buff); 
        
        graphIdx = 0;
    }
}

char *PlatformSetPrintDirection (int dir, char *opt)
{
    printfDir = (OUT_DIR)dir;
    
    switch (dir)
    {
    case SHELL:
        if (opt && opt[0])
        {
            if (opt[0] == '(')
            {
                char buff[256];
                int  i = 0;
                char *tok;
                int  base = 100;

                opt++;

                while (i < sizeof (buff)-1 && *opt && *opt != ')')
                {
                    buff[i++] = *opt++;
                }
                buff[i] = 0;

                if (*opt == ')') opt++;

                if (buff[0])
                {
                    tok = strtok (buff, ":");
                    commPort = atoi (tok);
                    tok = strtok (NULL, ":");
                    commBaudRate = atoi (tok);

                    pMainDlg->SendMessage (WM_PORT_CONNECT, commPort, commBaudRate);
                    while (base-- && pMainDlg->m_comm.m_hComm == INVALID_HANDLE_VALUE) Sleep (10);
                }
                else
                {
                    pMainDlg->SendMessage (WM_PORT_DISCONNECT, 0, 0);
                    while (base-- && pMainDlg->m_comm.m_hComm != INVALID_HANDLE_VALUE) Sleep (10);
                }

                return opt;
            }
        }
        break;

    case DISK:
        if (opt && opt[0])
        {
            if (opt[0] == '(')
            {
                int   i = 0;
                
                opt++;
                
                while (i < sizeof (printfOpt)-1 && *opt && *opt != ')')
                {
                    printfOpt[i++] = *opt++;
                }
                printfOpt[i] = 0;
                
                if (*opt == ')') opt++;
                return opt;
            }            
        }
        break;

    case TCP:
    case UDP:
        if (opt && opt[0])
        {
            char buff[256];
            
            if (opt[0] == '(')
            {
                int   i = 0;
                char *tok;

                mdpLine = termGetSize ();
                
                opt++;
                
                while (i < sizeof (buff)-1 && *opt && *opt != ')')
                {
                    buff[i++] = *opt++;
                }
                buff[i] = 0;                
                
                if (*opt == ')') opt++;

                if (buff[0])
                {
                    int param[3], base = 100;
                    
                    tok = strtok (buff, ":");
                    strcpy (ipAddr, tok);
                    tok = strtok (NULL, ":");
                    ipPort = atoi (tok);

                    param[0] = (int)ipAddr;
                    param[1] = (int)ipPort;

                    if (dir == TCP)
                    {
                        if (!pMainDlg->m_sock.m_bConnect)
                        {
                            pMainDlg->SendMessage (WM_SOCKET_CONTROL, 1, (int)param);
                            while (base-- && !pMainDlg->m_sock.m_bConnect) Sleep (10);
                        }
                        else
                        {
                            P_PRINTF ("TCP already connected to %s:%d\n", ipAddr, ipPort);
                        }
                    }
                    else
                    {
                        tok = strtok (NULL, ":");
                        param[2] = atoi (tok);
                        pMainDlg->SendMessage (WM_SOCKET_CONTROL, 3, (int)param);
                    }
                }
                else 
                {
                    if (dir == TCP)
                    {
                        if (pMainDlg->m_sock.m_bConnect)
                        {
                            pMainDlg->SendMessage (WM_SOCKET_CONTROL, 0, 0);
                        }
                    }
                    else
                    {
                        pMainDlg->SendMessage (WM_SOCKET_CONTROL, 2, 0);
                    }
                }
                
                return opt;
            }                        
        }        
        break;

    case GRAPH:
        if (opt && opt[0])
        {
            if (opt[0] == '(')
            {
                int   i = 0;
                
                opt++;
                
                while (i < sizeof (graphOpt)-1 && *opt && *opt != ')')
                {
                    graphOpt[i++] = *opt++;
                }
                graphOpt[i] = 0;
                
                if (*opt == ')') opt++;
                return opt;
            }            
        }
        break;        
    }

    return opt;
}

void PlatformCleanup()
{
}

/* get a line of interactive input */
char *PlatformGetLine(char *Buf, int MaxLen, const char *Prompt)
{    
#if 1
    int     to = 100;

    if (!Buf) return 0;
    
    while (--to && mdpLine+1 > termGetSize ()) 
    {
        Sleep (10);
    }
    
    if (!to)
    {
        Buf[0] = 0;
        return 0;
    }

    termGetString (Buf, mdpLine);

    mdpLine++;
    
    return Buf;
#else
#ifdef USE_READLINE
    if (Prompt != NULL)
    {
        /* use GNU readline to read the line */
        char *InLine = readline(Prompt);
        if (InLine == NULL)
            return NULL;
    
        Buf[MaxLen] = '\0';
        strncpy(Buf, InLine, MaxLen-1);
        strncat(Buf, "\n", MaxLen-1);
        
        if (InLine[0] != '\0')
            add_history(InLine);
            
        free(InLine);
        return Buf;
    }
#endif

    if (Prompt != NULL)
        P_PRINTF("%s", Prompt);

    fflush(stdout);
    return fgets(Buf, MaxLen, stdin);
#endif    
}

/* get a character of interactive input */
int PlatformGetCharacter()
{
#if 1
    return 0;
#else
    fflush(stdout);
    return getchar();
#endif    
}

/* write a character to the console */
void PlatformPutc(unsigned char OutCh, union OutputStreamInfo *Stream)
{
    if (!(printfDir == CONSOLE && OutCh == '\n') && OutCh != '\f' && printfPtr < sizeof (printfBuff)-1)
    {
        printfBuff[printfPtr++] = OutCh;
    }
    else
    {
        printfBuff[printfPtr] = 0;
        switch (printfDir)
        {
        case CONSOLE:
            termAddMsg (printfBuff);
            break;
            
        case SHELL:
            mdpLine = termGetSize ();
            termSendString (printfBuff, printfPtr);
            break;
                
        case MSGBOX:
            AfxMessageBox (printfBuff);
            break;
            
        case DISK:
        {
            FILE *fp = fopen (PlatformGetPrintfOption(), "a");
            if (fp)
            {
                fprintf (fp, "%s", printfBuff);
                fclose (fp);
            }
            break;
        }
        case GRAPH:
            PlatformSetGraphData (0, 1);
            break;
            
        case TCP:
            if (pMainDlg->m_sock.m_bConnect)
            {
                mdpLine = termGetSize ();
                pMainDlg->m_sock.Send (printfBuff, printfPtr);
            }
            break;

        case UDP:
            if (pMainDlg->m_sockUdp.m_bConnect)
            {
                mdpLine = termGetSize ();
                pMainDlg->m_sockUdp.SendTo (
                    printfBuff,
                    printfPtr,
                    pMainDlg->m_sockUdp.m_txPort,
                    pMainDlg->m_sockUdp.m_IpAddr);
            }
            break;
        }
        
        printfPtr = 0;
    }
}

int PlatformSend (unsigned char *buff, int size)
{
    int ret;

    if (printfPtr+size >= sizeof (printfBuff)-2)
    {
        ret = size = sizeof (printfBuff)-2 - printfPtr;
    }
    else
    {
        ret = size;
    }
    
    switch (printfDir)
    {
    case UDP:
    case TCP:
    case DISK:        
    case SHELL:
        while (size--)
        {
            printfBuff[printfPtr++] = *buff++;
        }
        break;
    }
    
    return ret;
}

int PlatformStdioPrintf(const char *Format, ...)
{
	va_list ap;
    char    str[2048], *ps = str;
    int     size;
	
    va_start(ap, Format);
	
    size = _vsnprintf(str, sizeof(str)-1, Format, ap);
	while (*ps) PlatformPutc (*ps++, 0);
	
	va_end (ap);
    
    return size;
}

/* read a file into memory */
char *PlatformReadFile(const char *FileName)
{
    struct stat FileInfo;
    char *ReadText;
    FILE *InFile;
    int BytesRead;
    
    if (stat(FileName, &FileInfo))
        ProgramFail(NULL, "can't read file %s\n", FileName);
    
    ReadText = (char*)malloc(FileInfo.st_size + 1);
    if (ReadText == NULL)
        ProgramFail(NULL, "out of memory\n");
        
    InFile = fopen(FileName, "r");
    if (InFile == NULL)
        ProgramFail(NULL, "can't read file %s\n", FileName);
    
    BytesRead = fread(ReadText, 1, FileInfo.st_size, InFile);
    if (BytesRead == 0)
        ProgramFail(NULL, "can't read file %s\n", FileName);

    ReadText[BytesRead] = '\0';
    fclose(InFile);
    
    return ReadText;    
}

/* read and scan a file for definitions */
void PicocPlatformScanFile(const char *FileName)
{
    char *SourceStr = PlatformReadFile(FileName);

    PicocParse(FileName, SourceStr, strlen(SourceStr), TRUE, FALSE, TRUE);
}

/* exit the program */
void PlatformExit(int RetVal)
{
    PicocExitValue = RetVal;
    longjmp(PicocExitBuf, 1);
}

void PlatformDbgPrintf(const char *Format, ...)
{
	va_list ap;
    char    str[1024];
	
    va_start(ap, Format);
	
    _vsnprintf(str, sizeof(str)-1, Format, ap);
	pMainDlg->AddMdpMsg (str);
	
	va_end (ap);
}

