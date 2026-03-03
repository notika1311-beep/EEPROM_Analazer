#include "stdafx.h"
#include "mmsystem.h"

/* stdlib.h library for large systems - small embedded systems use clibrary.c instead */
#include "../interpreter.h"

#include "..\..\resource.h"
#include "..\..\R2DDlg.h"

extern CR2DDlg *pMainDlg;


#ifndef BUILTIN_MINI_STDLIB

static int ZeroValue = 0;

#ifndef NO_FP
void StdlibAtof(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->FP = atof((const char*)Param[0]->Val->Pointer);
}
#endif

void StdlibAtoi(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = atoi((const char*)Param[0]->Val->Pointer);
}

void StdlibAtol(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = atol((const char*)Param[0]->Val->Pointer);
}

#ifndef NO_FP
void StdlibStrtod(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->FP = strtod((const char*)Param[0]->Val->Pointer, (char**)Param[1]->Val->Pointer);
}
#endif

void StdlibStrtol(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = strtol((const char*)Param[0]->Val->Pointer, (char**)Param[1]->Val->Pointer, Param[2]->Val->Integer);
}

void StdlibStrtoul(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = strtoul((const char*)Param[0]->Val->Pointer, (char**)Param[1]->Val->Pointer, Param[2]->Val->Integer);
}

void StdlibMalloc(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Pointer = malloc(Param[0]->Val->Integer);
}

void StdlibCalloc(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Pointer = calloc(Param[0]->Val->Integer, Param[1]->Val->Integer);
}

void StdlibRealloc(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Pointer = realloc(Param[0]->Val->Pointer, Param[1]->Val->Integer);
}

void StdlibFree(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    free(Param[0]->Val->Pointer);
}

void StdlibRand(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = rand();
}

void StdlibSrand(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    srand(Param[0]->Val->Integer);
}

void StdlibAbort(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ProgramFail(Parser, "abort");
}

void StdlibExit(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    PlatformExit(Param[0]->Val->Integer);
}

void StdlibGetenv(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Pointer = getenv((const char*)Param[0]->Val->Pointer);
}

void StdlibSystem(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = system((const char*)Param[0]->Val->Pointer);
}

#if 0
void StdlibBsearch(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Pointer = bsearch(Param[0]->Val->Pointer, Param[1]->Val->Pointer, Param[2]->Val->Integer, Param[3]->Val->Integer, (int (*)())Param[4]->Val->Pointer);
}
#endif

void StdlibAbs(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = abs(Param[0]->Val->Integer);
}

void StdlibLabs(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = labs(Param[0]->Val->Integer);
}

void LibSleep(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    Sleep (Param[0]->Val->Integer);
}

