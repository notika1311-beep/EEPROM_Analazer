// PsLogFile.cpp: SQLite wrapper for PS Logs
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "R2D.h"
#include "r2ddlg.h"
#include "PsLogFile.h"
#include <stdio.h>

#if defined(PSASN1) //ASN.1 For PS
#include "./PS/sqlite3.h"
#include "./PS/dec_util.h"
#include "./PS/pslogapi.h"
#include "./PS/mac_lte_pcap.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

#define SEM_TIMEOUT     2000

extern CR2DDlg *pMainDlg;

//////////////////////////////////////////////////////////////////////

// callback for sqlite API
static int cb_strtoul(void *data, int argc, char **argv, char **col)
{
    UINT32 *num = (UINT32 *)data;
    if (NULL != num && 1 == argc && NULL != argv)
    {
        *num = strtoul(*argv, NULL, 10);
        return 0;
    }
    return -1;
}

//////////////////////////////////////////////////////////////////////

IMPLEMENT_DYNCREATE(CPsLogFile, CWinThread)

BEGIN_MESSAGE_MAP(CPsLogFile, CWinThread)
    ON_THREAD_MESSAGE(PSLOG_ADD_TAIL, OnAddTail)
    ON_THREAD_MESSAGE(PSLOG_DELETE_UNTIL, OnDeleteUntil)
    ON_THREAD_MESSAGE(PSLOG_DELETE_ALL, OnDeleteAll)
    ON_THREAD_MESSAGE(PSLOG_GET_DATA, OnGetData)
    ON_THREAD_MESSAGE(PSLOG_SAVE_FILE, OnSaveFile)
    ON_THREAD_MESSAGE(PSLOG_SAVE_PCAP, OnSavePcap)
    ON_THREAD_MESSAGE(PSLOG_SAVE_PART, OnSavePart)
    ON_THREAD_MESSAGE(PSLOG_SAVE_IP, OnSaveIp)
END_MESSAGE_MAP()

BOOL CPsLogFile::InitInstance()
{
    m_bFileMode = FALSE;
    m_bTempFile = FALSE;
    m_bAppend = FALSE;
    m_hDb = NULL;
    m_hSema = CreateSemaphore(NULL, 1, 1, NULL);
    return TRUE;
}

int CPsLogFile::ExitInstance()
{
    ClearInstance();
    if (NULL != m_hSema)
    {
        CloseHandle(m_hSema);
        m_hSema = NULL;
    }
    return CWinThread::ExitInstance();
}

void CPsLogFile::ClearLogs()
{
    if (0 < m_plPsLog.GetSize())
    {
        WaitForSingleObject(m_hSema, SEM_TIMEOUT);
        PSLOG_DATA_TYPE *pLog;
        for (POSITION pos = m_plPsLog.GetHeadPosition(); NULL != pos; )
        {
            pLog = (PSLOG_DATA_TYPE *)m_plPsLog.GetNext(pos);
            if (NULL != pLog)
            {
                if (NULL != pLog->data)
                {
                    delete pLog->data;
                }
                delete pLog;
            }
        }
        m_plPsLog.RemoveAll();
        ReleaseSemaphore(m_hSema, 1, NULL);
    }
}

void CPsLogFile::ClearFile()
{
    if (NULL != m_hDb)
    {
        WaitForSingleObject(m_hSema, SEM_TIMEOUT);
        if (SQLITE_OK != sqlite3_close((sqlite3 *)m_hDb))
        {
            CString errMsg;
            errMsg.Format(_T("sqlite3_close error at '%s'\n"), _T("CPsLogFile::ClearFile"));
            errMsg.AppendFormat(_T("Error: %s\n"), sqlite3_errmsg((sqlite3 *)m_hDb));
            AfxMessageBox((LPCTSTR)errMsg);
        }
        m_hDb = NULL;
        if (m_bTempFile)
        {
            DeleteFile((LPCTSTR)m_filename);
        }
        m_bTempFile = FALSE;
        ReleaseSemaphore(m_hSema, 1, NULL);
    }
}

void CPsLogFile::ClearInstance()
{
    ClearLogs();
    Sleep(10);
    ClearFile();
    Sleep(10);
}

void CPsLogFile::SetFileMode(const char *path, const char *prefix, BOOL bMode)
{
    int ret;
    ClearInstance();
    WaitForSingleObject(m_hSema, SEM_TIMEOUT);
    m_bFileMode = bMode;
    if (!m_bFileMode)
    {
        ReleaseSemaphore(m_hSema, 1, NULL);
        return;
    }
    m_bTempFile = FALSE;
    if (NULL != path)
    {
        m_path = path;
    }
    else
    {
        CString errMsg;
        errMsg.Format(_T("File path not specified at '%s'\n"), _T("CPsLogFile::SetFileMode"));
        AfxMessageBox((LPCTSTR)errMsg);
    }
    if (NULL != prefix)
    {
        m_prefix = prefix;
    }
    else
    {
        if (m_prefix.IsEmpty())
        {
            m_prefix = _T("tmp");
        }
    }
    if (_T(":memory:") != m_path)
    {
        m_filename.Format(_T("%s%s-%u.tmp"), m_path, m_prefix, GetTickCount());
    }
    else
    {
        m_filename = m_path;
    }
    CStringW wFilename = m_filename;
    ret = sqlite3_open16((LPCWSTR)wFilename, (sqlite3 **)&m_hDb);
    if (SQLITE_OK != ret)
    {
        ReleaseSemaphore(m_hSema, 1, NULL);
        CString errMsg;
        errMsg.Format(_T("sqlite3_open error at '%s'\n"), _T("CPsLogFile::SetFileMode"));
        errMsg.AppendFormat(_T("Filename: %s\n"), (LPCTSTR)m_filename);
        errMsg.AppendFormat(_T("Error: %s\n"), sqlite3_errstr(ret));
        AfxMessageBox((LPCTSTR)errMsg);
        return;
    }
    const char *sql_create_cmd = "DROP TABLE IF EXISTS RTSSLog;"
            "CREATE TABLE RTSSLog (AllBuf BLOB);";
    if (SQLITE_OK != sqlite3_exec((sqlite3 *)m_hDb, sql_create_cmd, NULL, NULL, NULL))
    {
        sqlite3_close((sqlite3 *)m_hDb);
        m_hDb = NULL;
        ReleaseSemaphore(m_hSema, 1, NULL);
        CString errMsg;
        errMsg.Format(_T("sqlite create table error at '%s'\n"), _T("CPsLogFile::SetFileMode"));
        errMsg.AppendFormat(_T("Error: %s\n"), sqlite3_errmsg((sqlite3 *)m_hDb));
        AfxMessageBox((LPCTSTR)errMsg);
        return;
    }
    m_bTempFile = TRUE;
    ReleaseSemaphore(m_hSema, 1, NULL);
}

void CPsLogFile::SetAppendMode(BOOL bAppend)
{
    if (m_bFileMode)
    {
        m_bAppend = bAppend;
    }
}

