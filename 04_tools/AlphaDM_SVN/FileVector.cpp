// FileVector.cpp: implementation of the CFileVector class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "R2D.h"
#include "r2ddlg.h"
#include "FileVector.h"
#include <stdio.h>

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

#define INIT_UNIT_SIZE  (256)               // initial value
#define MAX_ALLOC_SIZE  (600*1024*1024)     // max 600MB

#define MAX_FILE_SIZE   (16I64*1024I64*1024I64*1024I64)  // max 512GB
#define CALC_MAX_LINE() (UINT32)((m_maxFileSize-(UINT64)m_headerSize)/(UINT64)m_unitSize)
#define MAX_LINE        99999999
#define FILE_VER        0x10000001
#define FILE_HEAD_MARK  0xF1F2F3F4
#define SEM_TIMEOUT     2000

extern CR2DDlg *pMainDlg;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

typedef struct
{
    UINT32 headerMark;
    UINT32 version;
    UINT32 unitSize;
    UINT32 startIndex;
}
FILE_HEADER;

CFileVector::CFileVector()
{
	m_unitSize = INIT_UNIT_SIZE;
	m_maxFileSize = MAX_FILE_SIZE;
	m_filename[0] = 0;
	m_size = 0;
    m_fp = INVALID_HANDLE_VALUE;   
    m_hSema = INVALID_HANDLE_VALUE;
    m_bFileMode = FALSE;
    m_allocSize = 0;
    m_pMemBuff = NULL;
    m_bRollOver = FALSE;
    m_startIdx = 0;    
    m_headerSize = sizeof(FILE_HEADER);
    m_maxLine = MAX_LINE;
    m_bTempFile = FALSE;
    m_bAppend = FALSE;
    m_path[0] = 0;
    m_prefix[0] = 0;
}

CFileVector::~CFileVector()
{
    close ();
}

BOOL CFileVector::is_full (void)
{
    return m_bRollOver;
}

void CFileVector::self_duplicate (CFileVector *pVector)
{
    WaitForSingleObject (m_hSema, SEM_TIMEOUT);
    memcpy (pVector, this, sizeof(CFileVector));
    ReleaseSemaphore (m_hSema, 1, NULL);
}

void CFileVector::reset (const char *prefix, UINT32 unitSize)
{
    m_allocSize = 0;
    m_pMemBuff = NULL;
	m_unitSize = INIT_UNIT_SIZE;
	m_filename[0] = 0;
	m_size = 0;
    m_bRollOver = FALSE;
    m_startIdx = 0;
    m_headerSize = sizeof(FILE_HEADER);
    m_fp = INVALID_HANDLE_VALUE;
    m_hSema =  INVALID_HANDLE_VALUE;

    init (prefix, unitSize);
}

void CFileVector::SetFileMode (const char *path, const char *prefix, UINT32 unitSize, BOOL bMode)
{
    m_bFileMode = bMode;
    if (NULL != path)
    {
        strncpy_s(m_path, sizeof(m_path), path, _TRUNCATE);
    }
    else
    {
        if (bMode)
        {
            CString err;
            err.Format (_T("File path not specified at '%s'\n"), _T("CFileVector::SetFileMode"));
            AfxMessageBox ((LPCTSTR)err);
        }
        m_path[0] = 0;
    }
    init (prefix, unitSize);
}

