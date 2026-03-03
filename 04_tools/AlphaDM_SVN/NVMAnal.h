// NVMAnal.h: interface for the CNVMAnal class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_NVMANAL_H__341AAE0B_6102_4CAF_92F0_CBA3E323E1C1__INCLUDED_)
#define AFX_NVMANAL_H__341AAE0B_6102_4CAF_92F0_CBA3E323E1C1__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

typedef struct
{
    char    name[32];
    UINT8   typeSize;
    UINT32  size;
    UINT32  offset;
}
NVM_ITEM;

typedef enum
{
    NV_CMD_TK_STR,
    NV_CMD_TK_ID,
    NV_CMD_TK_SIZE_BYTE,
    NV_CMD_TK_SIZE_TYPE,
    NV_CMD_TK_OFFSET,
    NV_CMD_TK_DATA_BYTE_ARRAY,
    NV_CMD_TK_DATA_BYTE_STREAM,
    NV_CMD_TK_DATA_TYPE_ARRAY,    
    NV_CMD_TK_MAX,    
}
NVM_CMD_TOKEN_TYPE;

typedef struct
{
    char *tokenString;
    int  tokenStrSize;
    NVM_CMD_TOKEN_TYPE tokenType;
}
NVM_CMD_TOKEN;

typedef struct
{
    NVM_CMD_TOKEN_TYPE type;
    char               string[128];
}
TOKEN_INFO;

#define TOKEN_INFO_MAX_SIZE 32

class CNVMAnal  
{
public:
	CNVMAnal();
	virtual ~CNVMAnal();

    UINT32      LoadNVMIni (void);
    void        ParseCommand (void);

    UINT32      m_baseAddr[2];
    NVM_ITEM    *m_nvItem;
    UINT32      m_nvItemNo;
    UINT32      m_nvTotalSize;
    char        m_writeCmd[128];
    char        m_flushCmd[128];
    UINT32      m_headerLines;
    TOKEN_INFO  m_tokenInfoList[TOKEN_INFO_MAX_SIZE];
    UINT32      m_tokenInfoCnt;
};

#endif // !defined(AFX_NVMANAL_H__341AAE0B_6102_4CAF_92F0_CBA3E323E1C1__INCLUDED_)