BOOL CPsLogFile::ConvFile(void *hDb, const char *convfile)
{
    if (NULL == hDb || NULL == convfile)
    {
        return FALSE;
    }

    CPsLogVector *pVec = new CPsLogVector();
    if (NULL == pVec)
    {
        TRACE(_T("malloc error at '%s'\n"), _T("CPsLogFile::ConvFile"));
        return FALSE;
    }

    if (NULL != pMainDlg)
    {
        pVec->SetFileMode(pMainDlg->m_appPath, "psp", sizeof(PSP_MSG_INFO), TRUE);
    }
    else
    {
        char tempPath[256];
        if (0 == GetTempPath(sizeof(tempPath), tempPath))
        {
            tempPath[0] = '\0';
        }
        pVec->SetFileMode((const char *)tempPath, "psp", sizeof(PSP_MSG_INFO), TRUE);
    }

    sqlite3 *pDb = (sqlite3 *)hDb;
    sqlite3_stmt *stmt;
    int ret;

    const char *sql_select_cmd = "SELECT rowid, AllBuf FROM RTSSLog";
    ret = sqlite3_prepare_v2(pDb, sql_select_cmd, -1, &stmt, 0);
    if (SQLITE_OK != ret)
    {
        TRACE(_T("sqlite3_prepare error (%d) at '%s'\n"), ret, _T("CPsLogFile::ConvFile"));
        pVec->close();
        delete pVec;
        return FALSE;
    }

    UINT32 rowid;
    UINT32 dataSize;
    UINT8 *data;
    UINT8 rawType;
    UINT32 logIdx;
    UINT32 logTime;
    PSP_MSG_INFO psp;

    do {
        if (SQLITE_ROW != sqlite3_step(stmt))
            break; // no more record

        rowid = sqlite3_column_int(stmt, 0);
        dataSize = sqlite3_column_bytes(stmt, 1);

        if (PSLOG_MAX_SIZE < dataSize)
            dataSize = PSLOG_MAX_SIZE;
        if (0 == dataSize)
            break; // null data

        data = (UINT8 *)sqlite3_column_blob(stmt, 1);
        if (NULL == data)
            break;

        if (dataSize <= FRAME_HEADER_LEN + COM_HEADER_LEN)
        {
            memset(psp.str, 0, sizeof(psp.str));
            sprintf_s(psp.str, sizeof(psp.str), "%08X %c:too short (%u)", rowid, PSLOG_TYPE_ERROR, dataSize);
            psp.time = 0;
            memset(psp.hdr, 0, sizeof(psp.hdr));
            memcpy_s(psp.hdr, sizeof(psp.hdr), data, dataSize);
            memcpy_s(psp.ftr, sizeof(psp.ftr), &data[dataSize - sizeof(psp.ftr)], sizeof(psp.ftr));
            if (strlen(psp.str) < sizeof(psp.str))
            {
                memset(&psp.str[strlen(psp.str)], 0, sizeof(psp.str) - strlen(psp.str));
            }
            else
            {
                psp.str[sizeof(psp.str) - 1] = '\0';
            }
            pVec->push_back(&psp);
            continue;
        }

        if (FRAME_DELIMITER != dec_ulong_value(data))
        {
            memset(psp.str, 0, sizeof(psp.str));
            sprintf_s(psp.str, sizeof(psp.str), "%08X %c:wrong delimiter (%08X)", rowid, PSLOG_TYPE_ERROR, dec_ulong_value(data));
            psp.time = 0;
            memcpy_s(psp.hdr, sizeof(psp.hdr), &data[4], (sizeof(psp.hdr) <= dataSize - 4) ? sizeof(psp.hdr) : dataSize - 4);
            memcpy_s(psp.ftr, sizeof(psp.ftr), &data[dataSize - sizeof(psp.ftr)], sizeof(psp.ftr));
            if (strlen(psp.str) < sizeof(psp.str))
            {
                memset(&psp.str[strlen(psp.str)], 0, sizeof(psp.str) - strlen(psp.str));
            }
            else
            {
                psp.str[sizeof(psp.str) - 1] = '\0';
            }
            pVec->push_back(&psp);
            continue;
        }

        rawType = data[FRAME_HEADER_LEN + 2];
        logTime = dec_ulong_value(&data[FRAME_HEADER_LEN + 3]);
        logIdx = dec_ulong_value(&data[FRAME_HEADER_LEN + 7]);

        if (!pslogtitle(dataSize, data, rawType, logIdx, logTime, psp.str, sizeof(psp.str)))
        {
            if (0 == strlen(psp.str))
            {
                sprintf_s(psp.str, sizeof(psp.str), "%08X %c:title error", rowid, PSLOG_TYPE_ERROR);
            }
            psp.time = logTime;
            memcpy_s(psp.hdr, sizeof(psp.hdr), &data[4], (sizeof(psp.hdr) <= dataSize - 4) ? sizeof(psp.hdr) : dataSize - 4);
            memcpy_s(psp.ftr, sizeof(psp.ftr), &data[dataSize - sizeof(psp.ftr)], sizeof(psp.ftr));
            if (strlen(psp.str) < sizeof(psp.str))
            {
                memset(&psp.str[strlen(psp.str)], 0, sizeof(psp.str) - strlen(psp.str));
            }
            else
            {
                psp.str[sizeof(psp.str) - 1] = '\0';
            }
            pVec->push_back(&psp);
            continue;
        }

        psp.time = logTime;
        memcpy_s(psp.hdr, sizeof(psp.hdr), &data[4], (sizeof(psp.hdr) <= dataSize - 4) ? sizeof(psp.hdr) : dataSize - 4);
        memcpy_s(psp.ftr, sizeof(psp.ftr), &data[dataSize - sizeof(psp.ftr)], sizeof(psp.ftr));
        if (strlen(psp.str) < sizeof(psp.str))
        {
            memset(&psp.str[strlen(psp.str)], 0, sizeof(psp.str) - strlen(psp.str));
        }
        else
        {
            psp.str[sizeof(psp.str) - 1] = '\0';
        }

        pVec->push_back(&psp);
    } while (1);

    ret = sqlite3_finalize(stmt);
    if (SQLITE_OK != ret)
    {
        TRACE(_T("sqlite3_finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::ConvFile"));
        pVec->close();
        delete pVec;
        return FALSE;
    }

    if (0 < pVec->size())
    {
        pVec->save_option((char *)convfile, 0, pVec->size() - 1, 0);
    }
    pVec->close();
    delete pVec;
    return TRUE;
}

void CPsLogFile::LoadFile(const char *filename, const char *convfile)
{
    int ret;
    if (NULL == filename)
    {
        return;
    }
    ClearInstance();
    WaitForSingleObject(m_hSema, SEM_TIMEOUT);
    m_bFileMode = TRUE;
    m_bTempFile = FALSE;
    m_filename = filename;
    CStringW wFilename = m_filename;
    ret = sqlite3_open16((LPCWSTR)wFilename, (sqlite3 **)&m_hDb);
    if (SQLITE_OK != ret)
    {
        ReleaseSemaphore(m_hSema, 1, NULL);
        CString errMsg;
        errMsg.Format(_T("sqlite3_open error at '%s'\n"), _T("CPsLogFile::LoadFile"));
        errMsg.AppendFormat(_T("Filename: %s\n"), filename);
        errMsg.AppendFormat(_T("Error: %s\n"), sqlite3_errstr(ret));
        AfxMessageBox((LPCTSTR)errMsg);
        return;
    }
    // const char *sql_count_cmd = "SELECT COUNT(AllBuf) FROM RTSSLog";
    // UINT32 nSize = 0;
    // if (SQLITE_OK != sqlite_exec((sqlite3 *)m_hDb, sql_count_cmd, cb_strtoul, &nSize, NULL))
    // {
        // CString errMsg;
        // errMsg.Format(_T("sqlite count error at '%s'\n"), _T("CPsLogFile::LoadFile"));
        // errMsg.AppendFormat(_T("Error: %s\n"), sqlite3_errmsg((sqlite3 *)m_hDb));
        // AfxMessageBox((LPCTSTR)errMsg);
        // sqlite3_close((sqlite3 *)m_hDb);
        // m_hDb = NULL;
        // ReleaseSemaphore(m_hSema, 1, NULL);
        // return;
    // }
    if (NULL != convfile)
    {
        if (!ConvFile((void *)m_hDb, convfile))
        {
            ReleaseSemaphore(m_hSema, 1, NULL);
            CString errMsg;
            errMsg.Format(_T("Converting error at '%s'\n"), _T("CPsLogFile::LoadFile"));
            AfxMessageBox((LPCTSTR)errMsg);
            return;
        }
    }
    ReleaseSemaphore(m_hSema, 1, NULL);
}