void CFileVector::init (const char *prefix, UINT32 unitSize)
{
    LARGE_INTEGER   pos;
    FILE_HEADER     header;
    DWORD           outSize;

    if (m_hSema == INVALID_HANDLE_VALUE)
    {
        m_hSema = CreateSemaphore (NULL, 1, 1, NULL);
    }

    WaitForSingleObject (m_hSema, SEM_TIMEOUT);
    
    m_bRollOver = FALSE;
    m_startIdx = 0;
    m_size = 0;    
    m_unitSize = (0 < unitSize) ? unitSize : INIT_UNIT_SIZE;
    m_allocSize = 0;
    m_headerSize = sizeof(FILE_HEADER);

    m_maxLine = CALC_MAX_LINE ();
    
    if (!m_bFileMode)
    {
        if (m_pMemBuff)
        {
            free (m_pMemBuff);
            m_pMemBuff = NULL;
        }
        ReleaseSemaphore (m_hSema, 1, NULL);
        return;
    }
    
    if (m_fp != INVALID_HANDLE_VALUE)
    {
        CloseHandle (m_fp);
        m_fp = INVALID_HANDLE_VALUE;
        if (m_bTempFile)
        {
            DeleteFile (m_filename);
            m_bTempFile = FALSE;
        }
    }

    if (NULL != prefix)
    {
        strncpy_s(m_prefix, sizeof(m_prefix), prefix, _TRUNCATE);
    }
    else
    {
        if (0 == strlen(m_prefix))
        {
            strncpy_s(m_prefix, sizeof(m_prefix), "tmp", _TRUNCATE);
        }
    }
    sprintf_s(m_filename, sizeof(m_filename), "%s%s-%u.tmp", m_path, m_prefix, GetTickCount());

    m_fp = CreateFile (m_filename, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL , NULL);
    
    if (m_fp == INVALID_HANDLE_VALUE)
    {
        ReleaseSemaphore (m_hSema, 1, NULL);
        CString err;
        err.Format (_T("File open error at '%s'\n"), _T("CFileVector::init"));
        err.AppendFormat (_T("Filename: %s\n"), m_filename);
        AfxMessageBox ((LPCTSTR)err);
        return;
    }

    m_bTempFile = TRUE;
    m_bAppend = FALSE;

    header.headerMark = FILE_HEAD_MARK;
    header.startIndex = m_startIdx;
    header.unitSize = m_unitSize;
    header.version = FILE_VER;

    pos.QuadPart = 0;
    SetFilePointerEx (m_fp, pos, NULL, FILE_BEGIN);  
    WriteFile (m_fp, &header, sizeof(header), &outSize, 0);

    ReleaseSemaphore (m_hSema, 1, NULL);
}

void CFileVector::clear (void)
{
    init (NULL, m_unitSize);
}

void CFileVector::close (void)
{
    if (m_hSema != INVALID_HANDLE_VALUE)
    {
        WaitForSingleObject (m_hSema, SEM_TIMEOUT);
    }
    
    m_size = 0;
    m_unitSize = INIT_UNIT_SIZE;
    m_allocSize = 0; 
    m_bRollOver = FALSE;
    m_startIdx = 0;  
    m_headerSize = sizeof(FILE_HEADER);
    
    if (!m_bFileMode)
    {
        if (m_pMemBuff)
        {
            free (m_pMemBuff);
            m_pMemBuff = NULL;
        }
    }
    else
    {
        if (m_fp != INVALID_HANDLE_VALUE)
        {
            CloseHandle (m_fp);
            m_fp = INVALID_HANDLE_VALUE;
            if (m_bTempFile)
            {
                DeleteFile (m_filename);
                m_bTempFile = FALSE;
            }
        }
    }

    if (m_hSema != INVALID_HANDLE_VALUE)
    {
        ReleaseSemaphore (m_hSema, 1, NULL);     
        CloseHandle (m_hSema);
        m_hSema = INVALID_HANDLE_VALUE;
    } 
}