void LibTimeUs (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{    
    ReturnValue->Val->Integer = (long)(GetPrecisionTime () * 1000000.0);
}

void LibTimeMs (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = timeGetTime ();
}

void LibTimeSec (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    CTime ti = CTime::GetCurrentTime();
    ReturnValue->Val->Integer = ti.GetSecond ();
}

void LibTimeMinute (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    CTime ti = CTime::GetCurrentTime();
    ReturnValue->Val->Integer = ti.GetMinute ();
}

void LibTimeHour (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    CTime ti = CTime::GetCurrentTime();
    ReturnValue->Val->Integer = ti.GetHour ();
}

void LibTimeDay (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    CTime ti = CTime::GetCurrentTime();
    ReturnValue->Val->Integer = ti.GetDay ();
}

void LibTimeMonth (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    CTime ti = CTime::GetCurrentTime();
    ReturnValue->Val->Integer = ti.GetMonth ();
}
void LibTimeYear (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    CTime ti = CTime::GetCurrentTime();
    ReturnValue->Val->Integer = ti.GetYear ();
}

void StdlibAddPlot (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    long param[5] = 
    {
        (long)Param[0]->Val->Pointer,
        (long)Param[1]->Val->Pointer,
        (long)Param[2]->Val->Pointer,
        (long)Param[3]->Val->Pointer,
        (long)Param[4]->Val->UnsignedLongInteger
    };

    pMainDlg->SendMessage (WM_ADD_PLOT, 0, (long)param);
}

void StdlibClearPlot (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->SendMessage (WM_CLEAR_PLOT, 0, (long)Param[0]->Val->Pointer);
}

void LibSetActWin (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    SetActWindow (Param[0]->Val->Integer);
}

void LibSetWinSize (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    SetWindowSize (Param[0]->Val->Integer, Param[1]->Val->Integer);
}

void LibSetWinPos (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    SetWindowPos (Param[0]->Val->Integer, Param[1]->Val->Integer, Param[2]->Val->Integer, Param[3]->Val->Integer);
}

void LibSetWinTitle (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    SetWindowTitle ((char*)Param[0]->Val->Pointer);
}
    
void LibSetWinView (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    SetWindowView (Param[0]->Val->Integer);
}

void LibResetWindow (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ResetWindow (Param[0]->Val->Integer);
}
    
void LibSetLabel (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetLabel (Param[0]->Val->Integer, Param[1]->Val->Integer, Param[2]->Val->Integer, Param[3]->Val->Integer, Param[4]->Val->Integer, (char*)Param[5]->Val->Pointer);
}

void LibSetLabelText (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetLabelText (Param[0]->Val->Integer, (char*)Param[1]->Val->Pointer);
}
    
void LibSetButton (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetButton (Param[0]->Val->Integer, Param[1]->Val->Integer, Param[2]->Val->Integer, Param[3]->Val->Integer, Param[4]->Val->Integer, (char*)Param[5]->Val->Pointer);
}
    
void LibGetButton (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = pMainDlg->m_dlgInterpWin[activeWindow].GetButton (Param[0]->Val->Integer);
}

void LibSetCheckBox (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetCheckBox (Param[0]->Val->Integer, Param[1]->Val->Integer, Param[2]->Val->Integer, Param[3]->Val->Integer, Param[4]->Val->Integer, (char*)Param[5]->Val->Pointer, Param[6]->Val->Integer);
}
    
void LibGetCheckBox (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = pMainDlg->m_dlgInterpWin[activeWindow].GetCheckBox (Param[0]->Val->Integer);
}
    
void LibSetSlider (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetSlider (Param[0]->Val->Integer, Param[1]->Val->Integer, Param[2]->Val->Integer, Param[3]->Val->Integer, Param[4]->Val->Integer, Param[5]->Val->Integer, Param[6]->Val->Integer);
}
    
void LibGetSliderPos (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = pMainDlg->m_dlgInterpWin[activeWindow].GetSliderPos (Param[0]->Val->Integer);
}
    
void LibSetSliderPos (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetSliderPos (Param[0]->Val->Integer, Param[1]->Val->Integer);
}

void LibSetScrBar (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetScrollBar (Param[0]->Val->Integer, Param[1]->Val->Integer, Param[2]->Val->Integer, Param[3]->Val->Integer, Param[4]->Val->Integer, Param[5]->Val->Integer, Param[6]->Val->Integer);
}
    
void LibGetScrBarPos (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = pMainDlg->m_dlgInterpWin[activeWindow].GetScrollBarPos (Param[0]->Val->Integer);
}
    
void LibSetScrBarPos (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetScrollBarPos (Param[0]->Val->Integer, Param[1]->Val->Integer);
}

void LibSetProgress (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetProgress (Param[0]->Val->Integer, Param[1]->Val->Integer, Param[2]->Val->Integer, Param[3]->Val->Integer, Param[4]->Val->Integer, Param[5]->Val->Integer, Param[6]->Val->Integer);
}
    
void LibGetProgressPos (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = pMainDlg->m_dlgInterpWin[activeWindow].GetProgressPos (Param[0]->Val->Integer);
}
    
void LibSetProgressPos (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetProgressPos (Param[0]->Val->Integer, Param[1]->Val->Integer);
}

void LibSetEdit (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetEdit (Param[0]->Val->Integer, Param[1]->Val->Integer, Param[2]->Val->Integer, Param[3]->Val->Integer, Param[4]->Val->Integer, (char*)Param[5]->Val->Pointer);
}
    
void LibGetEdit (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].GetEdit (Param[0]->Val->Integer, (char*)Param[1]->Val->Pointer, Param[2]->Val->Integer);  
}