void CPsLogFile::SaveFile(const char *filename)
{
    if (NULL == filename)
    {
        return;
    }

    if (!m_bFileMode)
    {
        sqlite3 *pDb;
        int ret;
        CStringW wFilename = filename;
        ret = sqlite3_open16((LPCWSTR)wFilename, &pDb);
        if (SQLITE_OK != ret)
        {
            CString errMsg;
            errMsg.Format(_T("sqlite3_open error at '%s'\n"), _T("CPsLogFile::SaveFile"));
            errMsg.AppendFormat(_T("Filename: %s\n"), filename);
            errMsg.AppendFormat(_T("Error: %s\n"), sqlite3_errstr(ret));
            AfxMessageBox((LPCTSTR)errMsg);
            return;
        }
        const char *sql_create_cmd = "DROP TABLE IF EXISTS RTSSLog;"
                "CREATE TABLE RTSSLog (AllBuf BLOB);";
        ret = sqlite3_exec(pDb, sql_create_cmd, NULL, NULL, NULL);
        if (SQLITE_OK != ret)
        {
            CString errMsg;
            errMsg.Format(_T("sqlite create table error at '%s'\n"), _T("CPsLogFile::SaveFile"));
            errMsg.AppendFormat(_T("Error: %s\n"), sqlite3_errmsg(pDb));
            AfxMessageBox((LPCTSTR)errMsg);
            sqlite3_close(pDb);
            return;
        }
        const char *sql_insert_cmd = "INSERT INTO RTSSLog (AllBuf) VALUES (?)";
        sqlite3_stmt *stmt;
        PSLOG_DATA_TYPE *pLog;
        POSITION pos;
        for (pos = m_plPsLog.GetHeadPosition(); NULL != pos; )
        {
            pLog = (PSLOG_DATA_TYPE *)m_plPsLog.GetNext(pos);
            if (NULL == pLog || 0 == pLog->size || NULL == pLog->data)
                break;
            ret = sqlite3_prepare_v2(pDb, sql_insert_cmd, -1, &stmt, NULL);
            if (SQLITE_OK != ret)
                break;
            ret = sqlite3_bind_blob(stmt, 1, pLog->data, pLog->size, SQLITE_STATIC);
            if (SQLITE_OK != ret)
            {
                sqlite3_finalize(stmt);
                break;
            }
            ret = sqlite3_step(stmt);
            if (SQLITE_DONE != ret)
            {
                sqlite3_finalize(stmt);
                break;
            }
            ret = sqlite3_finalize(stmt);
            if (SQLITE_OK != ret)
                break;
        }
        ret = sqlite3_close(pDb);
        if (SQLITE_OK != ret)
        {
            CString errMsg;
            errMsg.Format(_T("sqlite3_close error at '%s'\n"), _T("CPsLogFile::SaveFile"));
            errMsg.AppendFormat(_T("Filename: %s\n"), filename);
            AfxMessageBox((LPCTSTR)errMsg);
            return;
        }
        return;
    }

    if (NULL != m_hDb)
    {
        CString *pStr = new CString(filename);
        PostThreadMessage(PSLOG_SAVE_FILE, 0, (LPARAM)pStr);
    }
}

void CPsLogFile::SaveAndClear(const char *pNewFileName)
{
    if (NULL == pNewFileName)
    {
        return;
    }

    if (!m_bFileMode)
    {
        SaveFile(pNewFileName);
        SetFileMode(_T(":memory:"), "db3", TRUE);
    }

    if (NULL != m_hDb)
    {
        BOOL bTempFile = m_bTempFile;
        CString strExistingFileName = m_filename;

        WaitForSingleObject(m_hSema, SEM_TIMEOUT);
        if (SQLITE_OK != sqlite3_close((sqlite3 *)m_hDb))
        {
            CString errMsg;
            errMsg.Format(_T("sqlite3 close error at '%s'\n"), _T("CPsLogFile::SaveAndClear"));
            errMsg.AppendFormat(_T("Error: %s\n"), sqlite3_errmsg((sqlite3 *)m_hDb));
            AfxMessageBox((LPCTSTR)errMsg);
        }
        m_hDb = NULL;
        ReleaseSemaphore(m_hSema, 1, NULL);
        SetFileMode ((LPCTSTR)m_path, (LPCTSTR)m_prefix, m_bFileMode);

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

void CPsLogFile::SavePart(const char *filename, PSLOG_PART_TYPE *partInfo)
{
    if (NULL == filename || NULL == partInfo)
    {
        return;
    }
    if (0 == partInfo->hdrSize && 0 == partInfo->ftrSize)
    {
        return;
    }
    if (NULL == partInfo->firstHdr && NULL == partInfo->firstFtr
        && NULL == partInfo->lastHdr && NULL == partInfo->lastFtr)
    {
        return;
    }

    if (!m_bFileMode)
    {
        sqlite3 *pDb;
        int ret;
        CStringW wFilename = filename;
        ret = sqlite3_open16((LPCWSTR)wFilename, &pDb);
        if (SQLITE_OK != ret)
        {
            CString errMsg;
            errMsg.Format(_T("sqlite3_open error at '%s'\n"), _T("CPsLogFile::SavePart"));
            errMsg.AppendFormat(_T("Filename: %s\n"), filename);
            errMsg.AppendFormat(_T("Error: %s\n"), sqlite3_errstr(ret));
            AfxMessageBox((LPCTSTR)errMsg);
            return;
        }
        const char *sql_create_cmd = "DROP TABLE IF EXISTS RTSSLog;"
                "CREATE TABLE RTSSLog (AllBuf BLOB);";
        ret = sqlite3_exec(pDb, sql_create_cmd, NULL, NULL, NULL);
        if (SQLITE_OK != ret)
        {
            CString errMsg;
            errMsg.Format(_T("sqlite create table error at '%s'\n"), _T("CPsLogFile::SavePart"));
            errMsg.AppendFormat(_T("Error: %s\n"), sqlite3_errmsg(pDb));
            AfxMessageBox((LPCTSTR)errMsg);
            sqlite3_close(pDb);
            return;
        }
        const char *sql_insert_cmd = "INSERT INTO RTSSLog (AllBuf) VALUES (?)";
        sqlite3_stmt *stmt;
        PSLOG_DATA_TYPE *pLog;
        POSITION pos;
        UINT32 hdrMin;
        UINT32 ftrMin;
        BOOL bSave = FALSE;
        for (pos = m_plPsLog.GetHeadPosition(); NULL != pos; )
        {
            pLog = (PSLOG_DATA_TYPE *)m_plPsLog.GetNext(pos);
            if (NULL == pLog || 0 == pLog->size || NULL == pLog->data)
                break;
            if (!bSave)
            {   /* check whether to start saving */
                if (NULL == partInfo->firstHdr && NULL == partInfo->firstFtr)
                {
                    bSave = TRUE;
                }
                else
                {
                    hdrMin = (partInfo->hdrSize < pLog->size - 4) ? partInfo->hdrSize : pLog->size - 4;
                    if ((NULL != partInfo->firstHdr)
                        && (0 == memcmp(partInfo->firstHdr, &pLog->data[4], hdrMin)))
                    {
                        ftrMin = (partInfo->ftrSize < pLog->size) ? partInfo->ftrSize : pLog->size;
                        if ((NULL != partInfo->firstFtr)
                            && (0 == memcmp(&partInfo->firstFtr[partInfo->ftrSize - ftrMin], &pLog->data[pLog->size - ftrMin], ftrMin)))
                        {
                            bSave = TRUE;
                        }
                        else
                        {
                            continue;
                        }
                    }
                    else
                    {
                        continue;
                    }
                }
            }
            ret = sqlite3_prepare_v2(pDb, sql_insert_cmd, -1, &stmt, NULL);
            if (SQLITE_OK != ret)
                break;
            ret = sqlite3_bind_blob(stmt, 1, pLog->data, pLog->size, SQLITE_STATIC);
            if (SQLITE_OK != ret)
            {
                sqlite3_finalize(stmt);
                break;
            }
            ret = sqlite3_step(stmt);
            if (SQLITE_DONE != ret)
            {
                sqlite3_finalize(stmt);
                break;
            }
            ret = sqlite3_finalize(stmt);
            if (SQLITE_OK != ret)
                break;
            if (bSave)
            {   /* check whether to end saving */
                if (NULL != partInfo->lastHdr && NULL != partInfo->lastFtr)
                {
                    hdrMin = (partInfo->hdrSize < pLog->size - 4) ? partInfo->hdrSize : pLog->size - 4;
                    ftrMin = (partInfo->ftrSize < pLog->size) ? partInfo->ftrSize : pLog->size;
                    if ((0 == memcmp(partInfo->lastHdr, &pLog->data[4], hdrMin))
                        && (0 == memcmp(&partInfo->lastFtr[partInfo->ftrSize - ftrMin], &pLog->data[pLog->size - ftrMin], ftrMin)))
                    {
                        bSave = FALSE;
                        break;
                    }
                }
            }
        }
        ret = sqlite3_close(pDb);
        if (SQLITE_OK != ret)
        {
            CString errMsg;
            errMsg.Format(_T("sqlite3_close error at '%s'\n"), _T("CPsLogFile::SavePart"));
            errMsg.AppendFormat(_T("Filename: %s\n"), filename);
            AfxMessageBox((LPCTSTR)errMsg);
            return;
        }
        return;
    }

    if (NULL != m_hDb)
    {
        CString *pStr = new CString(filename);
        PSLOG_PART_TYPE *pPart = new PSLOG_PART_TYPE;
        if (NULL == pStr || NULL == pPart)
        {
            TRACE(_T("Malloc error at '%s'\n"), _T("CPsLogFile::SavePart"));
            if (NULL != pPart)
            {
                delete pPart;
            }
            if (NULL != pStr)
            {
                delete pStr;
            }
            return;
        }
        pPart->hdrSize = partInfo->hdrSize;
        pPart->ftrSize = partInfo->ftrSize;
        if (0 < partInfo->hdrSize)
        {
            pPart->firstHdr = new UINT8[partInfo->hdrSize];
            pPart->lastHdr = new UINT8[partInfo->hdrSize];
            if (NULL == pPart->firstHdr || NULL == pPart->lastHdr)
            {
                TRACE(_T("Malloc error at '%s'\n"), _T("CPsLogFile::SavePart"));
                if (NULL != pPart->lastHdr)
                {
                    delete pPart->lastHdr;
                }
                if (NULL != pPart->firstHdr)
                {
                    delete pPart->firstHdr;
                }
                delete pPart;
                delete pStr;
                return;
            }
            if (NULL != partInfo->firstHdr)
            {
                memcpy_s(pPart->firstHdr, pPart->hdrSize, partInfo->firstHdr, partInfo->hdrSize);
            }
            else
            {
                delete pPart->firstHdr;
                pPart->firstHdr = NULL;
            }
            if (NULL != partInfo->lastHdr)
            {
                memcpy_s(pPart->lastHdr, pPart->hdrSize, partInfo->lastHdr, partInfo->hdrSize);
            }
            else
            {
                delete pPart->lastHdr;
                pPart->lastHdr = NULL;
            }
        }
        else
        {
            pPart->firstHdr = NULL;
            pPart->lastHdr = NULL;
        }
        if (0 < partInfo->ftrSize)
        {
            pPart->firstFtr = new UINT8[partInfo->ftrSize];
            pPart->lastFtr = new UINT8[partInfo->ftrSize];
            if (NULL == pPart->firstFtr || NULL == pPart->lastFtr)
            {
                TRACE(_T("Malloc error at '%s'\n"), _T("CPsLogFile::SavePart"));
                if (NULL != pPart->lastFtr)
                {
                    delete pPart->lastFtr;
                }
                if (NULL != pPart->lastHdr)
                {
                    delete pPart->lastHdr;
                }
                if (NULL != pPart->firstFtr)
                {
                    delete pPart->firstFtr;
                }
                if (NULL != pPart->firstHdr)
                {
                    delete pPart->firstHdr;
                }
                delete pPart;
                delete pStr;
                return;
            }
            if (NULL != partInfo->firstFtr)
            {
                memcpy_s(pPart->firstFtr, pPart->ftrSize, partInfo->firstFtr, partInfo->ftrSize);
            }
            else
            {
                delete pPart->firstFtr;
                pPart->firstFtr = NULL;
            }
            if (NULL != partInfo->lastFtr)
            {
                memcpy_s(pPart->lastFtr, pPart->ftrSize, partInfo->lastFtr, partInfo->ftrSize);
            }
            else
            {
                delete pPart->lastFtr;
                pPart->lastFtr = NULL;
            }
        }
        else
        {
            pPart->firstFtr = NULL;
            pPart->lastFtr = NULL;
        }
        PostThreadMessage(PSLOG_SAVE_PART, (WPARAM)pPart, (LPARAM)pStr);
    }
}

void CPsLogFile::SavePcap(const char *pcapfile)
{
    if (NULL == pcapfile)
    {
        return;
    }

    if (!m_bFileMode)
    {
        FILE *fd = NULL;
        PSLOG_DATA_TYPE *pLog;
        POSITION pos;
        fd = mac_lte_pcap_open(pcapfile);
        if (NULL == fd)
        {
            CString errMsg;
            errMsg.Format(_T("file open error at '%s'\n"), _T("CPsLogFile::SavePcap"));
            errMsg.AppendFormat(_T("Filename: %s\n"), pcapfile);
            AfxMessageBox((LPCTSTR)errMsg);
            return;
        }
        for (pos = m_plPsLog.GetHeadPosition(); NULL != pos; )
        {
            pLog = (PSLOG_DATA_TYPE *)m_plPsLog.GetNext(pos);
            if (NULL == pLog || 0 == pLog->size || NULL == pLog->data)
                break;
            mac_lte_pcap_check_write(fd, pLog->data, pLog->size);
        }
        mac_lte_pcap_close(fd);
        return;
    }

    if (NULL != m_hDb)
    {
        CString *pStr = new CString(pcapfile);
        PostThreadMessage(PSLOG_SAVE_PCAP, 0, (LPARAM)pStr);
    }
}

void CPsLogFile::SaveIp(const char *pcapfile)
{
    if (NULL == pcapfile)
    {
        return;
    }

    if (!m_bFileMode)
    {
        FILE *fd = NULL;
        PSLOG_DATA_TYPE *pLog;
        POSITION pos;
        fd = ip_raw_pcap_open(pcapfile);
        if (NULL == fd)
        {
            CString errMsg;
            errMsg.Format(_T("file open error at '%s'\n"), _T("CPsLogFile::SaveIp"));
            errMsg.AppendFormat(_T("Filename: %s\n"), pcapfile);
            AfxMessageBox((LPCTSTR)errMsg);
            return;
        }
        for (pos = m_plPsLog.GetHeadPosition(); NULL != pos; )
        {
            pLog = (PSLOG_DATA_TYPE *)m_plPsLog.GetNext(pos);
            if (NULL == pLog || 0 == pLog->size || NULL == pLog->data)
                break;
            ip_raw_pcap_check_write(fd, pLog->data, pLog->size);
        }
        ip_raw_pcap_close(fd);
        return;
    }

    if (NULL != m_hDb)
    {
        CString *pStr = new CString(pcapfile);
        PostThreadMessage(PSLOG_SAVE_IP, 0, (LPARAM)pStr);
    }
}

void CPsLogFile::OnAddTail(WPARAM wParam, LPARAM lParam)
{
    UINT32 dataSize = (UINT32)wParam;
    UINT8 *data = (UINT8 *)lParam;

    if (0 == dataSize || NULL == data)
    {
        TRACE(_T("Parameter Error (%u,%p) at '%s'\n"), dataSize, data, _T("CPsLogFile::OnAddTail"));
        return;
    }

    if (!m_bFileMode || NULL == m_hDb)
    {
        delete data;
        TRACE(_T("Not Available (%u,%p) at '%s'\n"), m_bFileMode, m_hDb, _T("CPsLogFile::OnAddTail"));
        return;
    }

    WaitForSingleObject(m_hSema, SEM_TIMEOUT);

    do {
        const char *sql_insert_cmd = "INSERT INTO RTSSLog (AllBuf) VALUES (?)";
        sqlite3_stmt *stmt;
        int ret;

        ret = sqlite3_prepare_v2((sqlite3 *)m_hDb, sql_insert_cmd, -1, &stmt, NULL);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite insert row error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnAddTail"));
            break;
        }

        do {
            ret = sqlite3_bind_blob(stmt, 1, data, dataSize, SQLITE_STATIC);
            if (SQLITE_OK != ret)
            {
                TRACE(_T("sqlite bind blob error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnAddTail"));
                break;
            }

            ret = sqlite3_step(stmt);
            if (SQLITE_DONE != ret)
            {
                TRACE(_T("sqlite step error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnAddTail"));
                break;
            }
        } while (0);

        ret = sqlite3_finalize(stmt);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnAddTail"));
        }

    } while (0);

    ReleaseSemaphore(m_hSema, 1, NULL);

    delete data;
}

