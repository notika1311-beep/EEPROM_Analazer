// ReadElf.h: interface for the CReadElf class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_READELF_H__E0BB0133_F1DD_47CC_9F1D_0C4B89CECA80__INCLUDED_)
#define AFX_READELF_H__E0BB0133_F1DD_47CC_9F1D_0C4B89CECA80__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <vector>
#include "elf.h"

using namespace std;

typedef struct
{
    char name[64];
    UINT32 addr;
    UINT32 size;
}
ELF_SYMBOL;

class CReadElf  
{
public:
	CReadElf();
	virtual ~CReadElf();    

    int ReadSymbol (char *elfFile);
    int ReadSectionHeader (int sect_num, Elf32_Shdr *sect_hdr, FILE *fp);
    int ReadSymbolTable (int sect_num, FILE *fp, Elf32_Shdr *sect_hdr);
    void Sort (int type);

    Elf32_Ehdr          m_elfHdr;
    vector <ELF_SYMBOL> m_symListVar;
    vector <ELF_SYMBOL> m_symListFunc;
    UINT32              m_funcTotalSize;
    UINT32              m_varTotalSize;
    BOOL                m_bAddrSorted;
};

#endif // !defined(AFX_READELF_H__E0BB0133_F1DD_47CC_9F1D_0C4B89CECA80__INCLUDED_)