void LibSetEditText (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    pMainDlg->m_dlgInterpWin[activeWindow].SetEditText (Param[0]->Val->Integer, (char*)Param[1]->Val->Pointer);  
}

void LibSelectFile (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    SelectFile (Param[0]->Val->Integer, (char*)Param[1]->Val->Pointer, (char*)Param[2]->Val->Pointer, Param[3]->Val->Integer);  
}

void LibGetWinClosed (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = GetWindowClosed ();
}

void LibSetCboBox (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    //void SetComboBox (int no, int sx, int sy, int x_size, int y_size,    char **item_list, int item_no, int def_item_idx);
    pMainDlg->m_dlgInterpWin[activeWindow].SetComboBox (
        Param[0]->Val->Integer, 
        Param[1]->Val->Integer, 
        Param[2]->Val->Integer, 
        Param[3]->Val->Integer, 
        Param[4]->Val->Integer, 
        (char**)Param[5]->Val->Pointer, 
        Param[6]->Val->Integer, 
        Param[7]->Val->Integer);
}

void LibSetCboBoxSel (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    // void SetComboBoxSel (int no, int index)
    pMainDlg->m_dlgInterpWin[activeWindow].SetComboBoxSel (Param[0]->Val->Integer, Param[1]->Val->Integer);
}

void LibGetCboBoxSel (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    // int  GetComboBoxSel (int no)
    ReturnValue->Val->Integer = pMainDlg->m_dlgInterpWin[activeWindow].GetComboBoxSel (Param[0]->Val->Integer);
}

void LibResetCboBox (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    // void ResetComboBox (int no)
    pMainDlg->m_dlgInterpWin[activeWindow].ResetComboBox (Param[0]->Val->Integer);
}

void LibSetListCtrl (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    // void SetListControl (int no, int sx, int sy, int x_size, int y_size, char **column_name, int *column_size, int column_no);"},
    pMainDlg->m_dlgInterpWin[activeWindow].SetListControl (
        Param[0]->Val->Integer, 
        Param[1]->Val->Integer, 
        Param[2]->Val->Integer, 
        Param[3]->Val->Integer, 
        Param[4]->Val->Integer, 
        (char**)Param[5]->Val->Pointer, 
        (int*)Param[6]->Val->Pointer,
        Param[7]->Val->Integer);
}  

void LibAddListCtrl (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    // void AddListControl (int no, int row_no, char *row_name)
    pMainDlg->m_dlgInterpWin[activeWindow].AddListControl (
        Param[0]->Val->Integer,
        Param[1]->Val->Integer,
        (char*)Param[2]->Val->Pointer);
}    

void LibRemoveListCtrl (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    // void RemoveListControl (int no, int row_no)
    pMainDlg->m_dlgInterpWin[activeWindow].RemoveListControl (
        Param[0]->Val->Integer,
        Param[1]->Val->Integer);
}   

void LibSetListCtrlText (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    // void SetListControlText (int no, int row_no, int column_no, char *text)
    pMainDlg->m_dlgInterpWin[activeWindow].SetListControlText (
        Param[0]->Val->Integer,
        Param[1]->Val->Integer,
        Param[2]->Val->Integer,
        (char*)Param[3]->Val->Pointer);
}    

void LibGetListCtrlText (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    // char* GetListControlText (int no, int row_no, int column_no);
    ReturnValue->Val->Identifier = (char*)pMainDlg->m_dlgInterpWin[activeWindow].GetListControlText (
        Param[0]->Val->Integer,
        Param[1]->Val->Integer,
        Param[2]->Val->Integer);
} 

