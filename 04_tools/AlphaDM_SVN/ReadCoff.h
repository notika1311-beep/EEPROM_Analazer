// ReadCoff.h: interface for the CReadCoff class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_READCOFF_H__INCLUDED_)
#define AFX_READCOFF_H__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <vector>
#include "coff.h"
#include "ReadElf.h"

using namespace std;

class CReadCoff
{
public:
    CReadCoff();
    virtual ~CReadCoff();    

    int ReadSymbol (char *file);
    int ReadSectionHeader (int sect_num, SECT_HEADER *sect_hdr, FILE *fp);
    int ReadSymbolEntry (int symb_num, SYMBOL_ENTRY *symb_ent, FILE *fp);
    void Sort (int type);

    COFF_HEADER         m_fileHdr;
    vector <ELF_SYMBOL> m_symListVar;
    vector <ELF_SYMBOL> m_symListFunc;
    vector <ELF_SYMBOL> m_symListTemp;
    UINT32              m_funcTotalSize;
    UINT32              m_varTotalSize;
    BOOL                m_bAddrSorted;
};

#endif // !defined(AFX_READCOFF_H__INCLUDED_)
