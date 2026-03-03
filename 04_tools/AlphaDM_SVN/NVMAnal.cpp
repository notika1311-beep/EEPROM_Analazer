// NVMAnal.cpp: implementation of the CNVMAnal class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "R2D.h"
#include "NVMAnal.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

extern CR2DDlg *pMainDlg;

CNVMAnal::CNVMAnal()
{
    m_nvItem = NULL;
    m_nvItemNo = 0;
    m_nvTotalSize = 0;
}

CNVMAnal::~CNVMAnal()
{
    if (m_nvItem) free (m_nvItem);
}

UINT32 CNVMAnal::LoadNVMIni (void)
{
    char        str[512], *ptr, *tok;
    FILE        *fp;
    BOOL        startFlag = 0;
    UINT8       bSigned = 0x80;
    UINT32      baseSize, len;
    NVM_ITEM    *pNV;
    
    sprintf (str, "%s%s", (LPCTSTR)pMainDlg->m_appPath, (LPCTSTR)pMainDlg->m_nvmFile);
    fp = fopen (str, "r");
    if (!fp) return 0;

    if (m_nvItem) free (m_nvItem);
    
    m_nvItem = NULL;
    m_nvItemNo = 0;
    m_nvTotalSize = 0;
    m_headerLines = 3;

    memset (m_writeCmd, 0x00, sizeof (m_writeCmd));
    memset (m_flushCmd, 0x00, sizeof (m_flushCmd));

    while (!feof (fp))
    {
        fgets (str, sizeof (str), fp);
        ptr = trimLeft (str);
        trimRight (ptr);

        if (ptr[0] == '}') break;
        else if (ptr[0] == '{') startFlag = 1;
        else if (!strncmp (ptr, "//", 2)) continue;
        else if (startFlag)
        {
            tok = strtok (ptr, " ");
            if (tok)
            {
                if (!strcmp (tok, "UINT8")) 
                {
                    baseSize = 1;
                    bSigned = 0;
                }
                else if (!strcmp (tok, "INT8") || !strcmp (tok, "char"))
                {
                    baseSize = 1;
                    bSigned = 0x80;
                }
                else if (!strcmp (tok, "UINT16"))
                {
                    baseSize = 2;
                    bSigned = 0;
                }
                else if (!strcmp (tok, "INT16")) 
                {
                    baseSize = 2;
                    bSigned = 0x80;
                }
                else if (!strcmp (tok, "UINT32"))
                {
                    baseSize = 4;
                    bSigned = 0;
                }
                else if (!strcmp (tok, "INT32")) 
                {
                    baseSize = 4;
                    bSigned = 0x80;
                }
                else continue;
                
                tok = strtok (NULL, ";");
                tok = trimLeft (tok);
                trimRight (tok);
                
                m_nvItemNo++;
                m_nvItem = (NVM_ITEM*)realloc (m_nvItem, sizeof (NVM_ITEM) * m_nvItemNo);
                pNV = &m_nvItem[m_nvItemNo-1];

                len = strlen (tok);
                ptr = &tok[len-1];
                pNV->typeSize = baseSize | bSigned;
                
                if (*tok == 'i') tok++;                
                if (*ptr == ']') /* array */
                {
                    *ptr = 0;
                    while (*ptr != '[') ptr--;
                    *ptr = 0;
                    ptr++;
                    strcpy (pNV->name, tok);
                    pNV->size = atoi (ptr);
                }
                else
                {
                    strcpy (pNV->name, tok);
                    pNV->size = 1;
                }             
                pNV->offset = m_nvTotalSize;
                m_nvTotalSize += pNV->size * baseSize;                
            }
        }
        else
        {
            if (!strncmp (ptr, "BaseAddress", sizeof("BaseAddress")-1))
            {
                tok = strtok (ptr, "=");    /* BaseAddress */
                if (tok)
                {
                    tok = strtok (NULL, ",");
                    if (tok)
                    {
                        m_baseAddr[0] = pMainDlg->StrToHex (&tok[2]);
                        tok = strtok (NULL, ",");
                        if (tok)
                        {
                            m_baseAddr[1] = pMainDlg->StrToHex (&tok[2]);
                        }
                    }
                }
            }
            else if (!strncmp (ptr, "WriteCommand", sizeof("WriteCommand")-1))
            {
                tok = strtok (ptr, "=");    /* skip NvWriteCommand */
                if (tok)
                {
                    tok = strtok (NULL, "\r\n");  
                    if (tok)
                    {
                        strncpy (m_writeCmd, tok, sizeof (m_writeCmd)-1);
                    }
                }

            }
            else if (!strncmp (ptr, "FlushCommand", sizeof("FlushCommand")-1))
            {
                tok = strtok (ptr, "=");    /* skip NVFlushCommand */
                if (tok)
                {
                    tok = strtok (NULL, "\r\n");  
                    if (tok)
                    {
                        strncpy (m_flushCmd, tok, sizeof (m_flushCmd)-1);
                    }
                }
            }
            else if (!strncmp (ptr, "HeaderLines", sizeof("HeaderLines")-1))
            {
                tok = strtok (ptr, "=");    
                if (tok)
                {
                    tok = strtok (NULL, "\r\n");  
                    if (tok)
                    {
                        m_headerLines = atoi (tok);
                    }
                }
            }
        }
    }

    fclose (fp);

    ParseCommand ();

    return m_nvItemNo;
}