#define MIN_SIZE    (512*1024)
void CFileVector::push_back (void *data)
{
    DWORD outSize;

    if (!m_bFileMode)
    {
        WaitForSingleObject (m_hSema, SEM_TIMEOUT);
        if (m_allocSize <= m_size)
        {
            if (m_allocSize == 0)
            {
                m_allocSize = MIN_SIZE;
                m_pMemBuff = (UINT8*)malloc (m_unitSize * m_allocSize);       
            }
            else
            {
                UINT8 *pNewMem = NULL;
                UINT32 allocSize;

                m_allocSize *= 2;
                allocSize = m_allocSize * m_unitSize;
                
                if (allocSize <= MAX_ALLOC_SIZE)

                {
                    pNewMem = (UINT8*)realloc (m_pMemBuff, allocSize);
				}
				else
				{
					//CString str;
					//str.Format("alloc size fail (%d)(%d)", m_allocSize, m_size);
					//AfxMessageBox(str);
				}
                
                if (pNewMem == NULL)
                {
                    if (m_size < MIN_SIZE)
                    {
                        ReleaseSemaphore (m_hSema, 1, NULL);
                        CString err;
                        err.Format (_T("Memory Error at '%s'\n"), _T("CFileVector::push_back"));
                        AfxMessageBox ((LPCTSTR)err);
                        return;
                    }
                    
                    m_allocSize /= 2;
                    memmove (&m_pMemBuff[0],
                             &m_pMemBuff[m_unitSize * MIN_SIZE],                              
                             (m_allocSize - MIN_SIZE) * m_unitSize);
                    m_size -= MIN_SIZE;
                    m_bRollOver = TRUE;
                    m_startIdx++; /* for list update */
                }
                else
                {
                    m_pMemBuff = pNewMem;
                }
            }            
        }   
        memcpy (&m_pMemBuff[m_unitSize * m_size], data, m_unitSize);
        m_size++;
        
        ReleaseSemaphore (m_hSema, 1, NULL);
        return;
    }

    if (m_fp != INVALID_HANDLE_VALUE && (m_bTempFile || m_bAppend))
    {
        LARGE_INTEGER pos;
        pos.QuadPart = 0;

        if (!m_bRollOver && m_size+1 > m_maxLine)
        {
            m_bRollOver = TRUE;
        }

        WaitForSingleObject (m_hSema, SEM_TIMEOUT);
        
        if (m_bRollOver)
        {
            pos.QuadPart = (UINT64)m_startIdx * (UINT64)m_unitSize + (UINT64)m_headerSize;
            SetFilePointerEx (m_fp, pos, NULL, FILE_BEGIN);
            WriteFile (m_fp, data, m_unitSize, &outSize, 0);
            if (outSize == m_unitSize)
            {
                m_startIdx = (m_startIdx + 1) % m_maxLine;
            }
        }
        else
        {
            SetFilePointerEx (m_fp, pos, NULL, FILE_END);
            if (!WriteFile (m_fp, data, m_unitSize, &outSize, 0))
            {
                DWORD error = GetLastError();
                TRACE(_T("WriteFile returns %d\n"), error);
            }
            if (outSize == m_unitSize)
            {
                m_size++;
            }
            else if (0 < outSize)
            {
                /* truncate abnormal written bytes to align by unit */
                pos.QuadPart = 0 - outSize;
                SetFilePointerEx (m_fp, pos, NULL, FILE_END);
                SetEndOfFile (m_fp);
            }
        }
        
        ReleaseSemaphore (m_hSema, 1, NULL);
    }
}

BOOL CFileVector::get (void *data, UINT32 index)
{
    if (NULL == data)
    {
        return FALSE;
    }

    if (!m_bFileMode)
    {
        if (m_size > index)
        {
            WaitForSingleObject (m_hSema, SEM_TIMEOUT);
            memcpy (data, &m_pMemBuff[index*m_unitSize], m_unitSize);
            ReleaseSemaphore (m_hSema, 1, NULL);
            return TRUE;
        }
        else
        {
            memset (data, 0x00, m_unitSize);
        }
        return FALSE;
    }
    
	if (m_fp != INVALID_HANDLE_VALUE)
	{
		if (m_size > index)
		{
            LARGE_INTEGER   pos;
            DWORD           readSize;

            index = (index + m_startIdx) % m_maxLine;
            pos.QuadPart = (UINT64)index * (UINT64)m_unitSize + (UINT64)m_headerSize;

            WaitForSingleObject (m_hSema, SEM_TIMEOUT);
            SetFilePointerEx (m_fp, pos, NULL, FILE_BEGIN);
            ReadFile (m_fp, data, m_unitSize, &readSize, NULL);
            ReleaseSemaphore (m_hSema, 1, NULL);
            
            return TRUE;
		}
		else
		{
			memset (data, 0x00, m_unitSize);
		}
	}
	else
	{
		memset (data, 0x00, m_unitSize);
	}
    return FALSE;
}

