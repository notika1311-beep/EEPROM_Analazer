// Interpreter.cpp: implementation of the CInterpreter class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "R2D.h"
#include "Interpreter.h"
#include "r2ddlg.h"
#include "math.h"
#include "mmsystem.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
#   ALPHABEAM DM Script Extension Interpreter
#   interpreter command list:
#       preprocessor : lib / use / usef
#       set / inv
#       sin / cos / tan / atan / asin / acos / cosh / sinh / exp / log / ln / pow, sqrt
#       inc / dec
#       add / sub / mul / div / and / or / xor / rsf / lsf
#       go  / gos / ret / wait / end 
#       if
#       pro / prs / prd / prh / prb / prf / pre / file
#       gets / getn
#       cls
#       time
    
        use i,j,k,ms        # 사용할 변수는 가장먼저 선언함, 모든 변수는 4바이트 signed integer 
        use addr,data,result
        
        file "d:\out.txt"
        
    :label                  # label은 항상 :로 시작하며 유일해야 함.
        set i,1             # i=1
        set j,1
        set k,1
        set ms,100
            
        add i,j,k           # i=j+k
        inc i               # i++
        sub i,j,100         # i=j-100
        mul i,j,k           # i=j*k
        div i,i,1           # i=i/1
        dec i               # i--
        and i,i,0x100       # i=i&0x100,    16진수는 0x를 붙임
        or  i,i,0b10000000  # i=i|128,      2진수는 0xb를 붙임
        xor i,i,1           # i=i^1
        inv i,j             # i=~j
        rsf i,i,10          # i=<<10
        lsf i,i,10          # i=i>>10
        gos sub1            # go subroutine sub1
        gos print
        if  i > j,label     # if i>j then goto label, 가능한 비교문 "==, !=, >, >=, <, <="
        
        cls                 # AlphaDM의 MDP 화면 clear
        set addr, 0x40000020
        gos memDump         # mem dump 0x40000020 4 32 출력
        gos getNumber       # dump내용중 data값 가져오기 
        gos dispMemData     # 가져온 데이터 출력하기
        
        go  endcode
    :endcode    
        end
    
    :sub1 
        wait ms             # ms (millisecond) 동안 대기
        ret                 # RETurn, 서브루틴 종료, caller로 돌아감.
    
    :print
        pro console         # PRint Out,    화면 출력, 가능한 출력방향: console / shell / msgbox / file / graph
                            # console은 AlphaDM의 MDP에 출력, 
                            # shell은 모뎀에 shell명령으로 전달
                            # msgbox 는 AlphaDM의 메시지 팝업창으로 표시
        prs "example"       # PRint String, 문자열 버퍼 출력
        prd i               # PRint Decimal,10진수 숫자 버퍼출력
        prh j               # PRint Hexa,   16진수 숫자 버퍼출력
        prb k               # PRint Binary, 2진수 숫자 버퍼출력
        pre                 # PRint End,    버퍼내용을 지정된 출력방향으로 출력
        ret
    
    :memDump
        pro  shell
        prs  "mem dump "
        prh  addr
        prs  " 4 32"
        pre
        ret
            
    :getNumber
        gets                # shell명령전송 시점부터 MDP에 기록된 내용중 한문자열 가져옴
                            # "inc> mem dump 40000034 4 32" 가져오고 버림
        gets                # "" 를 가져오고 버림
        gets                # "40000034: 400653DA" 를 가져옴--> 주소:데이터 형식임
        getn data, result, 16   # 가져온 문자열에서 첫번째 단어를 찾고 16진수 숫자로 변환(진수는 2/10/16지원)
                            # address 부분으로 skip
        getn data, result, 16   # data
        ret    
        
    :dispMemData
        pro  file
        prs  "addr=0x"
        prh  addr
        prs  ", value=0x"
        prh  data
        prs  "\n"
        pre
        ret
        
    :drawGraph
        pro  graph 
        prd  data           # graph는 숫자만 출력 가능, prd/prh/prb 사용가능
                            # pre는 사용할 필요 없음
        ret
*/


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

const char *cmdName[] = 
{ 
    "ret",     
    "inc", "dec", "go", "gos", "wait", "rnd",
    "set", "inv", "sin", "cos", "tan", "asin", "acos", "atan", 
    "sinh", "cosh", "tanh", "exp", "log", "ln","pow", "sqrt", "fft", "ifft",
    "add", "sub", "mul", "div", "and", "or", "xor", "rsf", "lsf", "mod",
    "if",
    "pro", "prs", "prd", "prh", "prb", "prf", "pre", "prz", "file",
    "gets", "getn",
    "cls", "save",
    "memr", "memw",
    "time",
    "end",
    "tcpo", "tcpc",
    "scmp", "sstr",
    0
};

const char *cmpStr[] = { "==", "!=", ">", ">=", "<", "<="};
const char *outDirStr[] = { "console", "shell", "msgbox", "file", "graph", "tcp", 0 };

extern CR2DDlg *pMainDlg;

CInterpreter::CInterpreter()
{
    constArrCnt = 0;
    varInfCnt=0;
    labelInfCnt = 0;
    codeLineCnt = 0;
    prtStrIdx = 0; 
    prtPtr = prtMsgBuff;
    outDir = CONSOLE;
    mdpLine = 0;
    ptrGetBuff = 0;
    outFilePtr = 0;
    arrInfCnt = 0;
    bViewGraph = FALSE;
    constArray = NULL;
    varInf     = NULL;
    labelInf   = NULL;
    code       = NULL;
    objCode    = NULL;
    prtStrings = NULL;
    arrInfo    = NULL;
}

CInterpreter::~CInterpreter()
{
    freeBuffer ();
}

#define ERR_NOT_FOUND       (UINT_MAX)

#define PI	    3.1415927
#define TWOPI	(2.0*PI)

/*
 FFT/IFFT routine. (see pages 507-508 of Numerical Recipes in C)

 Inputs:
	data[] : array of complex* data points of size 2*NFFT+1.
		data[0] is unused,
		* the n'th complex number x(n), for 0 <= n <= length(x)-1, is stored as:
			data[2*n+1] = real(x(n))
			data[2*n+2] = imag(x(n))
		if length(Nx) < NFFT, the remainder of the array must be padded with zeros

	nn : FFT order NFFT. This MUST be a power of 2 and >= length(x).
	isign:  if set to 1, 
				computes the forward FFT
			if set to -1, 
				computes Inverse FFT - in this case the output values have
				to be manually normalized by multiplying with 1/NFFT.
 Outputs:
	data[] : The FFT or IFFT results are stored in data, overwriting the input.
*/

