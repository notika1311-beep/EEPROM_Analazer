#if !defined(AFX_DLGUESTATUS_H__INCLUDED_)
#define AFX_DLGUESTATUS_H__INCLUDED_

#pragma once

#if defined(PSASN1) // ASN.1 For PS

#define MAX_UE_STATUS_PART      16
#define MAX_UE_STATUS_LINE      128
#define MAX_UE_STATUS_VAR       256
#define MAX_UE_STATUS_TEXT      256

#define MAX_VAR_NAME            48
#define MAX_VAR_FDP_STR         12
#define MAX_VAR_OUT_FMT         12
#define MAX_REFER_CNT           12
typedef struct stUeSatusVar {
        char                    name[MAX_VAR_NAME];
        char                    type;
        unsigned char           is_signed;
        char                    fdp_str[MAX_VAR_FDP_STR];
        unsigned int            fdp_num;
        int                     divider;
        char                    divider_var[MAX_VAR_NAME];
        int                     multiple;
        char                    multiple_var[MAX_VAR_NAME];
        char                    out_fmt[MAX_VAR_OUT_FMT];
        CStringArray*           text_arr;
        struct stUeStatusVar*   next;
        int                     signed_invalid;
        unsigned int            unsigned_invalid;
        int                     signed_val;
        unsigned int            unsigned_val;
        int                     signed_start;
        unsigned int            unsigned_start;
        short                   empty_chars;
        unsigned char           update;
        unsigned char           check_invalid;
        unsigned char           bler_count;
} UeStatusVar;

#define WM_UPDATE_UE_STATUS     (WM_USER + 301)
#define WM_TRIGGER_UE_STATUS    (WM_USER + 302)

#define MAX_PARAM_STR           12
typedef struct {
        char                    str[12];
        unsigned int            nVal;
        unsigned int            val1;
        unsigned int            val2;
        unsigned int            val3;
        unsigned int            val4;
} CheckUeParam;

class CDlgUeStatus : public CDlgVT100
{
    DECLARE_DYNAMIC(CDlgUeStatus)

public:
    CDlgUeStatus(CWnd* pParent = nullptr);
    virtual ~CDlgUeStatus();

    enum { IDD = CDlgVT100::IDD };

protected:
    DECLARE_MESSAGE_MAP()

public:
    virtual BOOL OnInitDialog();
    afx_msg void OnDestroy();
    afx_msg void OnBtnClear();
    afx_msg LRESULT OnUpdateUeStatus(WPARAM wParam, LPARAM lParam);
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnBtnClearBler();

protected:
    CString m_strPartName[MAX_UE_STATUS_PART];
    CStringArray m_saPart[MAX_UE_STATUS_PART];
    unsigned int m_numVar;
    CMapStringToPtr m_mapVarName;
    CMapStringToPtr m_mapFdpStr;
    UeStatusVar* m_arrVar[MAX_UE_STATUS_VAR];
    BOOL m_isUpdating;
    BOOL m_isReserved;
    BOOL m_isAvailable;

protected:
    void ClearDb();
    void AddVariable(LPCTSTR varName, CString *iniPath, int *alloc_ok);
    void LoadIni();
    void UpdateUeStatus();

public:
    BOOL IsAvailable();
    void CheckUeStatus(LPCTSTR str, UINT32 nVal, UINT32 val1, UINT32 val2, UINT32 val3, UINT32 val4);
    int GetBlerCount(UeStatusVar *pVar, void *val, int cnt);
    int GetBlerCount(LPCTSTR str, void *val, int cnt);
    int GetSignedVal(UeStatusVar *pVar, int *val, int cnt);
    int GetSignedVal(LPCTSTR str, int *val, int cnt);
    int GetUnsignedVal(UeStatusVar *pVar, unsigned int *val, int cnt);
    int GetUnsignedVal(LPCTSTR str, unsigned int *val, int cnt);

};

#endif // defined(PSASN1)

#endif // !defined(AFX_DLGUESTATUS_H__INCLUDED_)