void CPsLogFile::OnDeleteUntil(WPARAM wParam, LPARAM lParam)
{
    PSLOG_DATA_TYPE *hdrData = (PSLOG_DATA_TYPE *)wParam;
    PSLOG_DATA_TYPE *ftrData = (PSLOG_DATA_TYPE *)lParam;
    
    if (NULL == hdrData || NULL == ftrData)
    {
        TRACE(_T("Null Input (%p,%p) at '%s'\n"), hdrData, ftrData, _T("CPsLogFile::OnDeleteUntil"));
        return;
    }
    
    if (!m_bFileMode || NULL == m_hDb)
    {
        TRACE(_T("Not Available (%u,%p) at '%s'\n"), m_bFileMode, m_hDb, _T("CPsLogFile::OnDeleteUntil"));
        delete hdrData->data;
        delete ftrData->data;
        delete hdrData;
        delete ftrData;
        return;
    }
    
    sqlite3_stmt *stmt = NULL;
    int ret = SQLITE_OK;
    int count = 0;
    BOOL found = FALSE;
    
    WaitForSingleObject(m_hSema, SEM_TIMEOUT);

    do {
        const char *sql_select_all = "SELECT AllBuf FROM RTSSLog";
        PSLOG_DATA_TYPE rowData;
        UINT32 hdrMin;
        UINT32 ftrMin;

        ret = sqlite3_prepare_v2((sqlite3 *)m_hDb, sql_select_all, -1, &stmt, NULL);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite select all error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnDeleteUntil"));
            break;
        }
        
        for (count = 0; !found; count++)
        {
            ret = sqlite3_step(stmt);
            if (SQLITE_ROW != ret)
                break; // no more record
            rowData.size = sqlite3_column_bytes(stmt, 0);
            rowData.data = (UINT8 *)sqlite3_column_blob(stmt, 0);
            hdrMin = (hdrData->size < rowData.size - 4) ? hdrData->size : rowData.size - 4;
            ftrMin = (ftrData->size < rowData.size) ? ftrData->size : rowData.size;
            if (0 == memcmp(hdrData->data, &rowData.data[4], hdrMin)
                    && 0 == memcmp(&ftrData->data[ftrData->size - ftrMin], &rowData.data[rowData.size - ftrMin], ftrMin))
            {
                found = TRUE;
                break;
            }
        }

        delete hdrData->data;
        delete ftrData->data;
        delete hdrData;
        delete ftrData;

        ret = sqlite3_finalize(stmt);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnDeleteUntil"));
            break;
        }
    } while (0);

    if (!found || 0 == count)
    {
        TRACE(_T("Cannot find to delete at '%s' (%u)\n"), _T("CPsLogFile::OnDeleteUntil"), count);
        ReleaseSemaphore(m_hSema, 1, NULL);
        return;
    }
    
    do {
        const char *sql_delete_limit = "DELETE FROM RTSSLog LIMIT ?";
    
        ret = sqlite3_prepare_v2((sqlite3 *)m_hDb, sql_delete_limit, -1, &stmt, NULL);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite delete error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnDeleteUntil"));
            break;
        }

        do {
            ret = sqlite3_bind_int(stmt, 1, count);
            if (SQLITE_OK != ret)
            {
                TRACE(_T("sqlite bind error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnDeleteUntil"));
                break;
            }
            
            ret = sqlite3_step(stmt);
            if (SQLITE_DONE != ret)
            {
                TRACE(_T("sqlite step error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnDeleteUntil"));
                break;
            }
        } while (0);
        
        ret = sqlite3_finalize(stmt);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnDeleteUntil"));
        }
    } while (0);

    ReleaseSemaphore(m_hSema, 1, NULL);
}