void four1 (double data[], int nn, int isign)
{
    int n, mmax, m, j, istep, i;
    double wtemp, wr, wpr, wpi, wi, theta;
    double tempr, tempi;
    
    n = nn << 1;
    j = 1;
    for (i = 1; i < n; i += 2) 
    {
    	if (j > i) 
        {
    	    tempr = data[j];     data[j] = data[i];     data[i] = tempr;
    	    tempr = data[j+1]; data[j+1] = data[i+1]; data[i+1] = tempr;
    	}
    	m = n >> 1;
    	while (m >= 2 && j > m) 
        {
    	    j -= m;
    	    m >>= 1;
    	}
    	j += m;
    }
    
    mmax = 2;
    while (n > mmax) 
    {
    	istep   = 2 * mmax;
    	theta   = TWOPI / (isign * mmax);
    	wtemp   = sin (0.5*theta);
    	wpr     = -2.0 * wtemp * wtemp;
    	wpi     = sin (theta);
    	wr      = 1.0;
    	wi      = 0.0;
        
    	for (m = 1; m < mmax; m += 2) 
        {
    	    for (i = m; i <= n; i += istep) 
            {
        		j           = i + mmax;
        		tempr       = wr * data[j] - wi * data[j+1];
        		tempi       = wr * data[j+1] + wi * data[j];
        		data[j]     = data[i]   - tempr;
        		data[j+1]   = data[i+1] - tempi;
        		data[i]    += tempr;
        		data[i+1]  += tempi;
    	    }
    	    wr = (wtemp = wr) * wpr - wi * wpi + wr;
    	    wi = wi * wpr + wtemp * wpi + wi;
    	}
    	mmax = istep;
    }
}

void fft (float *re, float *im, int size, BOOL bInv)
{
    double  *data, *ptr;
    int     i;
    int     sign = bInv ? -1:1;
    
    data = (double*)malloc ((size*2+1)*sizeof(double));
    if (!data) return;

    ptr = &data[1];
    for (i = 0; i < size; i++)
    {
        *ptr++ = re[i]; 
        *ptr++ = im[i]; 
    }
    
    four1 (data, size, sign);
    
    ptr = &data[1];
    for (i = 0; i < size; i++)
    {
        re[i] = (float)(*ptr++); // warning C4244: '=': conversion from 'double' to 'float', possible loss of data
        im[i] = (float)(*ptr++); // warning C4244: '=': conversion from 'double' to 'float', possible loss of data
    }

    free (data);    
}

char *getToken (char *pInStr, char *pOutToken, char sep)
{
    UINT32 i,j;
    char seperator = ' ';

    i = 0;
    j = 0;

    if (sep) seperator = sep;

    if (!pInStr)
    {
        if (pOutToken)
        {
            pOutToken[0] = 0;
        }
        return 0;
    }

    while (((pInStr[i] == seperator) || (pInStr[i] == ' ') || (pInStr[i] == '\t') || (pInStr[i] == ',')) && (pInStr[i] != 0))
    {
        i++; 
    }

    if (pInStr[i] == '"')
    {
        i++;
        while (pInStr[i] != 0 && pInStr[i] != '"')
        {
            pOutToken[j] = pInStr[i];
            i++;
            j++;
        }
        if (pInStr[i] == '"')
        {
            i++;
        }
        goto skip;
    }

    while (((pInStr[i] != 0) && (pInStr[i] != ' ')) && 
            (pInStr[i] != ',') && (pInStr[i] != '\t') &&  (pInStr[i] != seperator))
    {
        pOutToken[j] = pInStr[i];
        j++;
        i++;        
    }
    
skip:;

    while (((pInStr[i] == seperator) || (pInStr[i] == ' ') || (pInStr[i] == '\t') || (pInStr[i] == ',')) && pInStr[i] != 0)
    {
        i++;  
    }

    pOutToken[j] = 0;

    return (&pInStr[i]);
}  

void CInterpreter::allocBuffer (void)
{    
    constArray  = (CONST_INFO*)malloc (sizeof(CONST_INFO) * MAX_NO_OF_CONST);    
    varInf      = (VAR_INFO*)malloc (sizeof (VAR_INFO) * MAX_NO_OF_VAR);
    arrInfo     = (ARR_INFO*)malloc (sizeof (ARR_INFO) * MAX_NO_OF_ARRAY);
    labelInf    = (LABEL_INFO*)malloc (sizeof (LABEL_INFO) * MAX_NO_OF_LABEL);    
    code        = (CODE_STR*)malloc (sizeof (CODE_STR) * MAX_CODE_LINE);
    objCode     = (OBJ_CODE*)malloc (sizeof (OBJ_CODE) * MAX_CODE_LINE);
    prtStrings  = (char*)malloc (sizeof (char) * MAX_NO_OF_STR);

    if (!constArray || !varInf || !labelInf || !code || !objCode || !prtStrings || !arrInfo)
    {
        AfxMessageBox ("Memory Allocation failed for interpreter !!");
        freeBuffer ();
    }

    memset (arrInfo, 0x00, sizeof (ARR_INFO) * MAX_NO_OF_ARRAY);
}

void CInterpreter::freeBuffer (void)
{
    UINT32 i;
    for (i = 0; i < arrInfCnt; i++)
    {
        if (arrInfo[i].memory)
        {
            free (arrInfo[i].memory);
            arrInfo[i].memory = NULL;
        }
    }
    arrInfCnt = 0;
    if (constArray) { free (constArray);    constArray = NULL; }
    if (varInf)     { free (varInf);        varInf = NULL; }
    if (labelInf)   { free (labelInf);      labelInf = NULL; }
    if (code)       { free (code);          code = NULL; }
    if (objCode)    { free (objCode);       objCode = NULL; }
    if (prtStrings) { free (prtStrings);    prtStrings = NULL; }
    if (arrInfo)    { free (arrInfo);       arrInfo = NULL; }
}

CMD_TYPE CInterpreter::findCommand (char *cmdStr)
{
    int i = 0;
    while (cmdName[i])
    {
        if (!strcmp (cmdName[i], cmdStr)) return (CMD_TYPE)i;
        i++;
    }
    return CMD_INVALID;
}

UINT32 CInterpreter::findVariable (char *varName)
{
    UINT32 i;
    for (i = 0; i < varInfCnt; i++)
    {
        if (!strcmp (varInf[i].name, varName))
        {
            return i;
        }
    }
    return ERR_NOT_FOUND;
}

UINT32 CInterpreter::findArrVariable (char *varName)
{
    UINT32 i;
    for (i = 0; i < arrInfCnt; i++)
    {
        if (!strcmp (arrInfo[i].name, varName))
        {
            return i;
        }
    }
    return ERR_NOT_FOUND;
}

UINT32 CInterpreter::findLabel (char *label)
{
    UINT32 i;
    for (i = 0; i < labelInfCnt; i++)
    {
        if (!strcmp (labelInf[i].label, label))
        {
            return labelInf[i].line;
        }
    }
    return ERR_NOT_FOUND;
}

BOOL CInterpreter::isFloat (char *str, float *fval)
{
    UINT32 dotPos = 0, len = 0, val = 0;
    
    while (*str)
    {
        len++;
        
        if (*str == '.')
        {
            if (dotPos) 
            {
                return FALSE;
            }
            dotPos = len;
            str++;
            continue;
        }
        if (*str < '0' || *str > '9')
        {
            return FALSE;
        }
        val = val * 10 + *str - '0';
        str++;
    }

    if (!dotPos)
    {
        return FALSE;
    }
    
    *fval = (float)val;
        
    if (dotPos > 0 && dotPos < len)
    {
        len -= dotPos;
        while (len--)
        {
            *fval /= 10.0;
        }
    }
    
    return TRUE;
}