#define CHECK_TOKEN_LIST_SIZE() if (m_tokenInfoCnt >= TOKEN_INFO_MAX_SIZE) {AfxMessageBox ("Too many tokens !"); return; }
    
void CNVMAnal::ParseCommand (void)
{      
    #define NVM_TOKEN(a) { #a, sizeof(#a)-1, NV_CMD_TK_##a }
    static NVM_CMD_TOKEN nvmTokenList[NV_CMD_TK_MAX] = 
    {
        NVM_TOKEN (STR),
        NVM_TOKEN (ID),
        NVM_TOKEN (SIZE_BYTE),
        NVM_TOKEN (SIZE_TYPE),
        NVM_TOKEN (OFFSET),
        NVM_TOKEN (DATA_BYTE_ARRAY),
        NVM_TOKEN (DATA_BYTE_STREAM),        
        NVM_TOKEN (DATA_TYPE_ARRAY)
    };
    
    int  i;
    char *ptr, *strPtr = NULL;

    m_tokenInfoCnt = 0;
    memset (m_tokenInfoList, 0x00, sizeof (m_tokenInfoList));

    ptr = trimLeft (m_writeCmd);
    trimRight (m_writeCmd);
    
    while (*ptr)
    {
        for (i = 1; i < NV_CMD_TK_MAX; i++)
        {
            NVM_CMD_TOKEN *pTK = &nvmTokenList[i];
            
            if (!strncmp (ptr, pTK->tokenString, pTK->tokenStrSize))
            {
                CHECK_TOKEN_LIST_SIZE();
                    
                if (strPtr)
                {
                    m_tokenInfoList[m_tokenInfoCnt].type = NV_CMD_TK_STR;
                    strncpy (m_tokenInfoList[m_tokenInfoCnt].string, strPtr, ptr - strPtr);
                    strPtr = NULL;
                    m_tokenInfoCnt++;
                }
                
                CHECK_TOKEN_LIST_SIZE();
                
                m_tokenInfoList[m_tokenInfoCnt].type = pTK->tokenType;
                ptr += pTK->tokenStrSize;                    
                m_tokenInfoCnt++;
                goto next;
            }
            
        }
        if (!strPtr)
        {
            strPtr = ptr;
        }
        ptr++;
next:;
    }

    if (strPtr)
    {
        CHECK_TOKEN_LIST_SIZE();
        
        m_tokenInfoList[m_tokenInfoCnt].type = NV_CMD_TK_STR;
        strncpy (m_tokenInfoList[m_tokenInfoCnt].string, strPtr, ptr - strPtr);
        strPtr = NULL;
        m_tokenInfoCnt++;
    }
}


