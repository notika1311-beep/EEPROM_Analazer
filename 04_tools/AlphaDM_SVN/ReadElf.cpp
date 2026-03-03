// ReadElf.cpp: implementation of the CReadElf class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "R2D.h"
#include "ReadElf.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CReadElf::CReadElf()
{
    m_bAddrSorted = FALSE;
}

CReadElf::~CReadElf()
{
    m_symListVar.clear ();
    m_symListFunc.clear ();
}

int CReadElf::ReadSectionHeader (int sect_num, Elf32_Shdr *sect_hdr, FILE *fp)
{
	int numsect;
	int sect_hdr_off;

    numsect = m_elfHdr.e_shnum;
    
	if ((numsect < sect_num) || (sect_num < 0))
	{
		return 0;
	}
    
	sect_hdr_off = m_elfHdr.e_shoff;
	sect_hdr_off += m_elfHdr.e_shentsize * sect_num;
	fseek (fp, sect_hdr_off, SEEK_SET);
	fread (sect_hdr, sizeof (Elf32_Shdr), 1, fp);
    
	return 1;	
}

int compareAddr (const void *a , const void *b)
{
    ELF_SYMBOL *pA = (ELF_SYMBOL*)a;
    ELF_SYMBOL *pB = (ELF_SYMBOL*)b;
    
    return pA->addr - pB->addr;
}

int compareSize (const void *a , const void *b)
{
    ELF_SYMBOL *pA = (ELF_SYMBOL*)a;
    ELF_SYMBOL *pB = (ELF_SYMBOL*)b;
    
    return pA->size - pB->size;
}

void CReadElf::Sort (int type)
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

int CReadElf::ReadSymbolTable (int sect_num, FILE *fp, Elf32_Shdr *sect_hdr)
{
	Elf32_Sym   mysym;
	char        *name_buf;
	int         num_sym,link,i,idx;
	int         sym_data_offset;
	int         sym_data_size;
    int         bind, type;
    ELF_SYMBOL  sym;
        
	/* we have to check to which strtab it is linked */
	link            = sect_hdr->sh_link;
	sym_data_offset = sect_hdr->sh_offset;
	sym_data_size   = sect_hdr->sh_size;
	num_sym         = sym_data_size / sizeof(Elf32_Sym);	
	
	/* read the coresponding strtab */
	if (!ReadSectionHeader (link, sect_hdr, fp))
	{
		return 0;
	}
    
	/* get the offset of strtab in file and seek to it */
	fseek (fp, sect_hdr->sh_offset, SEEK_SET);

	/* read all data from the section to the buffer. */
    name_buf = (char*)malloc (sect_hdr->sh_size);
	fread (name_buf, sect_hdr->sh_size, 1, fp);	
    
	/* so we have the namebuf now seek to symtab data */
	fseek (fp, sym_data_offset, SEEK_SET);
    
	for (i = 0; i < num_sym; i++)
	{				
		fread (&mysym, sizeof (Elf32_Sym), 1, fp);		
        
		idx = mysym.st_name;
        bind = ELF32_ST_BIND (mysym.st_info);
        type = ELF32_ST_TYPE (mysym.st_info);
        
        if (bind == STB_LOCAL || bind == STB_GLOBAL)             
        {
            switch (type)
            {
            case STT_OBJECT:
                strncpy (sym.name, name_buf+idx, sizeof (sym.name)-1);
                sym.name[sizeof (sym.name)-1] = 0;
                sym.addr = mysym.st_value;
                sym.size = mysym.st_size;
                m_symListVar.push_back (sym);
                m_varTotalSize += sym.size;
                break;
                
            case STT_FUNC:
                strncpy (sym.name, name_buf+idx, sizeof (sym.name)-1);
                sym.name[sizeof (sym.name)-1] = 0;
                sym.addr = mysym.st_value;
                sym.size = mysym.st_size;
                m_symListFunc.push_back (sym);
                m_funcTotalSize += sym.size;
                break;            
            }
        }
    }

    free (name_buf);
    
    Sort (2);
    
    return 1;
}

int CReadElf::ReadSymbol (char *elfFile)
{
    FILE        *fp;
	Elf32_Shdr  sec_hdr;
	int         num_hdrs,i;

    fp = fopen (elfFile, "rb");
    if (!fp)
    {
        CString str;
        str.Format ("%s ELF file open error", elfFile);
        AfxMessageBox (str);
        return 0;
    }

	fread (&m_elfHdr, sizeof(Elf32_Ehdr), 1, fp);
    if (strncmp ((char*)m_elfHdr.e_ident, "\177ELF", 4))
    {
        AfxMessageBox ("Invalid ELF file format !");
        fclose (fp);
        return 0;
    }

    m_bAddrSorted = FALSE;

    m_varTotalSize = m_funcTotalSize = 0;

    m_symListVar.clear ();
    m_symListFunc.clear ();
    
	num_hdrs = m_elfHdr.e_shnum;
	for (i = 0; i < num_hdrs; i++)
	{
		if (!ReadSectionHeader (i, &sec_hdr, fp))
		{
			AfxMessageBox ("ELF: Invalid section format");
            fclose (fp);
			return 0;
		}
		else
		{
			if ((sec_hdr.sh_type == SHT_SYMTAB) || (sec_hdr.sh_type == SHT_DYNSYM))			
			{
				ReadSymbolTable (i, fp, &sec_hdr);				
			}					
		}
	}

    fclose (fp);

    return 1;
}