BOOL CInterpreter::isNumeric (char *str, CONST_INFO *pCi)
{
    UINT32 base = 10;
    long   sign = 1;
    UINT8  val8;
    float  fval;

    if (!str || !str[0]) return 0;
    
    pCi->value = 0;

    if (str[0] == '-')
    {
        sign = -1;
        str++;
    }
    else if (str[0] == '+')
    {
        str++;
    }

    if (isFloat (str, &fval))
    {
        pCi->fvalue = (float)sign * fval;
        pCi->type = T_FLOAT;

        return 1;
    }
    
    if (str[1] && str[0] == '0')
    {
        if (str[1] == 'x')
        {
            base = 16;
            str += 2;            
        }
        else if (str[1] == 'b')
        {
            base = 2;
            str += 2;
        }
        else if (str[1] < '0' || str[1] > '9')
        {
            return 0;
        }
    }
    while (*str)
    {
        if (*str >= '0' &&
            (base == 10 && *str <= '9') ||
            (base == 2 && *str <= '1') ||
            (base == 16 && (*str <= '9' || *str >= 'a' && *str <= 'f' || *str >= 'A' && *str <= 'F')))
        {
            if (*str >= 'a') val8 = *str - 'a' + 10;
            else if (*str >= 'A') val8 = *str - 'A' + 10;
            else val8 = *str - '0';
            pCi->value = pCi->value * base + val8;
        }
        else
        {
            return 0;
        }
        str++;
    }    

    pCi->value *= sign;
    pCi->type = T_LONG;
    
    return 1;
}

BOOL CInterpreter::addNumber (CONST_INFO *pCi, long **para)
{
    UINT32 i;
    
    if (constArrCnt == MAX_NO_OF_CONST)
    {
        return 0;
    }
    
    for (i = 0; i < constArrCnt; i++)
    {
        if (constArray[i].type == pCi->type && constArray[i].value == pCi->value)
        {
            *para = &constArray[i].value;
            return 1;
        }
    }
    constArray[constArrCnt].type = pCi->type;
    constArray[constArrCnt].value = pCi->value;
    *para = &constArray[constArrCnt].value;
    constArrCnt++;

    return 1;
}

UINT32 CInterpreter::strCpy (char *dst, char *src)
{
    char *orgDst = dst;

    while (*src)
    {
        if (*src == '\\')
        {
            src++;
            if (*src == 'n')
            {
                *dst++ = 0x0a;
            }
            else if (*src == 'r')
            {
                *dst++ = 0x0d;
            }            
            else if (*src == 't')
            {
                *dst++ = 0x09;
            }
            else if (*src == '\\')
            {
                *dst++ = '\\';
            }
            src++;
        }
        else
        {
            *dst++ = *src++;
        }
    }
    *dst++ = 0;
    
    return (UINT32)(dst - orgDst);
}

BOOL CInterpreter::addString (char *str, char **para, BOOL bChkBackSlash)
{
    UINT32 i = 0;
    UINT8  nxt;    
    
    while (i < prtStrIdx)
    {
        nxt = prtStrings[i++];
        
        if (!strcmp (&prtStrings[i], str))
        {
            *para = &prtStrings[i];
            return 1;
        }
        i += nxt;
    }

    if (bChkBackSlash)
    {
        nxt = strCpy (&prtStrings[prtStrIdx+1], str) + 1;
    }
    else
    {
        nxt = (UINT8)(strlen (str) + 1); // warning C4267: '=': conversion from 'size_t' to 'UINT8', possible loss of data
        strcpy (&prtStrings[prtStrIdx+1], str);
    }
    prtStrings[prtStrIdx++] = nxt;
    *para = &prtStrings[prtStrIdx];
    prtStrIdx += nxt;

    if (prtStrIdx >= MAX_NO_OF_STR)
    {
        return 0;
    }

    return 1;
}

BOOL CInterpreter::setPara (OBJ_CODE *objCode, char *cmdLine, int no)
{
    char        token[MAX_LEN_OF_VAR];
    CONST_INFO  temp;
    int         i;
    UINT32      idx;

    for (i = 0; i < no; i++)
    {
        cmdLine = getToken (cmdLine, token, ',');
        
        if (isNumeric (token, &temp))
        {
            if (!addNumber (&temp, &objCode->threeCmd.para[i+1]))
            {
                msg ("too many numbers\n");
                return 0;
            }
        }
        else
        {
            idx = findVariable (token);
            if (idx == ERR_NOT_FOUND)
            {
                msg ("unknown variables: %s\n", token);
                return 0;
            }
            objCode->threeCmd.para[i+1] = &varInf[idx].value; 
        }
    }
    return 1;
}

BOOL CInterpreter::setVariable (long **para, char **cmdLine)
{
    char    token[16];
    UINT32  idx;

    *cmdLine = getToken (*cmdLine, token, ',');
    idx = findVariable (token);
    if (idx == ERR_NOT_FOUND)
    {
        msg ("unknown variables: %s\n", token);
        return 0;
    }
    *para = &varInf[idx].value;

    return 1;
}

BOOL CInterpreter::setArrVariable (long **para, char **cmdLine)
{
    char    token[16];
    UINT32  idx;

    *cmdLine = getToken (*cmdLine, token, ',');
    idx = findArrVariable (token);
    if (idx == ERR_NOT_FOUND)
    {
        msg ("unknown array variables: %s\n", token);
        return 0;
    }
    *para = (long*)&arrInfo[idx];

    return 1;
}

OUT_DIR CInterpreter::findOutDir (char *outStr)
{
    UINT32 i = 0;

    while (outDirStr[i])
    {
        if (!strcmp (outStr, outDirStr[i])) return (OUT_DIR)i;
        i++;
    }
    return OUT_DIR_INVALID;
}

CMP_TYPE CInterpreter::findCmpType (char *str)
{
    if (!strcmp (str, "=="))        return EQ;
    else if (!strcmp (str, "!="))   return NEQ;
    else if (!strcmp (str, ">"))    return GR;
    else if (!strcmp (str, ">="))   return GE;
    else if (!strcmp (str, "<"))    return LS;
    else if (!strcmp (str, "<="))   return LE;
    return CMP_INVALID;
}