UINT32 CFileVector::size (void)
{  
    return m_size;
}

UINT64 CFileVector::get_total_size (void)
{
    return m_unitSize * m_size;
}

BOOL CFileVector::load (char *filename, UINT32 unitSize)
{
    LARGE_INTEGER totalSize;
    int     i;
    UINT32  allocSize;     
    UINT32  startOffset;
    UINT32  size;    
    FILE    *fp = fopen (filename, "rb");
    FILE_HEADER header;
    
    if (!fp)
    {
        CString str;
        str.Format (_T("File open error at '%s'\n"), _T("CFileVector::load"));
        str.AppendFormat (_T("Filename: %s\n"), filename);
        AfxMessageBox ((LPCTSTR)str);
        return FALSE;
    }

    fread (&header, 1, sizeof(FILE_HEADER), fp);
    fclose (fp);    
    
    if (header.headerMark == FILE_HEAD_MARK)
    {
        if (header.version != FILE_VER)
        {
            CString str;
            str.Format (_T("File format Version (%08X! = %08X) is not matched !!"), header.version, FILE_VER);
            AfxMessageBox ((LPCTSTR)str);
            return FALSE;
        }
        startOffset = sizeof (FILE_HEADER);
        
        if (unitSize != header.unitSize)
        {
            CString str;
            str.Format (_T("Mismatch Unit Size %d != %d"), unitSize, header.unitSize);
            AfxMessageBox ((LPCTSTR)str);
            return FALSE;
        }
        m_startIdx = header.startIndex;
        m_headerSize = startOffset;
        if (m_startIdx)
        {
            m_bRollOver = TRUE;
        }
    }        
    else
    {
        startOffset = 0;
        m_startIdx = 0;
        m_bRollOver = FALSE;
        m_headerSize = 0;
    }

    if (m_hSema == INVALID_HANDLE_VALUE)
    {
        m_hSema = CreateSemaphore (NULL, 1, 1, NULL);
    }

    m_unitSize = (0 < unitSize) ? unitSize : INIT_UNIT_SIZE;
    m_maxLine = CALC_MAX_LINE ();
    
    if (!m_bFileMode)
    {
        fp = fopen (filename, "rb");
        
        if (!fp)
        {
            CString str;
            str.Format (_T("File open error at '%s'\n"), _T("CFileVector::load"));
            str.AppendFormat (_T("Filename: %s\n"), filename);
            AfxMessageBox ((LPCTSTR)str);
            return FALSE;
        }
        fseek (fp, 0, SEEK_END);
        size = ftell (fp) - startOffset;

        if (size <= MAX_ALLOC_SIZE)
        {
            if (m_pMemBuff)
            {
                free (m_pMemBuff);
            }

            /* find 2^N size */
            for (i = 31; i >= 0; i--)
            {
                if (size & (1<<i))
                {
                    break;
                }
            }       
            
            if (i < 31) i++;
            allocSize = 1<<i;

            if (allocSize < MIN_SIZE * m_unitSize)
            {
                allocSize = MIN_SIZE * m_unitSize;
            }

            m_pMemBuff = (UINT8*)malloc (allocSize);
            
            if (m_pMemBuff)
            {
                fseek (fp, startOffset, SEEK_SET);
                fread (m_pMemBuff, 1, size, fp);
                m_size = size / m_unitSize;
                m_allocSize = m_size;
            }
            else
            {
                m_allocSize = 0;
                CString str;
                str.Format (_T("Memory allocation failed at '%s'\n"), _T("CFileVector::load"));
                AfxMessageBox ((LPCTSTR)str);
            }
        }
        else
        {
            AfxMessageBox (_T("Too large file size.. Please retry with checking high capacity file mode "));
        }
        fclose (fp);
        return TRUE;
    }    

    if (m_fp != INVALID_HANDLE_VALUE)
    {
        CloseHandle (m_fp);
        m_fp = INVALID_HANDLE_VALUE;
        if (m_bTempFile)
        {
            DeleteFile (m_filename);
            m_bTempFile = FALSE;
        }
        m_size = 0;
    }

    strncpy (m_filename, filename, sizeof(m_filename)-1); 

    m_fp = CreateFile (m_filename, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
	
    if (m_fp == INVALID_HANDLE_VALUE)
    {
        CString str;
        str.Format (_T("File open error at '%s'\n"), _T("CFileVector::load"));
        str.AppendFormat (_T("Filename: %s\n"), m_filename);
        AfxMessageBox ((LPCTSTR)str);
        init (NULL, unitSize);
        return FALSE;
    }

    if (!GetFileSizeEx (m_fp, &totalSize))
    {
        CloseHandle (m_fp);
        m_fp = INVALID_HANDLE_VALUE;
        m_size = 0;
        init (NULL, unitSize);
        return FALSE;
    }
    m_size = (UINT32)((totalSize.QuadPart-(UINT64)startOffset) / (UINT64)m_unitSize);
    
    if (m_size > m_maxLine)
    {
        m_size = m_maxLine;
    }
    return TRUE;
}

UINT SaveThread (LPVOID lparam)
{
    CFileVector     *pDlg = (CFileVector*)lparam;  
    HANDLE          saveFp;
    LARGE_INTEGER   totalSize;
    UINT64          orgTotalSize;
    DWORD           outSize, wrSize;
    UINT32          prePer = 0, curPer;
    UINT8           *tempSaveBuff = (UINT8*)malloc (65536);
    BOOL            bPortOpen = pMainDlg->m_comm.m_hComm != INVALID_HANDLE_VALUE;
    LARGE_INTEGER   pos;
    FILE_HEADER     header;

    if (!tempSaveBuff)
    {
        CString err;
        err.Format (_T("Memory allocation failed at '%s'\n"), _T("SaveThread"));
        AfxMessageBox ((LPCTSTR)err);
        return 0;
    }
    
    saveFp = CreateFile (pDlg->m_saveFileName, GENERIC_WRITE,0, NULL, CREATE_ALWAYS, 0, NULL);
    if (saveFp == INVALID_HANDLE_VALUE)
    {
        CString err;
        err.Format (_T("File create failed at '%s'\n"), _T("SaveThread"));
        err.AppendFormat (_T("Filename: %s\n"), pDlg->m_saveFileName);
        AfxMessageBox (err);
        free (tempSaveBuff);
        return 0;
    }

    GetFileSizeEx (pDlg->m_fp, &totalSize);
    totalSize.QuadPart -= pDlg->m_headerSize;
    orgTotalSize = totalSize.QuadPart;
    
    WaitForSingleObject (pMainDlg->m_hSaveSema, SEM_TIMEOUT);
    if (bPortOpen)
    {
        pMainDlg->m_comm.StopMonitoring ();        
    }
    
    pMainDlg->m_dlgProgress.ShowWindow (SW_SHOW);

    header.headerMark = FILE_HEAD_MARK;
    header.startIndex = pDlg->m_bFileMode ? pDlg->m_startIdx : 0;
    header.unitSize = pDlg->m_unitSize;
    header.version = FILE_VER;

    pos.QuadPart = pDlg->m_headerSize;
    SetFilePointerEx (pDlg->m_fp, pos, NULL, FILE_BEGIN);
    WriteFile (saveFp, &header, sizeof(header), &outSize, 0);
    
    while (totalSize.QuadPart)
    {
        if (totalSize.QuadPart < 65536)
        {
            wrSize = (DWORD)(totalSize.QuadPart); // warning C4244: '=': conversion from 'LONGLONG' to 'DWORD', possible loss of data
        }
        else
        {
            wrSize = 65536;
        }
        
        ReadFile (pDlg->m_fp, tempSaveBuff, wrSize, &outSize, NULL);       
        WriteFile (saveFp, tempSaveBuff, wrSize, &outSize, 0);
        
        totalSize.QuadPart -= wrSize;
        curPer = (UINT32)((orgTotalSize - totalSize.QuadPart) * 100 / orgTotalSize); // warning C4244: '=': conversion from 'UINT64' to 'UINT32', possible loss of data
        
        if (curPer != prePer)
        {
            pMainDlg->m_dlgProgress.m_progress.SetPos (curPer);
            prePer = curPer;
        }
    }
    pMainDlg->m_dlgProgress.ShowWindow (SW_HIDE);

    if (bPortOpen)
    {
        pMainDlg->m_comm.StartMonitoring (OM_DM, pMainDlg->m_comMode);        
    }
    
    ReleaseSemaphore (pMainDlg->m_hSaveSema, 1, NULL);

    CloseHandle (saveFp);
    free (tempSaveBuff);

    return 0;
    
}
    
void CFileVector::save (char *pNewFileName)
{
    if (!m_bFileMode)
    {
        FILE *fp = fopen (pNewFileName, "wb");
        FILE_HEADER header;
        
        if (!fp)
        {
            CString err;
            err.Format (_T("File create error at '%s'\n"), _T("CFileVector::save"));
            err.AppendFormat (_T("Filename: %s\n"), pNewFileName);
            AfxMessageBox ((LPCTSTR)err);
            return;
        }

        WaitForSingleObject (m_hSema, SEM_TIMEOUT);
        header.headerMark = FILE_HEAD_MARK;
        header.startIndex = 0;
        header.unitSize = m_unitSize;
        header.version = FILE_VER;
        fwrite (&header, 1, sizeof(header), fp);
        fwrite (m_pMemBuff, m_unitSize, m_size, fp);
        ReleaseSemaphore (m_hSema, 1, NULL);

        fclose (fp);
        return;
    }
    
    if (m_fp != INVALID_HANDLE_VALUE && m_size && pNewFileName)
    {
        strcpy (m_saveFileName, pNewFileName);
        pMainDlg->m_dlgProgress.m_progress.SetRange (0, 100);
        pMainDlg->m_dlgProgress.m_progress.SetPos (0);
        
        AfxBeginThread (SaveThread, this, THREAD_PRIORITY_NORMAL);
    }
}

void CFileVector::save_and_clear (const char *pNewFileName)
{
    if (NULL == pNewFileName || 0 == strlen (pNewFileName))
    {
        return;
    }

    if (!m_bFileMode)
    {
        save ((char *)pNewFileName);
        clear ();
    }

    if (0 == strcmp(m_filename, pNewFileName))
    {
        AfxMessageBox (_T("Same filename !"));
        return;
    }

    if (m_fp != INVALID_HANDLE_VALUE)
    {
        BOOL bTempFile = m_bTempFile;
        CString strExistingFileName = m_filename;

        WaitForSingleObject (m_hSema, SEM_TIMEOUT);
        CloseHandle (m_fp);
        m_fp = INVALID_HANDLE_VALUE;
        ReleaseSemaphore (m_hSema, 1, NULL);
        clear ();

        if (PathFileExists(pNewFileName))
        {
            if (!DeleteFile (pNewFileName))
            {
                AfxMessageBox (_T("Cannot overwrite !"));
                return;
            }
        }

        if (bTempFile)
        {
            if (!MoveFile ((LPCTSTR)strExistingFileName, pNewFileName))
            {
                AfxMessageBox (_T("MoveFile error !"));
                return;
            }
        }
        else
        {
            if (!CopyFile ((LPCTSTR)strExistingFileName, pNewFileName, TRUE))
            {
                AfxMessageBox (_T("CopyFile error !"));
                return;
            }
        }
    }
}

void CFileVector::save_option (char *pNewFileName, UINT32 lineFrom, UINT32 lineTo, UINT32 fileSize)
{
    if (!m_bFileMode)
    {
        FILE *fp = fopen (pNewFileName, "wb");
        FILE_HEADER header;
        
        if (!fp)
        {
            CString err;
            err.Format (_T("File create error at '%s'\n"), _T("CFileVector::save_option"));
            err.AppendFormat (_T("Filename: %s\n"), pNewFileName);
            AfxMessageBox ((LPCTSTR)err);
            return;
        }

        header.headerMark = FILE_HEAD_MARK;
        header.startIndex = 0;
        header.unitSize = m_unitSize;
        header.version = FILE_VER;
        fwrite (&header, 1, sizeof(header), fp);

        if (lineTo)
        {
            fwrite (&m_pMemBuff[lineFrom * m_unitSize], m_unitSize, lineTo-lineFrom+1, fp);    
        }
        else if (fileSize)
        {
            UINT32 curTotalSize = m_unitSize * m_size;
            UINT32 maxIdx;
            
            if (curTotalSize < fileSize)
            {
                fileSize = curTotalSize;
            }
            maxIdx = m_size - fileSize / m_unitSize;

            fwrite (&m_pMemBuff[maxIdx * m_unitSize], m_unitSize, m_size-maxIdx, fp);    
        }
        
        fclose (fp);
        return;
    }
    
    if (m_fp != INVALID_HANDLE_VALUE && m_size && pNewFileName)
    {
        strcpy (m_saveFileName, pNewFileName);

        HANDLE          saveFp;
        DWORD           outSize;
        BOOL            bPortOpen = pMainDlg->m_comm.m_hComm != INVALID_HANDLE_VALUE;
        FILE_HEADER     header;
        UINT8           data[256];
        
        saveFp = CreateFile (m_saveFileName, GENERIC_WRITE,0, NULL, CREATE_ALWAYS, 0, NULL);
        if (saveFp == INVALID_HANDLE_VALUE)
        {
            CString err;
            err.Format (_T("File create failed at '%s'\n"), _T("CFileVecotr::save_option"));
            err.AppendFormat (_T("Filename: %s\n"), m_saveFileName);
            AfxMessageBox ((LPCTSTR)err);
            return;
        }
        
        WaitForSingleObject (pMainDlg->m_hSaveSema, SEM_TIMEOUT);
        if (bPortOpen)
        {
            pMainDlg->m_comm.StopMonitoring ();        
        }
        
        header.headerMark = FILE_HEAD_MARK;
        header.startIndex = 0;
        header.unitSize = m_unitSize;
        header.version = FILE_VER;

        WriteFile (saveFp, &header, sizeof(header), &outSize, 0);

        if (lineTo)
        {
            UINT32 i;
            
            for (i = lineFrom; i <= lineTo; i++)
            {
                get (data, i);
                WriteFile (saveFp, data, m_unitSize, &outSize, 0);
            }
        }
        else if (fileSize)
        {
            UINT32 curTotalSize = m_unitSize * m_size;
            UINT32 maxIdx;
            UINT32 i;
            
            if (curTotalSize < fileSize)
            {
                fileSize = curTotalSize;
            }
            maxIdx = m_size - fileSize / m_unitSize;
                       
            for (i = maxIdx; i < m_size; i++)
            {
                get (data, i);
                WriteFile (saveFp, data, m_unitSize, &outSize, 0);
            }
        }        

        if (bPortOpen)
        {
            pMainDlg->m_comm.StartMonitoring (OM_DM, pMainDlg->m_comMode);        
        }
        
        ReleaseSemaphore (pMainDlg->m_hSaveSema, 1, NULL);

        CloseHandle (saveFp);
    }
}
