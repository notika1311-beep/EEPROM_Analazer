// MsgCodeParser.cpp: implementation of the CMsgCodeParser class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "R2D.h"
#include "MsgCodeParser.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMsgCodeParser::CMsgCodeParser()
{
    m_bLoad = FALSE;
}

CMsgCodeParser::~CMsgCodeParser()
{
    if (m_msgCodeInfo.size ())
    {
        m_msgCodeInfo.clear ();
    }
}

char *trimLeft (char *str)
{
    if (str == 0)
    {
        return 0;
    }
    while (*str)
    {
        if (*str != ' ' && *str != '\t' && *str != 0x0A && *str != 0x0D)
        {
            break;
        }
        str++;
    }
    return str;
}

void trimRight (char *str)
{
    char *bigin = str;
    
    if (str == 0 || *str == 0)
    {
        return;
    }
    while (*str++);
    str -= 2;
    while (str >= bigin)
    {
        if (*str != ' ' && *str != '\t' && *str != 0x0A && *str != 0x0D)
        {
            break;
        }
        *str = 0;
        str--;
    }
}

BOOL isNumber (char *str, int *val)
{
    UINT32 base = 10;
    long   sign = 1;
    UINT8  val8;
   
    if (!str || !str[0]) return 0;
   
    *val = 0;
    
    if (str[0] == '-')
    {
        sign = -1;
        str++;
    }
    else if (str[0] == '+')
    {
        str++;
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
            if (val)
            {
                if (*str >= 'a') val8 = *str - 'a' + 10;
                else if (*str >= 'A') val8 = *str - 'A' + 10;
                else val8 = *str - '0';
                *val = *val * base + val8;
            }
        }
        else
        {
            return 0;
        }
        str++;
    }    

    *val *= sign;
    
    return 1;
}

void StrnCpyWithoutCrLf (char *dst, char *src, int len)
{
    int cnt = 0;
    while (cnt < len && *src && *src != 0x0D && *src != 0x0A)
    {
        *dst++ = *src++;
        cnt++;
    }
    *dst = 0;
}

BOOL isGarbageCh (char ch)
{
    return  ch == '#' || ch == '*' || ch == '/' || 
            ch == '{' || ch == '}' || ch == '=' ||
            ch == 't' || ch == '-' || ch == 0x0D || 
            ch == 0x0A;
}

void CMsgCodeParser::LoadMsgInfo (CString file)
{
    FILE    *fp;
    char    line[128], *ptr, *val, *name;
    UINT32  idx = 0;
    MSG_CODE msgInfo;

    m_iniFileName = file;
    
    fp = fopen (m_iniFileName, "r");
    if (!fp)
    {
        CString str;
        str.Format ("[%s] Message Code Info file is not exist !!", file);
        AfxMessageBox (str);
        return;
    }

    if (m_msgCodeInfo.size ())
    {
        m_msgCodeInfo.clear ();
    }       
    
    while (!feof (fp) && fgets (line, sizeof(line), fp))
    {
        ptr = trimLeft (line);
        if (isGarbageCh (*ptr))
        {
            continue;
        }
        if (*ptr == 0 || !strncmp (ptr, "TASK", 4) || !strncmp (ptr, "MAX_", 4))
        {
            continue;
        }
        
        name = strtok (ptr, "=, ");       
        val = strtok (NULL, "=, ");
        val = trimLeft (val);   
        if (val && *val)
        {
            trimRight (val);
            if (isDigitString (val))
            {
                idx = atoi (val); 
            }
        }
        msgInfo.code = idx;
        strncpy (msgInfo.name, name, sizeof(msgInfo.name)-1);
        m_msgCodeInfo.push_back (msgInfo);
        //DPRINT ("%d:%s\n", idx, name);
        idx++;
    }
    fclose (fp);

    m_bLoad = TRUE;
}

char* CMsgCodeParser::GetMsgString (UINT32 msgCode)
{
    UINT32 i;

    for (i = 0; i < m_msgCodeInfo.size (); i++)
    {
        if (msgCode == m_msgCodeInfo[i].code)
        {
            return m_msgCodeInfo[i].name;
        }
    }

    return 0;
}