int CInterpreter::convertObjCode (void)
{
    UINT32  i = 0, idx;
    char    token[256], *cmdLine;
    CMD_TYPE cmdType;
    OBJ_CODE tempObj;
    UINT32  endLine = -1;

    for (i = 0; i < codeLineCnt; i++)
    {
        cmdLine = code[i].codeStr;

        cmdLine = getToken (cmdLine, token, ' ');
        if (!token[0]) return i;

        cmdType = findCommand (token);
        if (cmdType == CMD_INVALID)
        {
            msg ("unknown command : %s\n", token);
            return i;
        }
        
        objCode[i].cmd = cmdType;

        switch (cmdType)
        {
        case GO: case GOS:
            cmdLine = getToken (cmdLine, token, ' ');
            idx = findLabel (token);
            if (idx == ERR_NOT_FOUND)
            {
                msg ("unknown label: %s\n", token);
                return i;
            }
            objCode[i].para = idx;
            break;
            
        /* one ==> inc / dec / go / gos / wait */
        case WAIT:
            cmdLine = getToken (cmdLine, token, ' ');
            if (!setPara (&objCode[i], token, 1))
            {
                return i;
            }
            break;
            
        case INC: case DEC: case RND: case TIME:
            if (!setVariable (&objCode[i].oneCmd.para, &cmdLine))
            {
                return i;
            }
            break;

        case GETN:            
            if (!setVariable (&objCode[i].twoCmd.para[0], &cmdLine))
            {
                return i;
            }
            if (!setVariable (&objCode[i].twoCmd.para[1], &cmdLine))
            {
                return i;
            }
            if (!setPara (&tempObj, cmdLine, 1))
            {
                return i;
            }
            objCode[i].threeCmd.para[2] = tempObj.twoCmd.para[1];
            break;
            
        /* two ==> set / inv */
        case SET:   case INV:   case SIN:   case COS:   case TAN:
        case ASIN:  case ACOS:  case ATAN:  case SINH:  case COSH:  case TANH:
        case EXP:   case LOG:   case LN:    case SQRT:   
            if (!setVariable (&objCode[i].twoCmd.para[0], &cmdLine))
            {
                return i;
            }
            if (!setPara (&objCode[i], cmdLine, 1))
            {
                return i;
            }
            //*objCode[i].twoCmd.para[0] = *objCode[i].twoCmd.para[1];
            break;
            
        /* three ==> add/sub/mul/div/and/or/xor/rsf/lsf */
        case ADD: case SUB: case MUL: case DIV: case AND: case OR: case XOR: case RSF: case LSF:
        case POW: case MOD:
            if (!setVariable (&objCode[i].twoCmd.para[0], &cmdLine))
            {
                return i;
            }
            if (!setPara (&objCode[i], cmdLine, 2))
            {
                return i;
            }
            break;
            
        /* if var cond var, label*/
        case IF:            
            if (!setPara (&tempObj, cmdLine, 1))
            {
                return i;
            }
            objCode[i].ifCmd.cmpLeft = tempObj.threeCmd.para[1];
            cmdLine = getToken (cmdLine, token, ','); /* var1 */
            cmdLine = getToken (cmdLine, token, ','); /* cmptype */
            objCode[i].ifCmd.cmpType = findCmpType (token);
            if (objCode[i].ifCmd.cmpType == CMP_INVALID)
            {
                msg ("invalid compare type : s\n", token);
                return i;
            }
            if (!setPara (&tempObj, cmdLine, 1))
            {
                return i;
            }            
            objCode[i].ifCmd.cmpRight = tempObj.threeCmd.para[1];
            cmdLine = getToken (cmdLine, token, ','); /* var2 */
            cmdLine = getToken (cmdLine, token, ','); /* label */
            idx = findLabel (token);
            if (idx == ERR_NOT_FOUND)
            {
                msg ("unknown label: %s\n", token);
                return i;
            }
            objCode[i].ifCmd.jmpLine = idx;
            break;

        case PRO:
            cmdLine = getToken (cmdLine, token, ' ');
            objCode[i].para = findOutDir (token);
            if (objCode[i].para == OUT_DIR_INVALID)
            {
                msg ("invalid output device : %s\n", token);
                return i;
            }
            break;

        case FILENAME:
            cmdLine = getToken (cmdLine, token, ' ');
            if (!addString (token, &objCode[i].prsCmd.str, FALSE))
            {
                msg ("add string error : %s\n", token);
                return i;
            }
            break;
            
        case PRS: 
            cmdLine = getToken (cmdLine, token, ' ');
            if (!addString (token, &objCode[i].prsCmd.str, TRUE))
            {
                msg ("add string error : %s\n", token);
                return i;
            }
            break;
            
        case PRD:
        case PRH:
        case PRB:
        case PRF:
            if (!setPara (&objCode[i], cmdLine, 1))
            {
                return i;
            }
            break;

        case TCPO:
            cmdLine = getToken (cmdLine, token, ' ');
            if (!addString (token, &objCode[i].tcpoCmd.ipaddr, TRUE))
            {
                msg ("add string error : %s\n", token);
                return i;
            }
            cmdLine = getToken (cmdLine, token, ','); 
            if (!setPara (&tempObj, token, 1))
            {
                return i;
            }
            objCode[i].tcpoCmd.port = tempObj.threeCmd.para[1];
            break;
            
        case TCPC:
            break;
            
        case CLS:
        case GETS:            
        case PRE:
            break;

        case PRZ:
            cmdLine = getToken (cmdLine, token, ' ');
            idx = findVariable (token);
            if (idx == ERR_NOT_FOUND)
            {
                msg ("unknown variables: %s\n", token);
                return i;
            }
            objCode[i].przCmd.var = &varInf[idx];
            break;

        case SAVE:
            cmdLine = getToken (cmdLine, token, ' ');
            idx = findVariable (token);
            if (idx == ERR_NOT_FOUND)
            {
                if (!addString (token, &objCode[i].strCmd.str, FALSE))
                {
                    msg ("add string error : %s\n", token);
                    return i;
                }
                objCode[i].strCmd.jmpLine = 0;
            }
            else
            {
                if (T_STRING != varInf[idx].type)
                {
                    msg ("string variable error: %s\n", varInf[idx].name);
                    return i;
                }
                objCode[i].strCmd.str = (char *)&varInf[idx];
                objCode[i].strCmd.jmpLine = 1;
            }
            break;

        case MEMR:          
            if (!setArrVariable (&objCode[i].threeCmd.para[0], &cmdLine))
            {
                return i;
            }
            if (!setPara (&objCode[i], cmdLine, 1))
            {
                return i;
            }
            cmdLine = getToken (cmdLine, token, ','); /* skip var1 */
            if (!setVariable (&objCode[i].threeCmd.para[2], &cmdLine))
            {
                return i;
            }            
            break;  

        case MEMW:                
            if (!setArrVariable (&objCode[i].threeCmd.para[0], &cmdLine))
            {
                return i;
            }
            if (!setPara (&objCode[i], cmdLine, 2))
            {
                return i;
            }
            break; 

        case FFT:
        case IFFT:            
            if (!setArrVariable (&objCode[i].threeCmd.para[0], &cmdLine))
            {
                return i;
            }
            if (!setArrVariable (&objCode[i].threeCmd.para[1], &cmdLine))
            {
                return i;
            }
            if (!setPara (&tempObj, cmdLine, 1))
            {
                return i;
            }
            objCode[i].threeCmd.para[2] = tempObj.threeCmd.para[1];
            break;         

        case SCMP: 

        case SSTR:            
            cmdLine = getToken (cmdLine, token, ',');
            if (!addString (token, &objCode[i].strCmd.str, TRUE))
            {
                msg ("add string error : %s\n", token);
                return i;
            }
            cmdLine = getToken (cmdLine, token, ','); /* label */
            idx = findLabel (token);
            if (idx == ERR_NOT_FOUND)
            {
                msg ("unknown label: %s\n", token);
                return i;
            }
            objCode[i].strCmd.jmpLine = idx;            
            break;            
            
        case END:            
            endLine = i;
            break;
        }
    }

    if (endLine == -1)
    {
        msg ("there is no \"end\" command\n");
        return i;
    }
    return -1;
}

