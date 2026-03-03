// ReadCoff.cpp: implementation of the CReadCoff class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "R2D.h"
#include "ReadCoff.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

int compareAddr (const void *a , const void *b);
int compareSize (const void *a , const void *b);

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CReadCoff::CReadCoff()
{
    m_bAddrSorted = FALSE;
}

CReadCoff::~CReadCoff()
{
    m_symListVar.clear ();
    m_symListFunc.clear ();
    m_symListTemp.clear ();
}

void CReadCoff::Sort (int type)
{
    switch (type)
    {        
    case 0: /* addr */
        if (!m_bAddrSorted)
        {
            qsort ((void*)&m_symListVar[0], m_symListVar.size(), sizeof (ELF_SYMBOL), compareAddr);
            qsort ((void*)&m_symListFunc[0], m_symListFunc.size(), sizeof (ELF_SYMBOL), compareAddr);    
            m_bAddrSorted = TRUE;
        }
        break;
        
    case 1: /* size */
        qsort ((void*)&m_symListVar[0], m_symListVar.size(), sizeof (ELF_SYMBOL), compareSize);
        qsort ((void*)&m_symListFunc[0], m_symListFunc.size(), sizeof (ELF_SYMBOL), compareSize);    
        m_bAddrSorted = FALSE;
        break;

    case 2: /* name */        
        qsort ((void*)&m_symListVar[0], m_symListVar.size(), sizeof (ELF_SYMBOL), (int (*)(const void *, const void *))strcmp);
        qsort ((void*)&m_symListFunc[0], m_symListFunc.size(), sizeof (ELF_SYMBOL), (int (*)(const void *, const void *))strcmp);    
        m_bAddrSorted = FALSE;
        break;        
    }
}

int CReadCoff::ReadSectionHeader (int sect_num, SECT_HEADER *sect_hdr, FILE *fp)
{
    int numsect;
    int sect_hdr_off;

    if (NULL == sect_hdr || NULL == fp)
    {
        return 0;
    }

    numsect = m_fileHdr.f_nscns;
    
    if ((numsect < sect_num) || (sect_num < 0))
    {
        return 0;
    }

    sect_hdr_off = sizeof (m_fileHdr) + m_fileHdr.f_opthdr;
    sect_hdr_off += sizeof (SECT_HEADER) * sect_num;
    if (0 != fseek (fp, sect_hdr_off, SEEK_SET))
    {
        return 0;
    }
    if (1 != fread (sect_hdr, sizeof (SECT_HEADER), 1, fp))
    {
        return 0;
    }

    return 1;
}

