// FileVector.h: interface for the CFileVector class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_FILEVECTOR_H__A06EBD26_2138_4D77_97E5_4417B796581F__INCLUDED_)
#define AFX_FILEVECTOR_H__A06EBD26_2138_4D77_97E5_4417B796581F__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

class CFileVector  
{
public:
	CFileVector();
	virtual ~CFileVector();

	HANDLE	m_fp;
	UINT32	m_unitSize;
	UINT64  m_maxFileSize;
	char	m_filename[256];
    char    m_saveFileName[256];
	UINT32	m_size;
    HANDLE  m_hSema;
    BOOL    m_bFileMode;
    UINT8   *m_pMemBuff;
    UINT32  m_allocSize;
    BOOL    m_bRollOver;
    UINT32  m_startIdx;
    UINT32  m_headerSize;
    UINT32  m_maxLine;
    BOOL    m_bTempFile;
    BOOL    m_bAppend;
    char    m_path[256];
    char    m_prefix[16];

    BOOL    is_full (void);
    void    self_duplicate (CFileVector *pVector);
    void    reset (const char *prefix, UINT32 unitSize);
    void    SetFileMode (const char *path, const char *prefix, UINT32 unitSize, BOOL bMode);
    void    init (const char *prefix, UINT32 unitSize);
    void    close (void);
    void    clear (void);
    void    push_back (void *data);
    BOOL    get (void *data, UINT32 index);
    UINT32  size (void);
    UINT64  get_total_size (void);
    BOOL    load (char *filename, UINT32 unitSize);
    void    save (char *pNewFileName);
    void    save_and_clear (const char *pNewFileName);
    void    save_option (char *pNewFileName, UINT32 lineFrom, UINT32 lineTo, UINT32 fileSize);
};

#endif // !defined(AFX_FILEVECTOR_H__A06EBD26_2138_4D77_97E5_4417B796581F__INCLUDED_)