void CInterpreter::freeCode (void)
{
    UINT32 i;
    for (i = 0; i < codeLineCnt; i++)
    {
        if (code[i].codeStr)
        {
            free (code[i].codeStr);
        }
        code[i].codeStr = 0;
    }
    codeLineCnt = 0;
    constArrCnt = 0;
    varInfCnt = 0;
    labelInfCnt = 0;
}

int CInterpreter::loadCode (char *file)
{
    #define MAX_FILE_DEPTH  16
    
    FILE    *fp[MAX_FILE_DEPTH]; 
    UINT32  stk = 0;
    char    line[4096], *ptr, len;
    UINT32  fileLine[128];
    char    token[256], *tmp, tmpFile[256];
    CString curPath, fileStk[MAX_FILE_DEPTH];

    mainLine = -1;

    freeCode ();

    curPath = file;
    fileStk[stk] = curPath;

    int nPos = curPath.ReverseFind('\\');
    if (nPos > 0)
    {
        curPath = curPath.Left(nPos+1);
    }    

    fp[stk]= fopen (file, "r");
    fileLine[stk] = 0;

    if (!fp[stk])
    {    
        msg ("file open error\n");
        goto fail;
    }    
    
    do
    {
        while (!feof (fp[stk]) && fgets (line, sizeof (line), fp[stk]))
        {
            fileLine[stk]++;
            
            if (codeLineCnt == MAX_CODE_LINE)
            {
                msg ("too many code lines %d\n", codeLineCnt);
                goto fail;
            }
            
            ptr = trimLeft (line);
            trimRight (ptr);
                    
            if (ptr[0] == ':')
            {
                char token[32];
                    
                if (labelInfCnt == MAX_NO_OF_LABEL)
                {
                    msg ("too many labels %d\n", labelInfCnt);
                    goto fail;
                }
                ptr++;
                getToken (ptr, token, ' ');

                if (findLabel (token) != ERR_NOT_FOUND)
                {
                    msg ("duplicated label : %s\n", token);
                    goto fail;
                }
                
                strncpy (labelInf[labelInfCnt].label, token, MAX_LEN_OF_VAR-1);
                labelInf[labelInfCnt].line = codeLineCnt;
                labelInfCnt++;
                if (!strcmp (token, "main"))
                {
                    mainLine = codeLineCnt;
                }
                continue;
            }
            else if (!strncmp (ptr, "use", 3))
            {                  
                TYPE type;

                switch (ptr[3])
                {
                case 's':   type = T_STRING;    break;
                case 'f':   type = T_FLOAT;     break;
                default:    type = T_LONG;      break;
                }
                
                ptr = getToken (ptr, token, ','); /* skip use */
                ptr = getToken (ptr, token, ','); 
                
                while (token[0])
                {
                    if (token[0] == '#') break;
                    
                    if (varInfCnt == MAX_NO_OF_VAR)
                    {
                        msg ("too many variables %d\n", varInfCnt);
                        goto fail;
                    }
                    tmp = trimLeft (token);
                    trimRight (tmp);

                    if (!tmp) goto fail;
                    
                    varInf[varInfCnt].value = 0;
                    strncpy (varInf[varInfCnt].name, tmp, MAX_LEN_OF_VAR-1);
                    varInf[varInfCnt].type = type;
                    varInfCnt++;
                    ptr = getToken (ptr, token, ',');
                }
                continue;
            }
            else if (!strncmp (ptr, "lib", 3))
            {
                stk++;
                if (stk == MAX_FILE_DEPTH)
                {
                    msg ("too many file opened %d\n", stk+1);
                    goto fail;
                }
                ptr = getToken (ptr, token, ','); /* skip lib */
                ptr = getToken (ptr, token, ','); 
                sprintf (tmpFile, "%s%s", (LPCTSTR)curPath, token);
                file = tmpFile;
                fileStk[stk] = tmpFile;
                
                fp[stk]= fopen (file, "r");
                fileLine[stk] = 0;
                if (!fp[stk])
                {    
                    msg ("file open error\n");
                    goto fail;
                }   
                continue;
            }
            else if (!strncmp (ptr, "memo", 4))
            {
                CONST_INFO ci;
                
                ptr = getToken (ptr, token, ','); /* skip memo */
                ptr = getToken (ptr, token, '['); 
                
                while (token[0])
                {
                    if (token[0] == '#') break;
                    
                    if (arrInfCnt == MAX_NO_OF_ARRAY)
                    {
                        msg ("too many array variables %d\n", arrInfCnt);
                        goto fail;
                    }
                    tmp = trimLeft (token);
                    trimRight (tmp);

                    if (!tmp) goto fail;
                    
                    strncpy (arrInfo[arrInfCnt].name, tmp, MAX_LEN_OF_VAR-1);
                    ptr = getToken (ptr, token, ']'); 
                    if (!isNumeric (token, &ci))
                    {
                        msg ("invalid memo size constant value !\n");
                        goto fail;
                    }
                    arrInfo[arrInfCnt].size = getLong (&ci);
                    
                    arrInfCnt++;
                    ptr = getToken (ptr, token, '[');
                }                   
                continue;                

            }
            else if (ptr[0] == '#' || ptr[0] == 0)
            {
                continue;
            }
            
            len = (char)strlen (ptr); // warning C4267: '=': conversion from 'size_t' to 'char', possible loss of data
            code[codeLineCnt].codeStr = (char*)malloc (len + 1);
            strcpy (code[codeLineCnt].codeStr, ptr);
            code[codeLineCnt].line = fileLine[stk];            
            codeLineCnt++;        
        }
        
        fclose (fp[stk]);
        fp[stk] = NULL;
        
        if (stk)
        {
            stk--;
        }
        else
        {
            break;
        }
    }
    while (1);

    return 0;

fail:
    if (1)
    {
        UINT32 i;
        for (i = 0; i <= stk; i++)
        {
            if (fp[i])
            {
                fclose (fp[i]);
            }
        }
    }
    msg ("file = %s, line = %d\n", fileStk[stk], fileLine[stk]);

    return -1;
}

void CInterpreter::pushStrF (char *fmt,...)
{
	va_list  ap;
    int      remain;

    if (!fmt)
    {
        switch (outDir)
        {
        case CONSOLE:
            pMainDlg->AddMdpMsg (prtMsgBuff);            
            break;
            
        case SHELL:
            mdpLine = pMainDlg->m_mdpMsgInfoList.size ();
            pMainDlg->SendString (prtMsgBuff, prtPtr - prtMsgBuff);            
            break;
            
        case MSGBOX:
            AfxMessageBox (prtMsgBuff);
            break;

        case DISK:
            if (outFilePtr)
            {
                fprintf (outFilePtr, "%s", prtMsgBuff);
            }
            break;

        case TCP:
            if (pMainDlg->m_sock.m_bConnect)
            {
                pMainDlg->m_sock.printf (prtMsgBuff);
            }
            break;            
        }
        prtPtr = prtMsgBuff;
        return;
    }
    
    va_start(ap, fmt);

    remain = sizeof(prtMsgBuff) - 1 - (prtPtr - prtMsgBuff);
    prtPtr += _vsnprintf(prtPtr, remain, fmt, ap);
    		
	va_end (ap);

}