void LibGetListCtrlSelItem (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    // int GetListControlSelm (int no);
    ReturnValue->Val->Integer = pMainDlg->m_dlgInterpWin[activeWindow].GetListControlSel (Param[0]->Val->Integer);
} 

void LibGetKey (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = pMainDlg->m_dlgInterpWin[activeWindow].GetKey ();
}

void LibXmodem (struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    UINT8 *buff;
    int   size = Param[2]->Val->Integer;
    
    buff = (UINT8*)malloc (size);
    if (buff)
    {
        memcpy (buff, Param[1]->Val->Pointer, size);
        pMainDlg->m_xmodem.StartFirmwareDownload ((char*)Param[0]->Val->Pointer, buff, NULL, size, 0);
        while (pMainDlg->m_dlgProgress.m_progress.GetPos () != 100) Sleep (100);
    }
}

#if 0
void StdlibDiv(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = div(Param[0]->Val->Integer, Param[1]->Val->Integer);
}

void StdlibLdiv(struct ParseState *Parser, struct Value *ReturnValue, struct Value **Param, int NumArgs)
{
    ReturnValue->Val->Integer = ldiv(Param[0]->Val->Integer, Param[1]->Val->Integer);
}
#endif

#if 0
/* handy structure definitions */
const char StdlibDefs[] = "\
typedef struct { \
    int quot, rem; \
} div_t; \
\
typedef struct { \
    int quot, rem; \
} ldiv_t; \
";
#endif

struct LibraryFunction GuiLibFunctions[] =
{
    { LibSelectFile,        "void SelectFile (int open1_save0, char *file_name, char *ext_string, int buf_size);"},
    { LibGetKey,            "int GetKey (void);"},
    { LibSetActWin,         "void SetActiveWindow (int win_no);"},
    { LibGetWinClosed,      "int GetWindowClosed (void);"},
    { LibResetWindow,       "void ResetWindow (int win_no);"},
    { LibSetWinSize,        "void SetWindowSize (int xsize, int ysize);"},
    { LibSetWinPos,         "void SetWindowPos (int sx, int sy, int ex, int ey);"},
    { LibSetWinTitle,       "void SetWindowTitle (char *str);"},
    { LibSetWinView,        "void SetWindowView (int show_on);"},
    { LibSetLabel,          "void SetLabel (int no, int sx, int sy, int x_size, int y_size, char *caption);"},
    { LibSetLabelText,      "void SetLabelText (int no, char *caption);"},        
    { LibSetButton,         "void SetButton (int no, int sx, int sy, int x_size, int y_size, char *caption);"},
    { LibGetButton,         "int  GetButton (int no);"},
    { LibSetCheckBox,       "void SetCheckBox (int no, int sx, int sy, int x_size, int y_size, char *caption, int value);"},
    { LibGetCheckBox,       "int  GetCheckBox (int no);"},
    { LibSetSlider,         "void SetSlider (int no, int sx, int sy, int x_size, int y_size, int min, int max);"},
    { LibGetSliderPos,      "int  GetSliderPos (int no);"},
    { LibSetSliderPos,      "void SetSliderPos (int no, int pos);"},
    { LibSetProgress,       "void SetProgress (int no, int sx, int sy, int x_size, int y_size, int min, int max);"},
    { LibGetProgressPos,    "int  GetProgressPos (int no);"},
    { LibSetProgressPos,    "void SetProgressPos (int no, int pos);"},        
    { LibSetScrBar,         "void SetScrollBar (int no, int sx, int sy, int x_size, int y_size, int min, int max);"},
    { LibGetScrBarPos,      "int  GetScrollBarPos (int no);"},
    { LibSetScrBarPos,      "void SetScrollBarPos (int no, int pos);"},
    { LibSetEdit,           "void SetEdit (int no, int sx, int sy, int x_size, int y_size, char *default_string);"},
    { LibGetEdit,           "void GetEdit (int no, char *input, int max_size);  "},
    { LibSetEditText,       "void SetEditText (int no, char *text);"},
    { LibSetCboBox,         "void SetComboBox (int no, int sx, int sy, int x_size, int y_size, char **item_list, int item_no, int def_item_idx);"},
    { LibSetCboBoxSel,      "void SetComboBoxSel (int no, int index);"},
    { LibGetCboBoxSel,      "int  GetComboBoxSel (int no);"},
    { LibResetCboBox,       "void ResetComboBox (int no);"},  
    { LibSetListCtrl,       "void SetListControl (int no, int sx, int sy, int x_size, int y_size, char **column_name, int *column_size, int column_no);"},
    { LibAddListCtrl,       "void AddListControl (int no, int row_no, char *row_name);"},
    { LibRemoveListCtrl,    "void RemoveListControl (int no, int row_no);"},
    { LibSetListCtrlText,   "void SetListControlText (int no, int row_no, int column_no, char *text);"},
    { LibGetListCtrlText,   "char* GetListControlText (int no, int row_no, int column_no);"},   
    { LibGetListCtrlSelItem,"int GetListControlSel (int no);"},
    { NULL, NULL }
};