void CPsLogFile::OnDeleteAll(WPARAM wParam, LPARAM lParam)
{
    UNUSED(wParam);
    UNUSED(lParam);
    
    if (!m_bFileMode || NULL == m_hDb)
    {
        TRACE(_T("Not Available (%u,%p) at '%s'\n"), m_bFileMode, m_hDb, _T("CPsLogFile::OnDeleteAll"));
        return;
    }
    
    const char *sql_delete_all = "DELETE FROM RTSSLog";
    int ret;
    
    WaitForSingleObject(m_hSema, SEM_TIMEOUT);

    ret = sqlite3_exec((sqlite3 *)m_hDb, sql_delete_all, NULL, NULL, NULL);
    if (SQLITE_OK != ret)
    {
        TRACE(_T("sqlite delete all error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnDeleteAll"));
        ReleaseSemaphore(m_hSema, 1, NULL);
        return;
    }
    
    m_bDeleted = TRUE;
    
    ReleaseSemaphore(m_hSema, 1, NULL);
}

void CPsLogFile::OnGetData(WPARAM wParam, LPARAM lParam)
{
    PSLOG_GETDATA_TYPE *getData = (PSLOG_GETDATA_TYPE *)lParam;
    UNUSED(wParam);

    if (NULL == getData)
    {
        TRACE(_T("Null Input at '%s'\n"), _T("CPsLogFile::OnGetData"));
        return;
    }

    if (!m_bFileMode || NULL == m_hDb)
    {
        TRACE(_T("Not Available (%u,%p) at '%s'\n"), m_bFileMode, m_hDb, _T("CPsLogFile::OnGetData"));
        delete getData;
        return;
    }

    UINT32 minIdx;
    UINT32 maxIdx;
    UINT32 logSize;

    if (getData->bFiltered)
    {
        logSize = pMainDlg->m_psLogInfoBkList.size();
        pMainDlg->GetNearRangeFromBackupPsLog(getData->psp.time, &minIdx, &maxIdx);
    }
    else
    {
        logSize = (UINT32)(getData->maxIdx + 1);
        if ((logSize / 20) < getData->curIdx)
        {
            minIdx = (UINT32)(getData->curIdx - (logSize / 20));
        }
        else
        {
            minIdx = 0;
        }
        if ((getData->curIdx + (logSize / 20)) <= getData->maxIdx)
        {
            maxIdx = (UINT32)(getData->curIdx + (logSize / 20));
        }
        else
        {
            maxIdx = getData->maxIdx;
        }
    }

    PSLOG_DATA_TYPE header;
    PSLOG_DATA_TYPE footer;
    PSLOG_DATA_TYPE *hdrData;
    PSLOG_DATA_TYPE *ftrData;

    header.size = sizeof(getData->psp.hdr);
    header.data = getData->psp.hdr;
    footer.size = sizeof(getData->psp.ftr);
    footer.data = getData->psp.ftr;
    hdrData = &header;
    ftrData = &footer;

    sqlite3_stmt *stmt = NULL;
    int ret = SQLITE_OK;
    BOOL found = FALSE;
    int minRow = -1;

    WaitForSingleObject(m_hSema, SEM_TIMEOUT);

    do {
        const char *sql_select_min_rowid = "SELECT MIN(rowid) FROM RTSSLog";

        ret = sqlite3_prepare_v2((sqlite3 *)m_hDb, sql_select_min_rowid, -1, &stmt, NULL);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite select rowid error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnGetData"));
            break;
        }

        ret = sqlite3_step(stmt);
        if (SQLITE_ROW != ret)
            break; // no more record
        minRow = sqlite3_column_int(stmt, 0);

        ret = sqlite3_finalize(stmt);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnGetData"));
            break;
        }
    } while (0);

    if (0 <= minRow)
    {
        do {
            CString sql_select_cmd;
            PSLOG_DATA_TYPE rowData;
            UINT32 hdrMin;
            UINT32 ftrMin;

            sql_select_cmd.Format(_T("SELECT AllBuf FROM RTSSLog"));
            sql_select_cmd.AppendFormat(_T(" WHERE %d <= rowid"), (minRow + minIdx));
            sql_select_cmd.AppendFormat(_T(" AND rowid <= %d"), (minRow + maxIdx));

            ret = sqlite3_prepare_v2((sqlite3 *)m_hDb, (LPCTSTR)sql_select_cmd, -1, &stmt, NULL);
            if (SQLITE_OK != ret)
            {
                TRACE(_T("sqlite select error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnGetData"));
                TRACE(_T("query: %s\n"), sql_select_cmd);
                break;
            }

            while (!found)
            {
                ret = sqlite3_step(stmt);
                if (SQLITE_ROW != ret)
                    break; // no more record
                rowData.size = sqlite3_column_bytes(stmt, 0);
                rowData.data = (UINT8 *)sqlite3_column_blob(stmt, 0);
                hdrMin = (hdrData->size < rowData.size - 4) ? hdrData->size : rowData.size - 4;
                ftrMin = (ftrData->size < rowData.size) ? ftrData->size : rowData.size;
                if (0 == memcmp(hdrData->data, &rowData.data[4], hdrMin)
                        && 0 == memcmp(&ftrData->data[ftrData->size - ftrMin], &rowData.data[rowData.size - ftrMin], ftrMin))
                {
                    found = TRUE;
                    if (NULL != pMainDlg)
                    {
                        pMainDlg->UpdatePsLogDetail(rowData.size, rowData.data);
                    }
                    break;
                }
            }

            ret = sqlite3_finalize(stmt);
            if (SQLITE_OK != ret)
            {
                TRACE(_T("sqlite finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnGetData"));
                break;
            }
        } while (0);
    }

    if (!found)
    {
        do {
            const char *sql_select_all = "SELECT AllBuf FROM RTSSLog";
            PSLOG_DATA_TYPE rowData;
            UINT32 hdrMin;
            UINT32 ftrMin;

            ret = sqlite3_prepare_v2((sqlite3 *)m_hDb, sql_select_all, -1, &stmt, NULL);
            if (SQLITE_OK != ret)
            {
                TRACE(_T("sqlite select all error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnGetData"));
                break;
            }

            while (!found)
            {
                ret = sqlite3_step(stmt);
                if (SQLITE_ROW != ret)
                    break; // no more record
                rowData.size = sqlite3_column_bytes(stmt, 0);
                rowData.data = (UINT8 *)sqlite3_column_blob(stmt, 0);
                hdrMin = (hdrData->size < rowData.size - 4) ? hdrData->size : rowData.size - 4;
                ftrMin = (ftrData->size < rowData.size) ? ftrData->size : rowData.size;
                if (0 == memcmp(hdrData->data, &rowData.data[4], hdrMin)
                        && 0 == memcmp(&ftrData->data[ftrData->size - ftrMin], &rowData.data[rowData.size - ftrMin], ftrMin))
                {
                    found = TRUE;
                    if (NULL != pMainDlg)
                    {
                        pMainDlg->UpdatePsLogDetail(rowData.size, rowData.data);
                    }
                    break;
                }
            }

            ret = sqlite3_finalize(stmt);
            if (SQLITE_OK != ret)
            {
                TRACE(_T("sqlite finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnGetData"));
                break;
            }
        } while (0);
    }

    ReleaseSemaphore(m_hSema, 1, NULL);

    delete getData;
}

