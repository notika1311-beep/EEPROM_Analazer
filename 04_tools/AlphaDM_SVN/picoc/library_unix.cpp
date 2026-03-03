#include "stdafx.h"
#include "interpreter.h"

#include "..\resource.h"
#include "..\R2DDlg.h"

extern CR2DDlg *pMainDlg;
extern unsigned long mdpLine;

void UnixSetupFunc()
{    
}

void Ctest (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs) 
{
    printf("test(%d)\n", Param[0]->Val->Integer);
    Param[0]->Val->Integer = 1234;
}

void Clineno (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs) 
{
    ReturnValue->Val->Integer = Parser->Line;
}

void Clogclear (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs) 
{
    pMainDlg->ClearLog ();
    mdpLine = 0;
}

void Clogsave (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs) 
{
    pMainDlg->m_saveFileName = (const char *)Param[0]->Val->Pointer;
    pMainDlg->LogSave (FALSE);
}

void Clogsaveandclear (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs) 
{
    pMainDlg->m_saveFileName = (const char *)Param[0]->Val->Pointer;
    pMainDlg->LogSaveAndClear ();
    mdpLine = 0;
}

void CGetSerialPortNum (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs) 
{
    ReturnValue->Val->Integer = pMainDlg->m_comm.GetPortNum();
}

void CGetSerialBaudRate (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs) 
{
    ReturnValue->Val->Integer = pMainDlg->m_comm.GetBaudRate();
}

void CGetSerialPortList (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs) 
{
    int i;
    int p = 0;
    int portCnt = pMainDlg->m_cboPort.GetCount();
    int listCnt = Param[0]->Val->Integer;
    int *portList = (int *)Param[1]->Val->Pointer;
    char text[64];
    if (0 < portCnt && 0 < listCnt && NULL != portList)
    {
        for (i = 0; i < portCnt && p < listCnt; i++)
        {
            if (0 < pMainDlg->m_cboPort.GetLBText(i, text))
            {
                portList[p++] = atoi(text);
            }
        }
    }
    ReturnValue->Val->Integer = (0 <= portCnt) ? p : portCnt;
}

void CScanSerialPorts (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs) 
{
    if (!pMainDlg->m_bConnect)
    {
        if (pMainDlg->FindPort(SEARCH_ANY))
        {
            CGetSerialPortList(Parser, ReturnValue, Param, NumArgs);
        }
        else
        {
            ReturnValue->Val->Integer = 0;
        }
    }
    else
    {
        ReturnValue->Val->Integer = -1;
    }
}

/* list of all library functions and their prototypes */
struct LibraryFunction UnixFunctions[] =
{
    { Ctest,                "void test(int);" },
    { Clineno,              "int lineno();" },
    { Clogclear,            "void logclear();" },
    { Clogsave,             "void logsave(char *);" },
    { Clogsaveandclear,     "void logsaveandclear(char *);" },
    { CGetSerialPortNum,    "int GetSerialPortNum();" },
    { CGetSerialBaudRate,   "int GetSerialBaudRate();" },
    { CGetSerialPortList,   "int GetSerialPortList(int, int *);" },
    { CScanSerialPorts,     "int ScanSerialPorts(int, int *);" },
    { NULL,                 NULL }
};

void PlatformLibraryInit()
{
    IncludeRegister("picoc_unix.h", &UnixSetupFunc, &UnixFunctions[0], NULL);
}
