// FdpDic.h: interface for the CFdpDic class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_FDPDIC_H__D547A2C4_25F8_43D7_939B_FDA72A21C7FB__INCLUDED_)
#define AFX_FDPDIC_H__D547A2C4_25F8_43D7_939B_FDA72A21C7FB__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <vector>
using namespace std;

typedef struct
{
    char symbol[9];
    char description[256];
}
FDP_DIC;

class CFdpDic  
{
public:
	CFdpDic();
	virtual ~CFdpDic();

public:
    vector<FDP_DIC> m_dic;
    int             m_asciiTable[256];
    BOOL            m_bLoad;

public:
    void LoadFdpDicInfo (CString dicFile);
    char *GetDescription (char *symbol);
};

#endif // !defined(AFX_FDPDIC_H__D547A2C4_25F8_43D7_939B_FDA72A21C7FB__INCLUDED_)