void CInterpreter::msg (char *fmt,...)
{
    static char logBuff[4096], *logPtr = logBuff;
	va_list  ap;
    int      remain;

    if (!fmt)
    {
        AfxMessageBox (logBuff);
        logPtr = logBuff;
        return;
    }
   
    va_start(ap, fmt);

    remain = sizeof(logBuff) - 1 - (logPtr - logBuff);
    logPtr += _vsnprintf (logPtr, remain, fmt, ap);
    		
	va_end (ap);

}

void CInterpreter::AddValueToGraph (long val)
{
    #define SCRIPT_GRAPH    "<SCRIPT>"
    
    char buff[128];
    
    if (!bViewGraph && pMainDlg->FindGraphFromFdpStr (SCRIPT_GRAPH) < 0)
    {
        bViewGraph = TRUE;
        pMainDlg->SendMessage (WM_CREATE_GRAPH, 0, 0);
    }
    if (pMainDlg->m_numViewMode && !pMainDlg->m_numSaveAsHex)
    {
        sprintf (buff, "%08X %-8s %10d", pMainDlg->GetModemTimeStamp (), SCRIPT_GRAPH, val);
    }
    else
    {
        sprintf (buff, "%08X %-8s %08X", pMainDlg->GetModemTimeStamp (), SCRIPT_GRAPH, val);
    }
    pMainDlg->AddFdpMsg (buff);
}

float CInterpreter::getFloat (CONST_INFO *pCi)
{
    if (pCi->type == T_FLOAT)
    {
        return pCi->fvalue;
    }
    else
    {
        return (float)pCi->value;
    }
}

long CInterpreter::getLong (CONST_INFO *pCi)
{
    if (pCi->type == T_FLOAT)
    {
        return (long)pCi->fvalue;
    }
    else
    {
        return pCi->value;
    }
}

void CInterpreter::doMathFunc (CONST_INFO *pCi, CONST_INFO *pCi1, double (*mathCb)(double))
{
    if (pCi->type == T_LONG)
    {
        pCi->value = (long)(*mathCb)(getFloat (pCi1)); // warning C4244: '=': conversion from 'double' to 'long', possible loss of data
    }
    else
    {
        pCi->fvalue = (float)(*mathCb)(getFloat (pCi1)); // warning C4244: '=': conversion from 'double' to 'float', possible loss of data
    }    
}

float CInterpreter::calcFloat (CONST_INFO *p1, CONST_INFO *p2, CMD_TYPE type)
{
    switch (type)
    {
    case ADD:   return getFloat (p1) + getFloat (p2);
    case SUB:   return getFloat (p1) - getFloat (p2);
    case MUL:   return getFloat (p1) * getFloat (p2);
    case DIV:   return getFloat (p1) / getFloat (p2);
    case POW:   return pow (getFloat (p1), getFloat (p2));
    case AND:   return (float)(getLong (p1) & getLong (p2)); // warning C4244: 'return': conversion from 'long' to 'float', possible loss of data
    case OR:    return (float)(getLong (p1) | getLong (p2)); // warning C4244: 'return': conversion from 'long' to 'float', possible loss of data
    case XOR:   return (float)(getLong (p1) ^ getLong (p2)); // warning C4244: 'return': conversion from 'long' to 'float', possible loss of data
    case LSF:   return (float)(getLong (p1) << getLong (p2)); // warning C4244: 'return': conversion from 'long' to 'float', possible loss of data
    case RSF:   return (float)(getLong (p1) >> getLong (p2)); // warning C4244: 'return': conversion from 'long' to 'float', possible loss of data
    case MOD:   return fmod (getFloat (p1),  getFloat (p2));
    default:    MSGOUTF ("Invalid cmdType  for calcFloat = %d\n", type); return 0;
    }
}

long CInterpreter::calcLong (CONST_INFO *p1, CONST_INFO *p2, CMD_TYPE type)
{
    switch (type)
    {
    case ADD:   return getLong (p1) + getLong (p2);
    case SUB:   return getLong (p1) - getLong (p2);
    case MUL:   return getLong (p1) * getLong (p2);
    case DIV:   return getLong (p1) / getLong (p2);
    case POW:   return (long)pow (getLong (p1), getLong (p2)); // warning C4244: 'return': conversion from 'double' to 'long', possible loss of data
    case AND:   return getLong (p1) & getLong (p2);
    case OR:    return getLong (p1) | getLong (p2);
    case XOR:   return getLong (p1) ^ getLong (p2);
    case LSF:   return getLong (p1) << getLong (p2);
    case RSF:   return getLong (p1) >> getLong (p2);
    case MOD:   return getLong (p1) %  getLong (p2);    
    default:    MSGOUTF ("Invalid cmdType  for calcLong = %d\n", type); return 0;    
    }
}

void CInterpreter::threeParamCalc (BOOL bFloat, CONST_INFO *pCi, CONST_INFO *pCi1, CONST_INFO *pCi2, CMD_TYPE type)
{
    if (bFloat)
    {
        if (pCi->type == T_LONG)
        {
            if (pCi1->type == T_FLOAT && pCi2->type == T_FLOAT)
            {
                pCi->value = (long)calcFloat (pCi1, pCi2, type);
            }
            else
            {
                pCi->value = calcLong (pCi1, pCi2, type);
            }
        }
        else
        {
            pCi->fvalue = calcFloat (pCi1, pCi2, type);
        }
    }
    else
    {
        if (pCi->type == T_LONG)
        {
            pCi->value = calcLong (pCi1, pCi2, type);
        }
        else
        {
            pCi->fvalue = (float)calcLong (pCi1, pCi2, type);
        }
    }

}

