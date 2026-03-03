// MsgCodeParser.h: interface for the CMsgCodeParser class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_MSGCODEPARSER_H__60D3561F_9CDF_4C37_B140_05A704C57B7D__INCLUDED_)
#define AFX_MSGCODEPARSER_H__60D3561F_9CDF_4C37_B140_05A704C57B7D__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <vector>
using namespace std;

typedef struct 
{
	UINT32 code;
	char   name[32];
}
MSG_CODE;

class CMsgCodeParser  
{
public:
	CMsgCodeParser();
	virtual ~CMsgCodeParser();

public:
	CString				m_iniFileName;
	vector<MSG_CODE>	m_msgCodeInfo;
    BOOL                m_bLoad;

public:
	void    LoadMsgInfo (CString file);
    char*   GetMsgString (UINT32 msgCode);
};

#endif // !defined(AFX_MSGCODEPARSER_H__60D3561F_9CDF_4C37_B140_05A704C57B7D__INCLUDED_)
