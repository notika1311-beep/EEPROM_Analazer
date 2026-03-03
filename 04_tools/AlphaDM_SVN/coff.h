#ifndef _SYS_COFF_H
#define	_SYS_COFF_H

#ifdef	__cplusplus
extern "C" {
#endif

#pragma pack(push, 1)

/* File header */
typedef struct filehdr {
    UINT16  f_magic;    // magic number
    UINT16  f_nscns;    // number of sections
    UINT32  f_timdat;   // time and date stamp
    UINT32  f_symptr;   // file pointer to symbol table
    UINT32  f_nsyms;    // number of symbols
    UINT16  f_opthdr;   // size of optional header
    UINT16  f_flags;    // flags
} COFF_HEADER;

/* Flags */
#define F_RELFLG    0x0001  // relocation information stripped from the file
#define F_EXEC      0x0002  // file is executable (no unresolved)
#define F_LNNO      0x0004  // line numbers stripped from the file
#define F_LSYMS     0x0008  // local symbols stripped from the file

/* Section header */
typedef struct scnhdr {
    char    s_name[8];  // section name
    INT32   s_paddr;    // physical address
    INT32   s_vaddr;    // virtual address
    INT32   s_size;     // section size
    INT32   s_scnptr;   // file pointer to raw data
    INT32   s_relptr;   // file pointer to relocation
    INT32   s_lnnoptr;  // file pointer to gp histogram
    UINT16  s_nreloc;   // number of relocation entries
    UINT16  s_nlnno;    // number of gp histogram entries
    INT32   s_flags;    // flags
} SECT_HEADER;

/* Flags */
#define STYP_REG    0x00000000  // regular section (allocated, relocated, loaded)
#define STYP_DSECT  0x00000001  // dummy section (not allocated, relocated, not loaded)
#define STYP_NOLOAD 0x00000002  // noload section (allocated, relocated, not loaded)
#define STYP_GROUP  0x00000004  // grouped section (formed from input sections)
#define STYP_PAD    0x00000008  // padding section (not allocated, not relocated, loaded)
#define STYP_COPY   0x00000010  // copy section (not allocated, not relocated, loaded)
#define STYP_TEXT   0x00000020  // section contains executable text
#define STYP_DATA   0x00000040  // section contains initialized data
#define STYP_BSS    0x00000080  // section contains only uninitialized data
#define STYP_INFO   0x00000200  // comment section (not allocated, not relocated, not loaded)
#define STYP_OVER   0x00000400  // overlay section (not allocated, relocated, not loaded)
#define STYP_LIB    0x00000800  // .lib section (treated like STYP_INFO)

/* Relocation information */
typedef struct reloc {
    INT32   r_vaddr;    // reference address
    INT32   r_symndx;   // symbol index
    UINT16  r_type;     // type of relocation
} RELOC_INFO;

/* Line number */
typedef struct lineno {
    union {
        INT32   l_symndx;   // symbol index
        INT32   l_paddr;    // physical address
    }       l_addr;
    UINT16  l_lnno;     // line number
} LINE_NUM;

/* Symbol name */
typedef struct symname {
    union {
        char    name[8];
        struct {
            UINT32  zeroes;
            UINT32  offset;
        }       s;
    }       u;
} SYMBOL_NAME;

/* Symbol entry */
typedef struct syment {
    SYMBOL_NAME n_name;     // symbol name
    INT32       n_value;    // value of symbol
    INT16       n_scnum;    // section number
    UINT16      n_type;     // symbol type
    INT8        n_sclass;   // storage class
    INT8        n_numaux;   // auxiliary count
} SYMBOL_ENTRY;

/* Section number */
#define N_DEBUG     (-2)    // a debugging symbol
#define N_ABS       (-1)    // an absolute symbol
#define N_UNDEF     (0)     // an undefined external symbol

/* Symbol type */
#define S_NULL      0x0000  // no symbol
#define S_VOID      0x0001  // void function argument
#define S_CHAR      0x0002  // character
#define S_SHORT     0x0003  // short integer
#define S_INT       0x0004  // integer
#define S_LONG      0x0005  // long integer
#define S_FLOAT     0x0006  // floating point
#define S_DOUBLE    0x0007  // double precision float
#define S_STRUCT    0x0008  // structure
#define S_UNION     0x0009  // union
#define S_ENUM      0x000A  // enumeration
#define S_MOE       0x000B  // member of enumeration
#define S_UCHAR     0x000C  // unsigned character
#define S_USHORT    0x000D  // unsigned short
#define S_UINT      0x000E  // unsigned integer
#define S_ULONG     0x000F  // unsigned long

#define DT_NON      0x0000  // no derived type
#define DT_PTR      0x0010  // pointer to T
#define DT_FCN      0x0020  // function returing T
#define DT_ARY      0x0030  // array of T

/* Storage class */
#define C_EFCN      (-1)    // physical end of a function
#define C_NULL      0       // no entry
#define C_AUTO      1       // automatic variable
#define C_EXT       2       // external (public) symbol
#define C_STAT      3       // static (private) symbol
#define C_REG       4       // register variable
#define C_EXTDEF    5       // external definition
#define C_LABEL     6       // label
#define C_ULABEL    7       // undefined label
#define C_MOS       8       // member of structure
#define C_ARG       9       // function argument
#define C_STRTAG    10      // structure tag
#define C_MOU       11      // member of union
#define C_UNTAG     12      // union tag
#define C_TPDEF     13      // type definition
#define C_USTATIC   14      // undefined static
#define C_ENTAG     15      // enumeration tag
#define C_MOE       16      // member of enumeration
#define C_REGPARM   17      // register parameter
#define C_FIELD     18      // bit field
#define C_SECT      19      // section information
#define C_FCNS      98      // func_start
#define C_FCNE      99      // func_end
#define C_BLOCK     100     // begining or end of block (.bb, .eb)
#define C_FCN       101     // begining or end of function (.bf, .ef)
#define C_EOS       102     // end of structure (.eos)
#define C_FILE      103     // file name (.file)
#define C_LINE      104     // line number
#define C_ALIAS     105     // duplicate tag
#define C_HIDDEN    106     // like static
#define C_SHADOW    107     // shadow symbol
#define C_WEAKEXT   108     // like C_EXT

/* Auxiliary entry */
typedef union auxent {
    struct {
        INT32   x_tagndx;       // tag index
        union {
            struct {
                UINT16  x_lnno;         // line number
                UINT16  x_size;         // size of structure, union, enumeration, and array
            }       x_lnsz;
            INT32   x_fsize;        // size of function
        }       x_misc;
        union {
            struct {
                INT32   x_lnnoptr;      // file pointer to line number
                INT32   x_endndx;       // index of next entry
            }       x_fcn;
            struct {
                UINT16  x_dimen[4];     // dimension
            }       x_ary;
        }       x_fcnary;
        UINT16  x_tvndx;        // index of function's address
    }       x_sym;          // tag names, end of structures, functions, arrays, 
                            // beginning/end of blocks, beginning/end of functions
    struct {
        char    x_fname[14];
    }       x_file;         // file names
    struct {
        INT32   x_scnlen;       // section length
        UINT16  x_nreloc;       // number of relocation entries
        UINT16  x_nlinno;       // number of line numbers
    }       x_scn;          // sections
    struct {
        INT32   x_tvfill;
        UINT16  x_tvlen;
        UINT16  x_tvran[2];
    }       x_tv;
} AUX_ENTRY;

#pragma pack(pop)

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_COFF_H */