void CInterpreter::runCode (void)
{
    #define MAX_STACK_SIZE  1024
    
    UINT32      stack[MAX_STACK_SIZE], sp = MAX_STACK_SIZE;
    OBJ_CODE    *pC;
    UINT32      pc; /* program counter, return address */
    BOOL        bEnd = FALSE;
    float       fp1, fp2;
    long        p1, p2;    
    CONST_INFO  ci, *pCi, *pCi1, *pCi2;
    char        temp[128], *ptr;
    BOOL        bJmp;
    UINT32      to, i;
    long        base;
    ARR_INFO    *pAi, *pAi1;
    UINT32      param[2];

    for (i = 0; i < arrInfCnt; i++)
    {
        arrInfo[i].memory = (UINT32*)malloc (arrInfo[i].size * sizeof (UINT32));
        if (!arrInfo[i].memory)
        {
            MSGOUTF ("memory allocation failed for array!\n");
            return;
        }
    }

    srand (GetTickCount ());
    timeBeginPeriod (1);
    
    pc = mainLine;
    
    while (!bEnd && pMainDlg->m_bScriptRun)
    {
        pC = &objCode[pc];

        //DPRINT ("%04d: %s\n", pc, cmdName[pC->cmd]);

        pCi = (CONST_INFO*)pC->threeCmd.para[0];
        pCi1 = (CONST_INFO*)pC->threeCmd.para[1];
        pCi2 = (CONST_INFO*)pC->threeCmd.para[2];

        switch (pC->cmd)
        {
        case RET:
            if (sp + 1 > MAX_STACK_SIZE)
            {
                bEnd = TRUE;   
                MSGOUTF ("call stack underflow, pc=%d", pc);
                continue;
            }
            pc = stack[sp];
            sp++;            
            break;
            
        case WAIT:
            Sleep (getLong (pCi1));
            break;
            
        case INC:
            if (pCi->type == T_LONG)
            {
                pCi->value++;
            }
            else
            {
                pCi->fvalue++;
            }
            break;
            
        case DEC:            
            if (pCi->type == T_LONG)
            {
                pCi->value--;
            }
            else
            {
                pCi->fvalue--;
            }
            break;

        case TIME:
            if (pCi->type == T_LONG)
            {
                pCi->value = timeGetTime ();
            }
            else
            {
                pCi->fvalue = (float)timeGetTime (); // warning C4244: '=': conversion from 'DWORD' to 'float', possible loss of data
            }
            break;

        case RND:
            if (pCi->type == T_LONG)
            {
                pCi->value = rand() * rand();
            }
            else
            {
                pCi->fvalue = (float)(rand() * rand()); // warning C4244: '=': conversion from 'int' to 'float', possible loss of data
            }
            break;            

        case GOS:
            if (sp == 0)
            {
                bEnd = TRUE;
                MSGOUTF ("call stack overflow, pc=%d\n", pc);
                continue;
            }
            sp--;
            stack[sp] = pc;
            
        case GO: 
            pc = pC->para;
            continue;
            
        case SET: 
            if (pCi->type == T_LONG)
            {
                pCi->value = getLong (pCi1);    
            }
            else
            {
                pCi->fvalue = getFloat (pCi1);
            }
            break;
            
        case INV:
            if (pCi->type == T_LONG)
            {
                pCi->value = ~(getLong (pCi1));    
            }
            else
            {
                pCi->fvalue = (float)(~(getLong (pCi1)));
            }            
            break;

        case SIN:
            doMathFunc (pCi, pCi1, sin);
            break;

        case COS:
            doMathFunc (pCi, pCi1, cos);
            break;

        case TAN:
            doMathFunc (pCi, pCi1, tan);
            break;

        case ASIN:
            doMathFunc (pCi, pCi1, asin);
            break;

        case ACOS:
            doMathFunc (pCi, pCi1, acos);
            break;

        case ATAN:
            doMathFunc (pCi, pCi1, atan);
            break;      

        case SINH:
            doMathFunc (pCi, pCi1, sinh);
            break;

        case COSH:
            doMathFunc (pCi, pCi1, cosh);
            break;

        case TANH:
            doMathFunc (pCi, pCi1, tanh);
            break; 

        case EXP:
            doMathFunc (pCi, pCi1, exp);
            break; 
            
        case LOG:
            doMathFunc (pCi, pCi1, log10);
            break; 
            
        case LN:
            doMathFunc (pCi, pCi1, log);
            break; 

        case SQRT:
            doMathFunc (pCi, pCi1, sqrt);
            break; 
            
        case ADD: 
        case SUB: 
        case MUL: 
        case DIV: 
        case POW:
        case MOD:            
            threeParamCalc (TRUE, pCi, pCi1, pCi2, (CMD_TYPE)pC->cmd);
            break;
            
        case AND: 
        case OR: 
        case XOR: 
        case RSF: 
        case LSF:
            threeParamCalc (FALSE, pCi, pCi1, pCi2, (CMD_TYPE)pC->cmd);            
            break;
            
        case IF:
            if (pCi->type == T_FLOAT || pCi1->type == T_FLOAT)
            {
                fp1 = getFloat (pCi);
                fp2 = getFloat (pCi1);
                switch (pC->ifCmd.cmpType)
                {
                case EQ:    bJmp = (fp1==fp2); break; 
                case NEQ:   bJmp = (fp1!=fp2); break;
                case GR:    bJmp = (fp1> fp2); break;
                case GE:    bJmp = (fp1>=fp2); break;
                case LS:    bJmp = (fp1< fp2); break;
                case LE:    bJmp = (fp1<=fp2); break;
                }
            }
            else
            {
                p1 = getLong (pCi);
                p2 = getLong (pCi1);
                switch (pC->ifCmd.cmpType)
                {
                case EQ:    bJmp = (p1==p2); break; 
                case NEQ:   bJmp = (p1!=p2); break;
                case GR:    bJmp = (p1> p2); break;
                case GE:    bJmp = (p1>=p2); break;
                case LS:    bJmp = (p1< p2); break;
                case LE:    bJmp = (p1<=p2); break;
                }
            }
            if (bJmp) 
            {
                pc = pC->ifCmd.jmpLine;
                continue;
            }
            break;

        case PRO:
            outDir = (OUT_DIR)pC->para;
            break;
            
        case PRS:
            if (outDir != GRAPH)
            {
                pushStrF ("%s", pC->prsCmd.str);
            }
            break;
            
        case PRD:            
            if (outDir == GRAPH)
            {
                AddValueToGraph (getLong (pCi1));
            }
            else
            {
                pushStrF ("%d", getLong (pCi1));
            }
            break;
            
        case PRH:
            if (outDir == GRAPH)
            {
                AddValueToGraph (getLong (pCi1));
            }
            else
            {
                pushStrF ("%X", getLong (pCi1));
            }
            break;
            
        case PRB:
            if (outDir == GRAPH)
            {
                AddValueToGraph (getLong (pCi1));
            }
            else
            {
#pragma warning(suppress:4996) // warning C4996: 'itoa': The POSIX name for this item is deprecated. Instead, use the ISO C and C++ conformant name: _itoa.
                itoa (getLong (pCi1), temp, 2);
                pushStrF ("%s", temp);
            }
            break;

        case PRF:
            if (outDir == GRAPH)
            {
                AddValueToGraph (getLong (pCi1));
            }
            else
            {                
                pushStrF ("%f", getFloat (pCi1));                
            }
            break;            

        case PRE:
            if (outDir != GRAPH)
            {
                pushStrF (0);
            }
            break;

        case PRZ:
            if (NULL != pC->przCmd.var)
            {
                if (!addString (prtMsgBuff, &pC->przCmd.var->str, TRUE))
                {
                    MSGOUTF ("add string error : %s\n", prtMsgBuff);
                    bEnd = TRUE;
                }
                else
                {
                    prtPtr = prtMsgBuff;
                }
            }
            break;

        case GETS: 
            to = 100;
            while (--to && mdpLine+1 > pMainDlg->m_mdpMsgInfoList.size ()) Sleep (10);
            if (!to)
            {
                ptrGetBuff = 0;
                break;
            }
            pMainDlg->GetMdpData (getsBuff, mdpLine);
            ptrGetBuff = getsBuff;
            mdpLine++;
            break;

        case GETN:
            if (!ptrGetBuff || !ptrGetBuff[0])
            {
                *pC->twoCmd.para[1] = 0;
                break;
            }
            
            temp[0] = '0';
            ptrGetBuff = getToken (ptrGetBuff, &temp[2], ':');

            base = getLong (pCi2);

            if (base == 16)
            {
                if (!strncmp (&temp[2], "0x", 2))
                {
                    ptr = &temp[4];
                }
                else
                {
                    temp[1] = 'x';
                    ptr = temp;
                }                
            }
            else if (base == 2)
            {
                if (!strncmp (&temp[2], "0b", 2))
                {
                    ptr = &temp[4];
                }
                else
                {                
                    temp[1] = 'b';
                    ptr = temp;
                }
            }
            else
            {
                ptr = &temp[2];
            }            
            if (!ptr[0] || !isNumeric (ptr, &ci))
            {
                *pC->twoCmd.para[1] = 0; /* result */
            }
            else
            {
                CONST_INFO *var = (CONST_INFO*)pC->twoCmd.para[0];
                
                var->type = ci.type;
                var->value = ci.value;
                
                *pC->twoCmd.para[1] = 1; /* result */
            }
            break;

        case CLS:
            pMainDlg->ClearLog ();
            break;

        case SAVE:
            if (0 == pC->strCmd.jmpLine)
            {
                pMainDlg->m_saveFileName = pC->prsCmd.str;
                pMainDlg->LogSave (FALSE);
            }
            else if (NULL != pC->strCmd.str)
            {
                VAR_INFO *pVarInf = (VAR_INFO *)pC->strCmd.str;
                if (T_STRING == pVarInf->type && NULL != pVarInf->str)
                {
                    pMainDlg->m_saveFileName = pVarInf->str;
                    pMainDlg->LogSave (FALSE);
                }
            }
            break;

        case FILENAME:
            if (outFilePtr) fclose (outFilePtr);
            outFilePtr = fopen (pC->prsCmd.str, "w");
            if (!outFilePtr) MSGOUTF ("File open error : %s", pC->prsCmd.str);
            break;

        case MEMR:  
            pAi = (ARR_INFO*)pCi;
            p1 = getLong (pCi1);
            if (p1 >= (long)(pAi->size)) // warning C4018: '>=': signed/unsigned mismatch
            {
                MSGOUTF ("array read index is out of range : %d>=%d for %s\n", p1, pAi->size, pAi->name);
                bEnd = TRUE;
            }
            else
            {
                pCi2->value = pAi->memory[p1];
            }
            break;

        case MEMW:
            pAi = (ARR_INFO*)pCi;
            p1 = getLong (pCi1);
            if (p1 >= (long)(pAi->size)) // warning C4018: '>=': signed/unsigned mismatch
            {
                MSGOUTF ("array write index is out of range : %d>=%d for %s\n", p1, pAi->size, pAi->name);
                bEnd = TRUE;
            }
            else
            {
                pAi->memory[p1] = pCi2->value;
            }
            break;

        case FFT:
        case IFFT:
            pAi = (ARR_INFO*)pCi;
            pAi1 = (ARR_INFO*)pCi1;
            p1 = getLong (pCi2);
            if (pAi->size != pAi1->size)
            {
                MSGOUTF ("fft array size of real and imag is not the same\n");
                bEnd = TRUE;
                break;
            }
            if (pAi->size != p1)
            {
                MSGOUTF ("fft array size is not the same as fft size\n");
                bEnd = TRUE;
                break;
            }            
            fft ((float*)pAi->memory, (float*)pAi1->memory, p1, pC->cmd == IFFT);
            break;

        case TCPO:
            if (pMainDlg->m_sock.m_bConnect)
            {
                break;
            }
            param[0] = (UINT32)pC->tcpoCmd.ipaddr;
            param[1] = (UINT32)getLong (pCi1);
            pMainDlg->SendMessage (WM_SOCKET_CONTROL, 1, (UINT)param);
            base = 100;
            while (base-- && !pMainDlg->m_sock.m_bConnect) Sleep (10);
            break;
            
        case TCPC:
            if (pMainDlg->m_sock.m_bConnect)
            {
                pMainDlg->SendMessage (WM_SOCKET_CONTROL, 0, 0);
            }
            break;

        case SCMP:
            if (!ptrGetBuff || !ptrGetBuff[0])
            {
                break;
            }
            if (!strcmp (ptrGetBuff, pC->strCmd.str))
            {
                pc = pC->strCmd.jmpLine;
                continue;
            }
            break;
            
        case SSTR:
            if (!ptrGetBuff || !ptrGetBuff[0])
            {
                break;
            }
            if (strstr (ptrGetBuff, pC->strCmd.str))
            {
                pc = pC->strCmd.jmpLine;
                continue;
            }            
            break;
            
        case END:
            bEnd = TRUE;   
            break;
        }
        pc++;
    }

    if (outFilePtr)
    {
        fclose (outFilePtr);
    }

    timeBeginPeriod (0);
}