int CReadCoff::ReadSymbolEntry (int symb_num, SYMBOL_ENTRY *symb_ent, FILE *fp)
{
    int         numsymb;
    int         symb_ent_off;
    int         str_tbl_off;
    AUX_ENTRY   aux;
    AUX_ENTRY   aux2;
    SECT_HEADER sect_hdr;
    ELF_SYMBOL  symbol;

    static INT32    f_offset = 0;
    static INT32    f_start = 0;

    if (NULL == symb_ent || NULL == fp)
    {
        return 0;
    }

    numsymb = m_fileHdr.f_nsyms;
    
    if ((numsymb < symb_num) || (symb_num < 0))
    {
        return 0;
    }

    symb_ent_off = m_fileHdr.f_symptr;
    symb_ent_off += sizeof (SYMBOL_ENTRY) * symb_num;
    if (0 != fseek (fp, symb_ent_off, SEEK_SET))
    {
        return 0;
    }
    if (1 != fread (symb_ent, sizeof (SYMBOL_ENTRY), 1, fp))
    {
        return 0;
    }

    if (0 < symb_ent->n_numaux)
    {
        if (1 != fread (&aux, sizeof(AUX_ENTRY), 1, fp))
        {
            return 0;
        }
        if (1 < symb_ent->n_numaux)
        {
            if (1 != fread (&aux2, sizeof(AUX_ENTRY), 1, fp))
            {
                return 0;
            }
        }
    }

    switch (symb_ent->n_sclass)
    {
    case C_EXT:
    case C_STAT:
        if (C_STAT == symb_ent->n_sclass && 0x0032 == symb_ent->n_type)
        {
            break;
        }
        if (symb_ent->n_scnum <= 0)
        {
            break;
        }

        if (0 != symb_ent->n_name.u.s.zeroes)
        {
            if ('_' == symb_ent->n_name.u.name[0])
            {
                strncpy (symbol.name, &symb_ent->n_name.u.name[1], sizeof (symb_ent->n_name.u.name) - 1);
                symbol.name[8] = '\0';
            }
            else
            {
                strncpy (symbol.name, &symb_ent->n_name.u.name[0], sizeof (symb_ent->n_name.u.name));
                symbol.name[9] = '\0';
            }
        }
        else
        {
            str_tbl_off = m_fileHdr.f_symptr;
            str_tbl_off += sizeof (SYMBOL_ENTRY) * m_fileHdr.f_nsyms;
            str_tbl_off += symb_ent->n_name.u.s.offset;
            symbol.name[0] = '\0';
            if (0 == fseek (fp, str_tbl_off, SEEK_SET))
            {
                fgets (symbol.name, sizeof (symbol.name), fp);
            }
            if ('_' == symbol.name[0])
            {
                memmove (symbol.name, &symbol.name[1], sizeof (symbol.name) - 1);
            }
        }

        if (DT_FCN == (0x0030 & symb_ent->n_type) || S_NULL == symb_ent->n_type)
        {
            if (ReadSectionHeader (symb_ent->n_scnum - 1, &sect_hdr, fp))
            {
                if (0 != sect_hdr.s_paddr)
                {
                    symbol.addr = sect_hdr.s_paddr + symb_ent->n_value;
                }
                else
                {
                    symbol.addr = sect_hdr.s_vaddr + symb_ent->n_value;
                }
                symbol.size = 0;
                //if (C_EXT == symb_ent->n_sclass)
                {
                    m_symListTemp.push_back (symbol);
                }
            }
            break;
        }

        symbol.addr = 0xFFFFFFFF;
        symbol.size = 0;

        switch (0x0030 & symb_ent->n_type)
        {
        case DT_NON:
            switch (0x000F & symb_ent->n_type)
            {
            case S_CHAR:
            case S_UCHAR:
                symbol.size = sizeof (char);
                break;
            case S_SHORT:
            case S_USHORT:
                symbol.size = sizeof (short);
                break;
            case S_INT:
            case S_UINT:
                symbol.size = sizeof (int);
                break;
            case S_LONG:
            case S_ULONG:
                symbol.size = sizeof (long);
                break;
            case S_FLOAT:
                symbol.size = sizeof (float);
                break;
            case S_DOUBLE:
                symbol.size = sizeof (double);
                break;
            case S_STRUCT:
            case S_UNION:
            case S_ENUM:
                if (1 == symb_ent->n_numaux)
                {
                    symbol.size = aux.x_sym.x_misc.x_lnsz.x_size;
                }
                else if (2 == symb_ent->n_numaux)
                {
                    symbol.size = aux2.x_sym.x_misc.x_lnsz.x_size * 0x10000 + aux.x_sym.x_misc.x_lnsz.x_size;
                }
                break;
            default:
                break;
            }
            break;
        case DT_PTR:
            symbol.size = sizeof (void *);
            break;
        case DT_ARY:
            if (1 == symb_ent->n_numaux)
            {
                symbol.size = aux.x_sym.x_misc.x_lnsz.x_size;
            }
            else if (2 == symb_ent->n_numaux)
            {
                symbol.size = aux2.x_sym.x_misc.x_lnsz.x_size * 0x10000 + aux.x_sym.x_misc.x_lnsz.x_size;
            }
            break;
        default:
            break;
        }

        if (0 < symbol.size)
        {
            if ('_' == symbol.name[0] && '_' == symbol.name[1])
            {
                size_t sz = strlen (symbol.name);
                if (8 <= sz)
                {
                    if ('0' <= symbol.name[sz - 1] && symbol.name[sz - 1] <= '9')
                    {
                        if ('0' <= symbol.name[sz - 2] && symbol.name[sz - 2] <= '9')
                        {
                            if ('0' <= symbol.name[sz - 3] && symbol.name[sz - 3] <= '9')
                            {
                                if ('0' <= symbol.name[sz - 4] && symbol.name[sz - 4] <= '9')
                                {
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if (ReadSectionHeader (symb_ent->n_scnum - 1, &sect_hdr, fp))
            {
                if (0 != sect_hdr.s_vaddr)
                {
                    symbol.addr = sect_hdr.s_vaddr + symb_ent->n_value;
                }
                else
                {
                    symbol.addr = sect_hdr.s_paddr + symb_ent->n_value;
                }
                //if (C_EXT == symb_ent->n_sclass)
                {
                    m_symListVar.push_back (symbol);
                    m_varTotalSize += symbol.size;
                }
            }
        }
        break;

    case C_FCNS:
FUNC_START:
        if (ReadSectionHeader (symb_ent->n_scnum - 1, &sect_hdr, fp))
        {
            f_start = symb_ent->n_value;
            if (0 != sect_hdr.s_paddr)
            {
                f_offset = sect_hdr.s_paddr + symb_ent->n_value;
            }
            else
            {
                f_offset = sect_hdr.s_vaddr + symb_ent->n_value;
            }
        }
        break;

    case C_FCNE:
    case C_EFCN:
FUNC_END:
        {
            vector <ELF_SYMBOL>::reverse_iterator x;
            for (x = m_symListTemp.rbegin (); x != m_symListTemp.rend (); x++)
            {
                if (x->addr == f_offset)
                {
                    if (0 == x->size)
                    {
                        strncpy (symbol.name, x->name, sizeof (symbol.name));
                        symbol.addr = f_offset;
                        symbol.size = symb_ent->n_value - f_start;
                        m_symListFunc.push_back (symbol);
                        m_funcTotalSize += symbol.size;
                        x->size = symbol.size;
                    }
                    break;
                }
            }
        }
        break;

    case C_FCN:
        if (0 == strcmp (".bf", symb_ent->n_name.u.name))
        {
            goto FUNC_START;
        }
        else if (0 == strcmp (".ef", symb_ent->n_name.u.name))
        {
            goto FUNC_END;
        }
        break;

    default:
        break;
    }

    return 1;
}

int CReadCoff::ReadSymbol (char *file)
{
    FILE            *fp;
    UINT32          i;
    SYMBOL_ENTRY    symbol;

    if (NULL == file)
    {
        return 0;
    }

    fp = fopen (file, "rb");
    if (!fp)
    {
        CString str;
        str.Format ("%s COFF file open error", file);
        AfxMessageBox (str);
        return 0;
    }

    if (1 != fread (&m_fileHdr, sizeof (COFF_HEADER), 1, fp))
    {
        AfxMessageBox ("Cannot read COFF file !");
        fclose (fp);
        return 0;
    }

    if (0 != fseek (fp, m_fileHdr.f_symptr, SEEK_SET))
    {
        AfxMessageBox ("Cannot seek COFF file !");
        fclose (fp);
        return 0;
    }

    m_bAddrSorted = FALSE;

    m_varTotalSize = m_funcTotalSize = 0;

    m_symListVar.clear ();
    m_symListFunc.clear ();

    for (i = 0; i < m_fileHdr.f_nsyms; i++)
    {
        if (!ReadSymbolEntry (i, &symbol, fp))
        {
            AfxMessageBox ("Cannot read COFF symbol !");
            fclose (fp);
            m_symListTemp.clear ();
            return 0;
        }

        i += symbol.n_numaux;
    }

    fclose (fp);
    m_symListTemp.clear ();

    Sort (2);

    return 1;
}