typedef struct {
    CR2DDlg *pMainDlg;
    CString *pFilename;
    LARGE_INTEGER file_size;
} pslogfile_vacuum_progress_t;

int pslogfile_vacuum_progress(void *P)
{
    pslogfile_vacuum_progress_t *pConfig = (pslogfile_vacuum_progress_t *)P;
    LARGE_INTEGER file_size = { 0 };
    WIN32_FILE_ATTRIBUTE_DATA file_attr;
    int percent;

    if (NULL == pConfig || NULL == pConfig->pMainDlg)
    {
        return 0;
    }
    if (NULL == pConfig->pFilename || 0 == pConfig->file_size.QuadPart)
    {
        return 0;
    }

    if (!GetFileAttributesEx((LPCTSTR)*pConfig->pFilename, GetFileExInfoStandard, &file_attr))
    {
        return 0;
    }
    file_size.LowPart = file_attr.nFileSizeLow;
    file_size.HighPart = file_attr.nFileSizeHigh;

    if (0 < pConfig->file_size.QuadPart)
    {
        percent = (int)(file_size.QuadPart * 100 / pConfig->file_size.QuadPart);
        pConfig->pMainDlg->m_dlgProgress.m_progress.SetPos(percent);
        pConfig->pMainDlg->m_dlgProgress.ShowWindow(SW_SHOW);
    }

    return 0;
}

void CPsLogFile::OnSaveFile(WPARAM wParam, LPARAM lParam)
{
    CString *pFilename = (CString *)lParam;
    UNUSED(wParam);
    pslogfile_vacuum_progress_t progress_config;
    WIN32_FILE_ATTRIBUTE_DATA file_attr;

    if (NULL == pFilename)
    {
        return;
    }
    if (!m_bFileMode || NULL == m_hDb)
    {
        delete pFilename;
        TRACE(_T("Not Available (%u,%p) at '%s'\n"), m_bFileMode, m_hDb, _T("CPsLogFile::OnSaveFile"));
        return;
    }

    if (GetFileAttributesEx((LPCTSTR)m_filename, GetFileExInfoStandard, &file_attr))
    {
        progress_config.pMainDlg = pMainDlg;
        progress_config.pFilename = pFilename;
        progress_config.file_size.LowPart = file_attr.nFileSizeLow;
        progress_config.file_size.HighPart = file_attr.nFileSizeHigh;
        pMainDlg->m_dlgProgress.m_progress.SetRange(0, 100);
        pMainDlg->m_dlgProgress.m_progress.SetPos(0);
        pMainDlg->m_dlgProgress.ShowWindow(SW_SHOW);
        sqlite3_progress_handler((sqlite3 *)m_hDb, 10000, pslogfile_vacuum_progress, &progress_config);
    }
    else
    {
        progress_config.pMainDlg = NULL;
        progress_config.pFilename = NULL;
        progress_config.file_size.LowPart = 0;
        progress_config.file_size.HighPart = 0;
    }

    WaitForSingleObject(m_hSema, SEM_TIMEOUT);

    do {
        const char *sql_vacuum_cmd = "VACUUM INTO ?";
        sqlite3_stmt *stmt;
        int ret;

        ret = sqlite3_prepare_v2((sqlite3 *)m_hDb, sql_vacuum_cmd, -1, &stmt, NULL);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite vacuum error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSaveFile"));
            break;
        }

        do {
            CStringW wFilename = *pFilename;
            ret = sqlite3_bind_text16(stmt, 1, (LPCWSTR)wFilename, -1, SQLITE_STATIC);
            if (SQLITE_OK != ret)
            {
                TRACE(_T("sqlite bind error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSaveFile"));
                break;
            }

            ret = sqlite3_step(stmt);
            if (SQLITE_DONE != ret)
            {
                TRACE(_T("sqlite step error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSaveFile"));
                break;
            }
        } while (0);

        ret = sqlite3_finalize(stmt);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSaveFile"));
        }
    } while (0);

    ReleaseSemaphore(m_hSema, 1, NULL);

    if (NULL != progress_config.pMainDlg)
    {
        sqlite3_progress_handler((sqlite3 *)m_hDb, 0, NULL, NULL);
        pMainDlg->m_dlgProgress.m_progress.SetPos(100);
        pMainDlg->m_dlgProgress.ShowWindow(SW_HIDE);
    }

    delete pFilename;
}