void CInterpreter::saveObjCode (char *filename)
{
    FILE *fp = fopen (filename, "wb");
    if (!fp) return;

    fwrite (&codeLineCnt, 1, sizeof (codeLineCnt), fp);
    fwrite (objCode, codeLineCnt, sizeof (OBJ_CODE), fp);
    fwrite (&varInfCnt, 1, sizeof (varInfCnt), fp);
    fwrite (varInf, varInfCnt, sizeof (VAR_INFO), fp);
    fwrite (&constArrCnt, 1, sizeof (constArrCnt), fp);
    fwrite (constArray, constArrCnt, sizeof(long), fp);
    fwrite (&prtStrIdx, 1, sizeof (prtStrIdx), fp);
    fwrite (prtStrings, 1, prtStrIdx, fp);

    fclose (fp);
}

void CInterpreter::loadObjCode (char *filename)
{
    FILE *fp = fopen (filename, "rb");
    if (!fp) return;

    freeCode ();

    fread (&codeLineCnt, 1, sizeof (codeLineCnt), fp);
    fread (objCode, codeLineCnt, sizeof (OBJ_CODE), fp);
    fread (&varInfCnt, 1, sizeof (varInfCnt), fp);
    fread (varInf, varInfCnt, sizeof (VAR_INFO), fp);
    fread (&constArrCnt, 1, sizeof (constArrCnt), fp);
    fread (constArray, constArrCnt, sizeof(long), fp);
    fread (&prtStrIdx, 1, sizeof (prtStrIdx), fp);
    fread (prtStrings, 1, prtStrIdx, fp);

    fclose (fp);
}

void CInterpreter::loadAndRun (char *file, BOOL bRun)
{
    int errLine;

    allocBuffer ();
    errLine = loadCode (file);
    if (errLine < 0)
    {
        msg (0);
    }    
    else
    {
        if (mainLine == -1)
        {
            msg ("there is no \":main\" label");
            msg (0);
        }
        else
        {
            errLine = convertObjCode ();
            if (errLine >= 0)
            {
                if (errLine < (int)(codeLineCnt)) // warning C4018: '<': signed/unsigned mismatch
                {
                    msg ("line %d error : %s\n", code[errLine].line, code[errLine].codeStr);
                }
                msg (0);
            }
            else if (bRun)
            {
                //saveObjCode ("d:\\objcode.bin");
                runCode ();
            }
            else
            {
                msg ("No Error");
                msg (0);
            }            
        }
    }
    freeCode ();
    freeBuffer ();

    pMainDlg->AddMdpMsg ("Script end");
}