/* all stdlib.h functions */
struct LibraryFunction StdlibFunctions[] =
{
#ifndef NO_FP
    { StdlibAtof,           "float atof(char *);" },
    { StdlibStrtod,         "float strtod(char *,char **);" },
#endif
    { LibXmodem,            "int xmodem (char *xmodem_cmd, char *buff, int size);"},
    { LibSleep,             "void sleep(int ms);"},
    { LibTimeUs,            "int timeus(void);"},
    { LibTimeMs,            "int timems(void);"},
    { LibTimeSec,           "int timesec(void);"},
    { LibTimeMinute,        "int timemin(void);"},
    { LibTimeHour,          "int timehour(void);"},
    { LibTimeDay,           "int timeday(void);"},
    { LibTimeMonth,         "int timemon(void);"},
    { LibTimeYear,          "int timeyear(void);"}, 
    { StdlibAtoi,           "int atoi(char *);" },
    { StdlibAtol,           "int atol(char *);" },
    { StdlibStrtol,         "int strtol(char *,char **,int);" },
    { StdlibStrtoul,        "int strtoul(char *,char **,int);" },
    { StdlibMalloc,         "void *malloc(int);" },
    { StdlibCalloc,         "void *calloc(int,int);" },
    { StdlibRealloc,        "void *realloc(void *,int);" },
    { StdlibFree,           "void free(void *);" },
    { StdlibRand,           "int rand();" },
    { StdlibSrand,          "void srand(int);" },
    { StdlibAbort,          "void abort();" },
    { StdlibExit,           "void exit(int);" },
    { StdlibGetenv,         "char *getenv(char *);" },
    { StdlibSystem,         "int system(char *);" },
    { StdlibAddPlot,        "void plot(char *windowName, char *plotName, float *x, float *y, unsigned long size);" },
    { StdlibClearPlot,      "void plotclear(char *windowName);" },        
/*    { StdlibBsearch,        "void *bsearch(void *,void *,int,int,int (*)());" }, */
/*    { StdlibQsort,          "void *qsort(void *,int,int,int (*)());" }, */
    { StdlibAbs,            "int abs(int);" },
    { StdlibLabs,           "int labs(int);" },
#if 0
    { StdlibDiv,            "div_t div(int);" },
    { StdlibLdiv,           "ldiv_t ldiv(int);" },
#endif
    { NULL,                 NULL }
};

/* creates various system-dependent definitions */
void StdlibSetupFunc(void)
{
    /* define NULL, TRUE and FALSE */
    if (!VariableDefined(TableStrRegister("NULL")))
        VariableDefinePlatformVar(NULL, "NULL", &IntType, (union AnyValue *)&ZeroValue, FALSE);
}

#endif /* !BUILTIN_MINI_STDLIB */