void CPsLogFile::OnSavePart(WPARAM wParam, LPARAM lParam)
{
    PSLOG_PART_TYPE *pPart = (PSLOG_PART_TYPE *)wParam;
    CString *pFilename = (CString *)lParam;

    if (NULL == pFilename || NULL == pPart)
    {
        if (NULL != pFilename)
        {
            delete pFilename;
        }
        if (NULL != pPart)
        {
            if (NULL != pPart->firstHdr)
            {
                delete pPart->firstHdr;
            }
            if (NULL != pPart->firstFtr)
            {
                delete pPart->firstFtr;
            }
            if (NULL != pPart->lastHdr)
            {
                delete pPart->lastHdr;
            }
            if (NULL != pPart->lastFtr)
            {
                delete pPart->lastFtr;
            }
            delete pPart;
        }
        return;
    }

    if (!m_bFileMode || NULL == m_hDb)
    {
        delete pFilename;
        if (NULL != pPart->firstHdr)
        {
            delete pPart->firstHdr;
        }
        if (NULL != pPart->firstFtr)
        {
            delete pPart->firstFtr;
        }
        if (NULL != pPart->lastHdr)
        {
            delete pPart->lastHdr;
        }
        if (NULL != pPart->lastFtr)
        {
            delete pPart->lastFtr;
        }
        delete pPart;
        TRACE(_T("Not Available (%u,%p) at '%s'\n"), m_bFileMode, m_hDb, _T("CPsLogFile::OnSavePart"));
        return;
    }

    sqlite3_stmt *stmt;
    int ret;
    CStringW wFilename = *pFilename;

    WaitForSingleObject(m_hSema, SEM_TIMEOUT);

    do {
        const char *sql_vacuum_cmd = "VACUUM INTO ?";

        ret = sqlite3_prepare_v2((sqlite3 *)m_hDb, sql_vacuum_cmd, -1, &stmt, NULL);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite vacuum error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
            break;
        }

        do {
            ret = sqlite3_bind_text16(stmt, 1, (LPCWSTR)wFilename, -1, SQLITE_STATIC);
            if (SQLITE_OK != ret)
            {
                TRACE(_T("sqlite bind error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
                break;
            }

            ret = sqlite3_step(stmt);
            if (SQLITE_DONE != ret)
            {
                TRACE(_T("sqlite step error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
                break;
            }
        } while (0);

        ret = sqlite3_finalize(stmt);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
        }
    } while (0);

    ReleaseSemaphore(m_hSema, 1, NULL);

    sqlite3 *pDb;
    int firstRow = -1;
    int lastRow = -1;

    ret = sqlite3_open16((LPCWSTR)wFilename, &pDb);
    if (SQLITE_OK != ret)
    {
        CString errMsg;
        errMsg.Format(_T("sqlite3_open error at '%s'\n"), _T("CPsLogFile::OnSavePart"));
        errMsg.AppendFormat(_T("Filename: %s\n"), (LPCTSTR)*pFilename);
        errMsg.AppendFormat(_T("Error: %s\n"), sqlite3_errstr(ret));
        AfxMessageBox((LPCTSTR)errMsg);
        delete pFilename;
        if (NULL != pPart->firstHdr)
        {
            delete pPart->firstHdr;
        }
        if (NULL != pPart->firstFtr)
        {
            delete pPart->firstFtr;
        }
        if (NULL != pPart->lastHdr)
        {
            delete pPart->lastHdr;
        }
        if (NULL != pPart->lastFtr)
        {
            delete pPart->lastFtr;
        }
        delete pPart;
        return;
    }

    do {
        const char *sql_select_all_with_rowid = "SELECT AllBuf,rowid FROM RTSSLog";
        PSLOG_DATA_TYPE rowData;
        int rowid;
        UINT32 hdrMin;
        UINT32 ftrMin;

        ret = sqlite3_prepare_v2(pDb, sql_select_all_with_rowid, -1, &stmt, NULL);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite select all error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
            break;
        }

        while (SQLITE_ROW == sqlite3_step(stmt))
        {
            rowData.size = sqlite3_column_bytes(stmt, 0);
            rowData.data = (UINT8 *)sqlite3_column_blob(stmt, 0);
            rowid = sqlite3_column_int(stmt, 1);
            if (0 == rowData.size || NULL == rowData.data)
            {
                break;
            }

            if (firstRow < 0)
            {   /* find the first row */
                if (NULL == pPart->firstHdr && NULL == pPart->firstFtr)
                {
                    firstRow = 0;
                }
                else
                {
                    hdrMin = (pPart->hdrSize < rowData.size - 4) ? pPart->hdrSize : rowData.size - 4;
                    if ((NULL != pPart->firstHdr)
                        && (0 == memcmp(pPart->firstHdr, &rowData.data[4], hdrMin)))
                    {
                        ftrMin = (pPart->ftrSize < rowData.size) ? pPart->ftrSize : rowData.size;
                        if ((NULL != pPart->firstFtr)
                            && (0 == memcmp(&pPart->firstFtr[pPart->ftrSize - ftrMin], &rowData.data[rowData.size - ftrMin], ftrMin)))
                        {
                            firstRow = rowid;
                        }
                        else
                        {
                            continue;
                        }
                    }
                    else
                    {
                        continue;
                    }
                }
            }
            else
            {   /* find the last row */
                if (NULL != pPart->lastHdr && NULL != pPart->lastFtr)
                {
                    hdrMin = (pPart->hdrSize < rowData.size - 4) ? pPart->hdrSize : rowData.size - 4;
                    ftrMin = (pPart->ftrSize < rowData.size) ? pPart->ftrSize : rowData.size;
                    if ((0 == memcmp(pPart->lastHdr, &rowData.data[4], hdrMin))
                        && (0 == memcmp(&pPart->lastFtr[pPart->ftrSize - ftrMin], &rowData.data[rowData.size - ftrMin], ftrMin)))
                    {
                        lastRow = rowid;
                        break;
                    }
                }
            }
        }

        ret = sqlite3_finalize(stmt);
        if (SQLITE_OK != ret)
        {
            break;
        }
    } while (0);

    if (NULL != pPart->firstHdr)
    {
        delete pPart->firstHdr;
    }
    if (NULL != pPart->firstFtr)
    {
        delete pPart->firstFtr;
    }
    if (NULL != pPart->lastHdr)
    {
        delete pPart->lastHdr;
    }
    if (NULL != pPart->lastFtr)
    {
        delete pPart->lastFtr;
    }
    delete pPart;

    if (0 <= lastRow)
    {
        do {
            const char *sql_delete_latter = "DELETE FROM RTSSLog WHERE rowid > ?";

            ret = sqlite3_prepare_v2(pDb, sql_delete_latter, -1, &stmt, NULL);
            if (SQLITE_OK != ret)
            {
                TRACE(_T("sqlite delete error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
                break;
            }

            do {
                ret = sqlite3_bind_int(stmt, 1, lastRow);
                if (SQLITE_OK != ret)
                {
                    TRACE(_T("sqlite bind error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
                    break;
                }

                ret = sqlite3_step(stmt);
                if (SQLITE_DONE != ret)
                {
                    TRACE(_T("sqlite step error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
                    break;
                }
            } while (0);

            ret = sqlite3_finalize(stmt);
            if (SQLITE_OK != ret)
            {
                TRACE(_T("sqlite finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
                break;
            }
        } while (0);
    }

    if (0 < firstRow)
    {
        do {
            const char *sql_delete_former = "DELETE FROM RTSSLog WHERE rowid < ?";

            ret = sqlite3_prepare_v2(pDb, sql_delete_former, -1, &stmt, NULL);
            if (SQLITE_OK != ret)
            {
                TRACE(_T("sqlite delete error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
                break;
            }

            do {
                ret = sqlite3_bind_int(stmt, 1, firstRow);
                if (SQLITE_OK != ret)
                {
                    TRACE(_T("sqlite bind error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
                    break;
                }

                ret = sqlite3_step(stmt);
                if (SQLITE_DONE != ret)
                {
                    TRACE(_T("sqlite step error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
                    break;
                }
            } while (0);

            ret = sqlite3_finalize(stmt);
            if (SQLITE_OK != ret)
            {
                TRACE(_T("sqlite finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
                break;
            }
        } while (0);
    }

    const char *sql_vacuum = "VACUUM";
    ret = sqlite3_exec(pDb, sql_vacuum, NULL, NULL, NULL);
    if (SQLITE_OK != ret)
    {
        TRACE(_T("sqlite vacuum error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePart"));
        sqlite3_close(pDb);
        delete pFilename;
        return;
    }

    ret = sqlite3_close(pDb);
    if (SQLITE_OK != ret)
    {
        CString errMsg;
        errMsg.Format(_T("sqlite3_close error at '%s'\n"), _T("CPsLogFile::OnSavePart"));
        errMsg.AppendFormat(_T("Filename: %s\n"), (LPCTSTR)*pFilename);
        AfxMessageBox((LPCTSTR)errMsg);
        delete pFilename;
        return;
    }

    delete pFilename;
}

void CPsLogFile::OnSavePcap(WPARAM wParam, LPARAM lParam)
{
    CString *pFilename = (CString *)lParam;
    FILE *fd = NULL;
    UNUSED(wParam);

    if (NULL == pFilename)
    {
        return;
    }
    if (!m_bFileMode || NULL == m_hDb)
    {
        delete pFilename;
        TRACE(_T("Not Available (%u,%p) at '%s'\n"), m_bFileMode, m_hDb, _T("CPsLogFile::OnSavePcap"));
        return;
    }

    fd = mac_lte_pcap_open((LPCTSTR)*pFilename);
    if (NULL == fd)
    {
        CString errMsg;
        errMsg.Format(_T("file open error at '%s'\n"), _T("CPsLogFile::OnSavePcap"));
        errMsg.AppendFormat(_T("Filename: %s\n"), (LPCTSTR)*pFilename);
        AfxMessageBox((LPCTSTR)errMsg);
        delete pFilename;
        return;
    }
    delete pFilename;

    WaitForSingleObject(m_hSema, SEM_TIMEOUT);

    do {
        const char *sql_select_all = "SELECT AllBuf FROM RTSSLog";
        sqlite3_stmt *stmt;
        int ret;
        PSLOG_DATA_TYPE rowData;

        ret = sqlite3_prepare_v2((sqlite3 *)m_hDb, sql_select_all, -1, &stmt, NULL);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite select all error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePcap"));
            break;
        }

        do {
            ret = sqlite3_step(stmt);
            if (SQLITE_ROW != ret)
                break; // no more record
            rowData.size = sqlite3_column_bytes(stmt, 0);
            rowData.data = (UINT8 *)sqlite3_column_blob(stmt, 0);
            mac_lte_pcap_check_write(fd, rowData.data, rowData.size);
        } while (1);

        ret = sqlite3_finalize(stmt);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSavePcap"));
        }
    } while (0);

    ReleaseSemaphore(m_hSema, 1, NULL);

    mac_lte_pcap_close(fd);
}

void CPsLogFile::OnSaveIp(WPARAM wParam, LPARAM lParam)
{
    CString *pFilename = (CString *)lParam;
    FILE *fd = NULL;
    UNUSED(wParam);

    if (NULL == pFilename)
    {
        return;
    }
    if (!m_bFileMode || NULL == m_hDb)
    {
        delete pFilename;
        TRACE(_T("Not Available (%u,%p) at '%s'\n"), m_bFileMode, m_hDb, _T("CPsLogFile::OnSaveIp"));
        return;
    }

    fd = ip_raw_pcap_open((LPCTSTR)*pFilename);
    if (NULL == fd)
    {
        CString errMsg;
        errMsg.Format(_T("file open error at '%s'\n"), _T("CPsLogFile::OnSaveIp"));
        errMsg.AppendFormat(_T("Filename: %s\n"), (LPCTSTR)*pFilename);
        AfxMessageBox((LPCTSTR)errMsg);
        delete pFilename;
        return;
    }
    delete pFilename;

    WaitForSingleObject(m_hSema, SEM_TIMEOUT);

    do {
        const char *sql_select_all = "SELECT AllBuf FROM RTSSLog";
        sqlite3_stmt *stmt;
        int ret;
        PSLOG_DATA_TYPE rowData;

        ret = sqlite3_prepare_v2((sqlite3 *)m_hDb, sql_select_all, -1, &stmt, NULL);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite select all error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSaveIp"));
            break;
        }

        do {
            ret = sqlite3_step(stmt);
            if (SQLITE_ROW != ret)
                break; // no more record
            rowData.size = sqlite3_column_bytes(stmt, 0);
            rowData.data = (UINT8 *)sqlite3_column_blob(stmt, 0);
            ip_raw_pcap_check_write(fd, rowData.data, rowData.size);
        } while (1);

        ret = sqlite3_finalize(stmt);
        if (SQLITE_OK != ret)
        {
            TRACE(_T("sqlite finalize error (%d) at '%s'\n"), ret, _T("CPsLogFile::OnSaveIp"));
        }
    } while (0);

    ReleaseSemaphore(m_hSema, 1, NULL);

    ip_raw_pcap_close(fd);
}

BOOL CPsLogFile::AddTail(UINT32 dataSize, UINT8 *data)
{
    if (0 == dataSize || NULL == data)
    {
        return FALSE;
    }

    if (!m_bFileMode)
    {
        PSLOG_DATA_TYPE *pLog = new PSLOG_DATA_TYPE;
        if (NULL != pLog)
        {
            pLog->data = new UINT8[dataSize];
            if (NULL != pLog->data)
            {
                memcpy_s(pLog->data, dataSize, data, dataSize);
                pLog->size = dataSize;
                m_plPsLog.AddTail(pLog);
                return TRUE;
            }
            else
            {
                delete pLog;
                return FALSE;
            }
        }
        else
        {
            return FALSE;
        }
    }

    if (NULL != m_hDb)
    {
        if (m_bTempFile || m_bAppend)
        {
            UINT8 *pData = new UINT8[dataSize];
            if (NULL != pData)
            {
                memcpy_s(pData, dataSize, data, dataSize);
                return PostThreadMessage(PSLOG_ADD_TAIL, (WPARAM)dataSize, (LPARAM)pData);
            }
            else
            {
                return FALSE;
            }
        }
    }

    return FALSE;
}

BOOL CPsLogFile::RemoveUntil(UINT32 hdrSize, UINT8 *firstHdr, UINT32 ftrSize, UINT8 *firstFtr)
{
    if (!m_bFileMode)
    {
        PSLOG_DATA_TYPE *pLog;
        POSITION pos;
        UINT32 hdrMin;
        UINT32 ftrMin;
        BOOL found = FALSE;
        for (pos = m_plPsLog.GetHeadPosition(); NULL != pos; )
        {
            pLog = (PSLOG_DATA_TYPE *)m_plPsLog.GetNext(pos);
            if (NULL == pLog)
                break;
            hdrMin = (hdrSize < pLog->size - 4) ? hdrSize : pLog->size - 4;
            ftrMin = (ftrSize < pLog->size) ? ftrSize : pLog->size;
            if (0 == memcmp(firstHdr, &pLog->data[4], hdrMin)
                    && 0 == memcmp(&firstFtr[ftrSize - ftrMin], &pLog->data[pLog->size - ftrMin], ftrMin))
            {
                found = TRUE;
                break;
            }
        }
        if (!found || pos == m_plPsLog.GetHeadPosition())
        {
            TRACE(_T("Cannot find to remove at '%s'\n"), _T("CPsLogFile::RemoveUntil"));
            return FALSE;
        }
        PSLOG_DATA_TYPE *pHead = (PSLOG_DATA_TYPE *)m_plPsLog.GetHead();
        while (NULL != pHead && pHead != pLog)
        {
            if (NULL != pHead->data)
            {
                delete pHead->data;
            }
            delete pHead;
            m_plPsLog.RemoveHead();
            pHead = (PSLOG_DATA_TYPE *)m_plPsLog.GetHead();
        }
        return TRUE;
    }

    if (NULL != m_hDb)
    {
        if (m_bTempFile || m_bAppend)
        {
            PSLOG_DATA_TYPE *hdrData = new PSLOG_DATA_TYPE;
            PSLOG_DATA_TYPE *ftrData = new PSLOG_DATA_TYPE;
            if (NULL == hdrData || NULL == ftrData)
            {
                TRACE(_T("Malloc error at '%s'\n"), _T("CPsLogFile::RemoveUntil"));
                return FALSE;
            }
            hdrData->data = new UINT8[hdrSize];
            if (NULL == hdrData->data)
            {
                TRACE(_T("Malloc error at '%s'\n"), _T("CPsLogFile::RemoveUntil"));
                delete hdrData;
                delete ftrData;
                return FALSE;
            }
            ftrData->data = new UINT8[ftrSize];
            if (NULL == ftrData->data)
            {
                TRACE(_T("Malloc error at '%s'\n"), _T("CPsLogFile::RemoveUntil"));
                delete[] hdrData->data;
                delete hdrData;
                delete ftrData;
                return FALSE;
            }
            memcpy_s(hdrData->data, hdrSize, firstHdr, hdrSize);
            hdrData->size = hdrSize;
            memcpy_s(ftrData->data, ftrSize, firstFtr, ftrSize);
            ftrData->size = ftrSize;
            return PostThreadMessage(PSLOG_DELETE_UNTIL, (WPARAM)hdrData, (LPARAM)ftrData);
        }
    }

    return TRUE;
}

BOOL CPsLogFile::RemoveAll()
{
    if (!m_bFileMode)
    {
        ClearLogs();
        return TRUE;
    }
    
    if (NULL != m_hDb)
    {
        if (m_bTempFile)
        {
            m_bDeleted = FALSE;
            return PostThreadMessage(PSLOG_DELETE_ALL, 0, 0);
        }
    }

    return TRUE;
}

BOOL CPsLogFile::GetData(PSP_MSG_INFO *psp, UINT32 curIdx, UINT32 maxIdx, BOOL bFiltered)
{
    if (NULL == psp)
    {
        return FALSE;
    }

    if (!m_bFileMode)
    {
        PSLOG_DATA_TYPE *pLog;
        POSITION pos;
        UINT32 hdrMin;
        UINT32 ftrMin;
        BOOL found = FALSE;
        for (pos = m_plPsLog.GetHeadPosition(); NULL != pos; )
        {
            pLog = (PSLOG_DATA_TYPE *)m_plPsLog.GetNext(pos);
            if (NULL == pLog)
                break;
            hdrMin = (sizeof(psp->hdr) < pLog->size - 4) ? sizeof(psp->hdr) : pLog->size - 4;
            ftrMin = (sizeof(psp->ftr) < pLog->size) ? sizeof(psp->ftr) : pLog->size;
            if (0 == memcmp(psp->hdr, &pLog->data[4], hdrMin)
                    && 0 == memcmp(&psp->ftr[sizeof(psp->ftr) - ftrMin], &pLog->data[pLog->size - ftrMin], ftrMin))
            {
                found = TRUE;
                break;
            }
        }
        if (!found || pos == m_plPsLog.GetHeadPosition())
        {
            TRACE(_T("Cannot find to get data at '%s'\n"), _T("CPsLogFile::GetData"));
            return FALSE;
        }
        if (NULL != pMainDlg)
        {
            pMainDlg->UpdatePsLogDetail(pLog->size, pLog->data);
            return TRUE;
        }
        return FALSE;
    }

    if (NULL != m_hDb)
    {
        PSLOG_GETDATA_TYPE *getData = new PSLOG_GETDATA_TYPE;
        if (NULL == getData)
        {
            TRACE(_T("Malloc error at '%s'\n"), _T("CPsLogFile::GetData"));
            return FALSE;
        }
        memcpy_s(&getData->psp, sizeof(PSP_MSG_INFO), psp, sizeof(PSP_MSG_INFO));
        getData->curIdx = curIdx;
        getData->maxIdx = maxIdx;
        getData->bFiltered = bFiltered;
        return PostThreadMessage(PSLOG_GET_DATA, 0, (LPARAM)getData);
    }

    return FALSE;
}

//////////////////////////////////////////////////////////////////////

CPsLogVector::CPsLogVector()
{
}

BOOL CPsLogVector::load(char *filename, UINT32 unitSize)
{
    if (NULL == filename || 0 == unitSize)
    {
        return FALSE;
    }

    FILE *fp = fopen(filename, "rb");
    if (NULL == fp)
    {
        // avoid error message window
        return FALSE;
    }
    fclose(fp);

    return CFileVector::load(filename, unitSize);
}

#endif // defined(PSASN1)
