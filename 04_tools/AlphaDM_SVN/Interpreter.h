// Interpreter.h: interface for the CInterpreter class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_INTERPRETER_H__17BA08D2_5741_49CF_B087_2BCE2AD333C2__INCLUDED_)
#define AFX_INTERPRETER_H__17BA08D2_5741_49CF_B087_2BCE2AD333C2__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_CODE_LINE   65000
#define MAX_NO_OF_VAR   4096
#define MAX_NO_OF_ARRAY 1024
#define MAX_NO_OF_LABEL 1024
#define MAX_LEN_OF_VAR  32
#define MAX_NO_OF_CONST 4096
#define MAX_NO_OF_STR   (1024*1024)

typedef enum
{
    /* zero parameters */ 
    RET, // 0
    /* one parameters */
    INC, DEC, GO, GOS, WAIT, RND, // 1-6
    /* two parameters */
    SET, INV, SIN, COS, TAN, ASIN, ACOS, ATAN, // 7-14
    SINH, COSH, TANH, EXP, LOG, LN, POW, SQRT, FFT, IFFT, // 15-24
    /* three parameters */
    ADD, SUB, MUL, DIV, AND, OR, XOR, RSF, LSF, MOD, // 25-34
    /* four parameters */
    IF, // 35
    PRO, PRS, PRD, PRH, PRB, PRF, PRE, PRZ, FILENAME, // 36-44
    GETS, GETN, // 45-46
    CLS, SAVE, // 47-48
    MEMR, MEMW, // 49-50
    TIME, // 51
    END, // 52
    TCPO, TCPC, // 53-54
    SCMP, SSTR, // 55-56
    CMD_INVALID
}
CMD_TYPE;

typedef enum
{
    CONSOLE,
    SHELL,
    MSGBOX,
    DISK,
    GRAPH,
    TCP,
    UDP,
    OUT_DIR_INVALID
}
OUT_DIR;

typedef enum
{
    TD_DM,
    TD_TERM
}
TERM_DIR;

typedef enum
{
    EQ, // ==
    NEQ,// !=    
    GR, // >
    GE, // >=
    LS, // <
    LE, // <=    
    CMP_INVALID
}
CMP_TYPE;

//typedef unsigned long   UINT32;
typedef unsigned short  UINT16;
typedef unsigned char   UINT8;
typedef int             BOOL;

typedef struct
{
    char    label[MAX_LEN_OF_VAR];
    UINT32  line;
}
LABEL_INFO;

typedef enum
{
    T_STRING,
    T_LONG,
    T_FLOAT
}
TYPE;

typedef struct
{    
    union
    {
        long    value;
        float   fvalue;
        char    *str;
    };
    UINT8   type;
    char    name[MAX_LEN_OF_VAR];
}
VAR_INFO;

typedef struct
{
    UINT32  *memory;
    UINT32  size;
    char    name[MAX_LEN_OF_VAR];
}
ARR_INFO;

typedef struct
{
    union
    {
        long    value;
        float   fvalue;
    };    
    UINT8    type;
}
CONST_INFO;
    
/* inc / dec / go / gos / wait */
typedef struct
{
    UINT8       cmd;    
    union
    {
        long    *para;
        float   *fpara;
    };
}
ONE_CMD;

/* set / inv */
typedef struct
{
    UINT8       cmd;
    union
    {
        long    *para[2];
        float   *fpara[2];
    };
}
TWO_CMD;

/* add/sub/mul/div/and/or/xor/rsf/lsf */
typedef struct
{
    UINT8       cmd;

    union
    {
        long    *para[3];
        float   *fpara[3];
    };
}
THREE_CMD;

typedef struct
{
    UINT8       cmd;
    union
    {
        long    *cmpLeft;
        float   *fCmpLeft;
    };
    union
    {
        long    *cmpRight;
        float   *fCmpRight;
    };        
    CMP_TYPE    cmpType;
    UINT32      jmpLine;
}
IF_CMD;

