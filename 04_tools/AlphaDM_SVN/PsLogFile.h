// PsLogFile.h: SQLite wrapper for PS Logs
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_PSLOGFILE_H__INCLUDED_)
#define AFX_PSLOGFILE_H__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#if defined(PSASN1) //ASN.1 For PS

#include <afxwin.h>

#define PSLOG_ADD_TAIL      (WM_USER + 501)
#define PSLOG_DELETE_UNTIL  (WM_USER + 502)
#define PSLOG_DELETE_ALL    (WM_USER + 503)
#define PSLOG_GET_DATA      (WM_USER + 504)
#define PSLOG_POST_TEXT     (WM_USER + 505)
#define PSLOG_SAVE_FILE     (WM_USER + 506)
#define PSLOG_SAVE_PCAP     (WM_USER + 507)
#define PSLOG_SAVE_PART     (WM_USER + 508)
#define PSLOG_SAVE_IP       (WM_USER + 509)

#define PSLOG_TITLE_SIZE    128

typedef struct {
    UINT32  size;
    UINT8   *data;
} PSLOG_DATA_TYPE;

typedef struct {
    UINT32  index;
    char    title[PSLOG_TITLE_SIZE];
} PSLOG_LIST_TYPE;

typedef struct {
    UINT32  hdrSize;
    UINT32  ftrSize;
    UINT8   *firstHdr;
    UINT8   *firstFtr;
    UINT8   *lastHdr;
    UINT8   *lastFtr;
} PSLOG_PART_TYPE;

typedef struct {
    PSP_MSG_INFO    psp;
    UINT32          curIdx;
    UINT32          maxIdx;
    BOOL            bFiltered;
} PSLOG_GETDATA_TYPE;

class CPsLogFile : public CWinThread
{
    DECLARE_DYNCREATE(CPsLogFile)

protected:
    void ClearLogs();
    void ClearFile();

public:
    virtual BOOL InitInstance();
    virtual int ExitInstance();
    void ClearInstance();

protected:
    DECLARE_MESSAGE_MAP()
    
protected:
    BOOL m_bFileMode;
    BOOL m_bTempFile;
    BOOL m_bDeleted;
    BOOL m_bAppend;
    CPtrList m_plPsLog;
    CString m_path;
    CString m_prefix;
    CString m_filename;
    HANDLE m_hDb;
    HANDLE m_hSema;
    
protected:
    BOOL ConvFile(void *hDb, const char *convfile);

public:
    void SetFileMode(const char *path, const char *prefix, BOOL bMode);
    void SetAppendMode(BOOL bAppend);
    void LoadFile(const char *filename, const char *convfile);
    void SaveFile(const char *filename);
    void SaveAndClear(const char *pNewFileName);
    void SavePart(const char *filename, PSLOG_PART_TYPE *partInfo);
    void SavePcap(const char *pcapfile);
    void SaveIp(const char *pcapfile);
    afx_msg void OnAddTail(WPARAM wParam, LPARAM lParam);
    afx_msg void OnDeleteUntil(WPARAM wParam, LPARAM lParam);
    afx_msg void OnDeleteAll(WPARAM wParam, LPARAM lParam);
    afx_msg void OnGetData(WPARAM wParam, LPARAM lParam);
    afx_msg void OnSaveFile(WPARAM wParam, LPARAM lParam);
    afx_msg void OnSavePart(WPARAM wParam, LPARAM lParam);
    afx_msg void OnSavePcap(WPARAM wParam, LPARAM lParam);
    afx_msg void OnSaveIp(WPARAM wParam, LPARAM lParam);
    BOOL AddTail(UINT32 dataSize, UINT8 *data);
    BOOL RemoveUntil(UINT32 hdrSize, UINT8 *firstHdr, UINT32 ftrSize, UINT8 *firstFtr);
    BOOL RemoveAll();
    BOOL GetData(PSP_MSG_INFO *psp, UINT32 curIdx, UINT32 maxIdx, BOOL bFiltered);
};

class CPsLogVector : public CFileVector
{
public:
    CPsLogVector();

public:
    BOOL load(char *filename, UINT32 unitSize);
};

#endif // defined(PSASN1)

#endif // !defined(AFX_PSLOGFILE_H__INCLUDED_)