typedef struct
{
    UINT8       cmd;
    char        *str;
}
PRS_CMD;

typedef struct
{
    UINT8       cmd;
    VAR_INFO    *var;
}
PRZ_CMD;

typedef struct
{
    UINT8       cmd;
    char        *ipaddr;
    long        *port;
}
TCPO_CMD;

typedef struct
{
    UINT8       cmd;
    char        *str;
    UINT32      jmpLine;
}
STR_CMD;

typedef union
{
    struct
    {
        UINT8   cmd;
        long    para;
    };
    ONE_CMD     oneCmd;
    TWO_CMD     twoCmd;
    THREE_CMD   threeCmd;
    IF_CMD      ifCmd;  
    PRS_CMD     prsCmd;
    PRZ_CMD     przCmd;
    TCPO_CMD    tcpoCmd;
    STR_CMD     strCmd;
}
OBJ_CODE;

typedef struct
{
    UINT32      line;
    char        *codeStr;
}
CODE_STR;

class CInterpreter  
{
public:
	CInterpreter();
	virtual ~CInterpreter();

    CMD_TYPE    findCommand (char *cmdStr);
    UINT32      findVariable (char *varName);
    UINT32      findArrVariable (char *varName);
    UINT32      findLabel (char *label);
    OUT_DIR     findOutDir (char *outStr);
    BOOL        isNumeric (char *str, CONST_INFO *pCi);
    BOOL        isFloat (char *str, float *fval);
    float       getFloat (CONST_INFO *pCi);
    long        getLong (CONST_INFO *pCi);
    BOOL        addNumber (CONST_INFO *pCi, long **para);
    UINT32      strCpy (char *dst, char *src);
    BOOL        addString (char *str, char **para, BOOL bChkBackSlash);
    BOOL        setPara (OBJ_CODE *objCode, char *cmdLine, int no);
    CMP_TYPE    findCmpType (char *str);
    int         convertObjCode (void);
    void        freeCode (void);
    int         loadCode (char *file);
    void        runCode (void);
    void        saveObjCode (char *filename);
    void        loadObjCode (char *filename);    
    void        loadAndRun (char *file, BOOL bRun);
    void        pushStrF (char *fmt,...);
    void        msg (char *fmt,...);
    BOOL        setVariable (long **para, char **cmdLine);
    BOOL        setArrVariable (long **para, char **cmdLine);
    void        AddValueToGraph (long val);
    void        allocBuffer (void);
    void        freeBuffer (void);
    void        doMathFunc (CONST_INFO *pCi, CONST_INFO *pCi1, double (*mathCb)(double));
    void        threeParamCalc (BOOL bFloat, CONST_INFO *pCi, CONST_INFO *pCi1, CONST_INFO *pCi2, CMD_TYPE type);
    float       calcFloat (CONST_INFO *p1, CONST_INFO   *p2, CMD_TYPE type);
    long        calcLong (CONST_INFO *p1, CONST_INFO *p2, CMD_TYPE type);

    CONST_INFO  *constArray;
    UINT32      constArrCnt;
    
    VAR_INFO    *varInf;
    UINT32      varInfCnt;

    ARR_INFO    *arrInfo;
    UINT32      arrInfCnt;
    
    LABEL_INFO  *labelInf;
    UINT32      labelInfCnt;
    long        mainLine;
    
    CODE_STR    *code;
    OBJ_CODE    *objCode;
    UINT32      codeLineCnt;
    
    char        *prtStrings;
    UINT32      prtStrIdx;    

    char        prtMsgBuff[65536];
    char        *prtPtr;

    OUT_DIR     outDir;

    UINT32      mdpLine;
    char        getsBuff[256];
    char        *ptrGetBuff;

    FILE        *outFilePtr;

    BOOL        bViewGraph;

    UINT32      *memory;
    UINT32      memSize;
        
};

#endif // !defined(AFX_INTERPRETER_H__17BA08D2_5741_49CF_B087_2BCE2AD333C2__INCLUDED_)
