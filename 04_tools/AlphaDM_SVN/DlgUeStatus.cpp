// DlgUeStatus.cpp: UE Status dialog
//

#include "stdafx.h"
#include "R2D.h"
#include "R2DDlg.h"
#include "DlgUeStatus.h"

#if defined(PSASN1) //ASN.1 For PS

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define INI_FILENAME    "nb_status.ini"

extern CR2DDlg *pMainDlg;

IMPLEMENT_DYNAMIC(CDlgUeStatus, CDlgVT100)

CDlgUeStatus::CDlgUeStatus(CWnd* pParent /*=nullptr*/)
    : CDlgVT100(pParent)
{
    m_numVar = 0;
    memset(m_arrVar, 0, sizeof(m_arrVar));
    m_isUpdating = FALSE;
    m_isReserved = FALSE;
    m_isAvailable = FALSE;
}

CDlgUeStatus::~CDlgUeStatus()
{
    ClearDb();
}

BEGIN_MESSAGE_MAP(CDlgUeStatus, CDlgVT100)
    ON_WM_DESTROY()
    ON_BN_CLICKED(IDC_BTN_CLEAR, OnBtnClear)
    ON_MESSAGE(WM_UPDATE_UE_STATUS, OnUpdateUeStatus)
    ON_WM_TIMER()
    ON_BN_CLICKED(IDC_BTN_SAVE, OnBtnClearBler)
END_MESSAGE_MAP()

BOOL CDlgUeStatus::OnInitDialog()
{
    CDlgVT100::OnInitDialog();
    LoadIni();
    m_isAvailable = TRUE;
    SetWindowText(_T("UE Status"));
    GetDlgItem(IDC_BTN_SAVE)->SetWindowText(_T("BLER"));
    return TRUE;
}

void CDlgUeStatus::OnDestroy()
{
    GetWindowRect(&pMainDlg->m_wndPosUeStatus);
    CDlgVT100::OnDestroy();
}

void CDlgUeStatus::OnBtnClear()
{
    CDlgVT100::OnBtnClear();
    GetDlgItem(IDC_BTN_SAVE)->EnableWindow(FALSE);
    m_isAvailable = FALSE;
    ClearDb();
    LoadIni();
    m_isAvailable = TRUE;
}

void CDlgUeStatus::OnBtnClearBler()
{
    int v;
    unsigned char update = FALSE;
    for (v = 0; v < MAX_UE_STATUS_VAR; v++)
    {
        if (NULL != m_arrVar[v])
        {
            if (m_arrVar[v]->bler_count)
            {
                m_arrVar[v]->signed_val = INT32_MIN;
                m_arrVar[v]->unsigned_val = UINT32_MAX;
                m_arrVar[v]->signed_start = INT32_MIN;
                m_arrVar[v]->unsigned_start = UINT32_MAX;
                update = TRUE;
            }
        }
    }
    if (update)
    {
        PostMessage(WM_UPDATE_UE_STATUS, 0, 0);
    }
}

LRESULT CDlgUeStatus::OnUpdateUeStatus(WPARAM wParam, LPARAM lParam)
{
    if (m_isUpdating)
    {
        m_isReserved = TRUE;
    }
    else
    {
        m_isUpdating = TRUE;
        m_isReserved = FALSE;
        UpdateUeStatus();
        SetTimer(WM_TRIGGER_UE_STATUS, 500, NULL);
        m_isUpdating = FALSE;
    }
    return 0;
}

void CDlgUeStatus::OnTimer(UINT_PTR nIDEvent)
{
    if (WM_TRIGGER_UE_STATUS == nIDEvent)
    {
        if (m_isReserved)
        {
            PostMessage(WM_UPDATE_UE_STATUS, 1, 0);
        }
        KillTimer(WM_TRIGGER_UE_STATUS);
    }

    CDlgVT100::OnTimer(nIDEvent);
}

void CDlgUeStatus::ClearDb()
{
    int p;
    int v;
    for (v = 0; v < MAX_UE_STATUS_VAR; v++)
    {
        if (NULL != m_arrVar[v])
        {
            if (NULL != m_arrVar[v]->text_arr)
            {
                m_arrVar[v]->text_arr->RemoveAll();
                delete m_arrVar[v]->text_arr;
            }
            delete m_arrVar[v];
        }
    }
    memset(m_arrVar, 0, sizeof(m_arrVar));
    m_mapFdpStr.RemoveAll();
    m_mapVarName.RemoveAll();
    m_numVar = 0;
    for (p = 0; p < MAX_UE_STATUS_PART; p++)
    {
        m_saPart[p].RemoveAll();
        m_strPartName[p].Empty();
    }
}

void CDlgUeStatus::AddVariable(LPCTSTR varName, CString *iniPath, int *alloc_ok)
{
    int i;
    int var_ok = FALSE;
    UeStatusVar* pVar;
    UeStatusVar* pX;
    int templen;
    char temp[128];
    CString str;

    if (NULL == varName || NULL == iniPath)
        return;

    if (m_mapVarName.Lookup(varName, (void *&)pVar)) // already exists
        return;

    if (!PathFileExists(*iniPath))
        return;

    pVar = new UeStatusVar;
    if (NULL == pVar)
    {
        if (NULL != alloc_ok)
            *alloc_ok = FALSE;
        return;
    }

    memset(pVar, 0, sizeof(*pVar));
    strncpy(pVar->name, varName, (strlen(str) < MAX_VAR_NAME) ? (strlen(varName)) : (MAX_VAR_NAME - 1));

    do
    {
        GetPrivateProfileString(pVar->name, "FDP_STR", "", pVar->fdp_str, MAX_VAR_FDP_STR - 1, *iniPath);
        if (0 == strlen(pVar->fdp_str)) // mandatory
            break;
        GetPrivateProfileString(pVar->name, "FDP_NUM", "", temp, 32, *iniPath);
        if (0 == strlen(temp)) // mandatory
            break;
        pVar->fdp_num = strtoul(temp, NULL, 0);
        GetPrivateProfileString(pVar->name, "OUT_FMT", "", pVar->out_fmt, MAX_VAR_OUT_FMT - 1, *iniPath);
        if (0 == strlen(pVar->out_fmt)) // mandatory
            break;
        if ('%' != pVar->out_fmt[0])
            break;
        if (strchr(&pVar->out_fmt[1], '%')) // single format only
            break;
        i = strlen(pVar->out_fmt) - 1;
        pVar->type = pVar->out_fmt[i];
        switch (pVar->type)
        {
        case 'c': // character
            pVar->is_signed = FALSE;
            pVar->empty_chars = sprintf(temp, pVar->out_fmt, 'c');
            break;
        case 'd': case 'i': // signed decimal integer
            pVar->is_signed = TRUE;
            pVar->empty_chars = sprintf(temp, pVar->out_fmt, 0);
            break;
        case 'o': // unsigned octal integer
        case 'u': // unsigned decimal integer
        case 'x': case 'X': // unsigned hexadecimal integer
            pVar->is_signed = FALSE;
            pVar->empty_chars = sprintf(temp, pVar->out_fmt, 0);
            break;
        case 'e': case 'E': // floating-point
        case 'f': case 'F': // floating-point
        case 'g': case 'G': // floating-point
        case 'a': case 'A': // floating-point
            pVar->is_signed = TRUE;
            pVar->empty_chars = sprintf(temp, pVar->out_fmt, 3.14159265358979323846264338327950288419716939937510);
            break;
        case 's': // string
            pVar->is_signed = FALSE;
            pVar->empty_chars = sprintf(temp, pVar->out_fmt, "-");
            break;
        default:
            pVar->type = 0;
            break;
        }
        if (0 == pVar->type)
            break;
        templen = GetPrivateProfileString(pVar->name, "DIVIDE", "1", temp, 64, *iniPath);
        if ('%' == temp[0] && '%' == temp[templen - 1])
        {
            pVar->divider = 1;
            /* trailing '%' is not copied */
            strncpy(pVar->divider_var, temp, (templen < MAX_VAR_NAME) ? (templen - 1) : (MAX_VAR_NAME - 1));
        }
        else
        {
            pVar->divider = atoi(temp);
            if (pVar->divider <= 0)
                pVar->divider = 1;
            pVar->divider_var[0] = '\0';
        }
        templen = GetPrivateProfileString(pVar->name, "MULTIPLY", "1", temp, 64, *iniPath);
        if ('%' == temp[0] && '%' == temp[templen - 1])
        {
            pVar->multiple = 1;
            /* trailing '%' is not copied */
            strncpy(pVar->multiple_var, temp, (templen < MAX_VAR_NAME) ? (templen - 1) : (MAX_VAR_NAME - 1));
        }
        else
        {
            pVar->multiple = atoi(temp);
            pVar->multiple_var[0] = '\0';
        }
        GetPrivateProfileString(pVar->name, "INVALID", "", temp, 32, *iniPath);
        if (0 < strlen(temp))
        {
            if (pVar->is_signed)
            {
                pVar->signed_invalid = atoi(temp);
                pVar->check_invalid = TRUE;
            }
            else
            {
                pVar->unsigned_invalid = strtoul(temp, NULL, 10);
                pVar->check_invalid = TRUE;
            }
        }
        else
        {
            pVar->check_invalid = FALSE;
        }
        if ('s' == pVar->type)
        {
            pVar->text_arr = new CStringArray;
            if (NULL == pVar->text_arr)
            {
                if (NULL != alloc_ok)
                    *alloc_ok = FALSE;
                break;
            }
            pVar->text_arr->RemoveAll();
            for (i = 0; i < MAX_UE_STATUS_TEXT; i++)
            {
                str.Format("TEXT_%d", i);
                GetPrivateProfileString(pVar->name, str, "", temp, sizeof(temp) - 1, *iniPath);
                if (0 == strlen(temp))
                    break;
                pVar->text_arr->SetAtGrow(i, temp);
            }
        }
        else
        {
            GetPrivateProfileString(pVar->name, "BLER_COUNT", "", temp, 64, *iniPath);
            if (0 != _stricmp(temp, "YES") && 0 != _stricmp(temp, "TRUE") && 0 != _stricmp(temp, "1"))
            {
                pVar->bler_count = FALSE;
            }
            else
            {
                pVar->bler_count = TRUE;
                GetDlgItem(IDC_BTN_SAVE)->EnableWindow(TRUE);
            }
            pVar->text_arr = NULL;
        }
        GetPrivateProfileString(pVar->name, "UPDATE", "", temp, 64, *iniPath);
        if (0 != _stricmp(temp, "YES") && 0 != _stricmp(temp, "TRUE") && 0 != _stricmp(temp, "1"))
            pVar->update = FALSE;
        else
            pVar->update = TRUE;
        GetPrivateProfileString(pVar->name, "INITIAL", "", temp, 32, *iniPath);
        if (0 < strlen(temp))
        {
            if (pVar->is_signed)
            {
                pVar->signed_val = atoi(temp);
                pVar->unsigned_val = (unsigned int)pVar->signed_val;
            }
            else
            {
                pVar->unsigned_val = strtoul(temp, NULL, 10);
                pVar->signed_val = (int)pVar->unsigned_val;
            }
        }
        else
        {
            pVar->signed_val = INT32_MIN;
            pVar->unsigned_val = UINT32_MAX;
        }
        pVar->signed_start = INT32_MIN;
        pVar->unsigned_start = UINT32_MAX;
        m_mapVarName.SetAt(pVar->name, pVar);
        if (m_mapFdpStr.Lookup(pVar->fdp_str, (void *&)pX))
        {
            while (NULL != pX->next)
                pX = (UeStatusVar *)pX->next;
            pX->next = (struct stUeStatusVar *)pVar;
            pVar->next = NULL;
        }
        else
        {
            m_mapFdpStr.SetAt(pVar->fdp_str, pVar);
            pVar->next = NULL;
        }
        var_ok = TRUE;
    }
    while (0);

    if (var_ok)
    {
        if (NULL != pVar->text_arr)
            pVar->text_arr->FreeExtra();
        m_arrVar[m_numVar] = pVar;
        m_numVar++;
        if ('%' == pVar->multiple_var[0])
            AddVariable(&pVar->multiple_var[1], iniPath, alloc_ok);
        if ('%' == pVar->divider_var[0])
            AddVariable(&pVar->divider_var[1], iniPath, alloc_ok);
    }
    else
    {
        if (NULL != pVar->text_arr)
            delete pVar->text_arr;
        delete pVar;
    }
}

void CDlgUeStatus::LoadIni()
{
    int i;
    CString iniPath;
    CString str;
    int part;
    int line;
    int datalen;
    int tokenpos;
    int alloc_ok = TRUE;
    CString partName;
    char varName[MAX_VAR_NAME];
    char data[256];

    iniPath = pMainDlg->m_appPath + INI_FILENAME;
    if (!PathFileExists(iniPath))
        return;

    for (part = 0; part < MAX_UE_STATUS_PART; part++)
    {
        str.Format("PART_%d", part);
        datalen = GetPrivateProfileString("NB_STATUS_MAIN", str, "", data, 128, iniPath);
        if (0 < datalen)
        {
            m_strPartName[part] = data;
            if ('%' == data[0] && '%' == data[datalen - 1])
            {
                GetPrivateProfileString(m_strPartName[part].Mid(1, datalen - 2), "DISPLAY", "", data, 64, iniPath);
                if (0 != _stricmp(data, "YES") && 0 != _stricmp(data, "TRUE") && 0 != _stricmp(data, "1"))
                {
                    m_strPartName[part] = _T("");
                }
            }
        }
        else
        {
            m_strPartName[part] = _T("");
        }
    }

    m_numVar = 0;
    m_mapVarName.RemoveAll();
    m_mapFdpStr.RemoveAll();
    for (part = 0; part < MAX_UE_STATUS_PART && alloc_ok; part++)
    {
        m_saPart[part].RemoveAll();
        if (m_strPartName[part].IsEmpty())
            continue;
        if (_T("%") != m_strPartName[part].Left(1) || _T("%") != m_strPartName[part].Right(1))
            continue;
        for (line = 0; line < MAX_UE_STATUS_LINE && alloc_ok; line++)
        {
            str.Format("LINE_%d", line);
            partName = m_strPartName[part];
            datalen = GetPrivateProfileString(partName.Trim(_T('%')), str, "%%EMPTY_LINE%%", data, sizeof(data) - 1, iniPath);
            if (0 == strcmp(data, "%%EMPTY_LINE%%"))
                break;
            m_saPart[part].SetAtGrow(line, data);
            if (0 < datalen && m_numVar <= MAX_UE_STATUS_VAR)
            {
                tokenpos = 0;
                for (i = 0; i < datalen && m_numVar <= MAX_UE_STATUS_VAR && alloc_ok; i++)
                {
                    if ('%' != data[i])
                        continue;
                    if (0 == tokenpos) // token start
                    {
                        tokenpos = i + 1;
                    }
                    else // token end
                    {
                        if (tokenpos < i)
                        {
                            memset(varName, 0, sizeof(varName));
                            strncpy(varName, &data[tokenpos], ((i - tokenpos) < MAX_VAR_NAME) ? (i - tokenpos) : (MAX_VAR_NAME - 1));
                            AddVariable(varName, &iniPath, &alloc_ok);
                        }
                        tokenpos = 0;
                    }
                }
            }
        } // end of for loop (line)
        m_saPart[part].FreeExtra();
    } // end of for loop (part)
}

BOOL CDlgUeStatus::IsAvailable()
{
    return (m_isAvailable && 0 < m_numVar) ? TRUE : FALSE;
}

void CDlgUeStatus::CheckUeStatus(LPCTSTR str, UINT32 nVal, UINT32 val1, UINT32 val2, UINT32 val3, UINT32 val4)
{
    UeStatusVar* pVar;
    unsigned char update = FALSE;

    if (NULL == str || 0 == nVal)
        return;

    if (!m_isAvailable || 0 == m_numVar)
        return;

    if (!m_mapFdpStr.Lookup(str, (void *&)pVar))
        return;

    for (; NULL != pVar; pVar = (UeStatusVar *)pVar->next)
    {
        if (nVal < pVar->fdp_num)
            continue;

        switch (pVar->fdp_num)
        {
        case 1:
            pVar->unsigned_val = val1;
            pVar->signed_val = (int)val1;
            break;
        case 2:
            pVar->unsigned_val = val2;
            pVar->signed_val = (int)val2;
            break;
        case 3:
            pVar->unsigned_val = val3;
            pVar->signed_val = (int)val3;
            break;
        case 4:
            pVar->unsigned_val = val4;
            pVar->signed_val = (int)val4;
            break;
        default:
            continue;
        }

        if (pVar->bler_count)
        {
            if (pVar->is_signed)
            {
                if ((INT32_MIN == pVar->signed_start && UINT32_MAX == pVar->unsigned_start) ||
                    (pVar->signed_val < pVar->signed_start))
                {
                    pVar->unsigned_start = pVar->unsigned_val;
                    pVar->signed_start = pVar->signed_val;
                }
            }
            else
            {
                if ((INT32_MIN == pVar->signed_start && UINT32_MAX == pVar->unsigned_start) ||
                    (pVar->unsigned_val < pVar->unsigned_start))
                {
                    pVar->unsigned_start = pVar->unsigned_val;
                    pVar->signed_start = pVar->signed_val;
                }
            }
        }

        if (pVar->update)
            update = TRUE;
    }

    if (update)
    {
        PostMessage(WM_UPDATE_UE_STATUS, 0, 0);
    }
}

void CDlgUeStatus::UpdateUeStatus()
{
    int part;
    int line;
    int i;
    int y = 1;
    char* ptr;
    char* buff;
    char token[MAX_VAR_NAME];
    int tokenpos;
    CString line_str;
    UeStatusVar* pVar;
    char temp[16];
    int divider;
    int multiple;

    if (!IsWindowVisible())
        return;

    buff = new char[2000];
    if (NULL == buff)
        return;

    ptr = &buff[0];
    ptr += sprintf(ptr, "\x1B[2J"); // clear

    for (part = 0; part < MAX_UE_STATUS_PART; part++)
    {
        if (m_strPartName[part].IsEmpty())
            continue;
        ptr += sprintf(ptr, "\x1B[s"); // push position
        if (_T("%") == m_strPartName[part].Left(1) && _T("%") == m_strPartName[part].Right(1))
        {
            for (line = 0; line < m_saPart[part].GetCount() && line < MAX_UE_STATUS_LINE; line++)
            {
                line_str = m_saPart[part].GetAt(line);
                { // check "^[y;xH" 
                    int _x, _y;
                    int _sy, _sx;
                    int _ey, _ex;
                    CString _ty, _tx;
                    CString _t;
                    do
                    {
                        _x = 0;
                        _y = 0;
                        if ('^' != line_str.GetAt(0))
                            break;
                        if ('[' != line_str.GetAt(1))
                            break;
                        _sy = 2;
                        _ey = line_str.Find(';', _sy);
                        if (_ey < 0)
                            break;
                        _sx = _ey + 1;
                        _ex = line_str.Find('H', _sx);
                        if (_ex < 0)
                            break;
                        _ty = line_str.Mid(_sy, _ey - _sy);
                        _t = _ty;
                        _t.Trim(_T("0123456789"));
                        if (!_t.IsEmpty())
                            break;
                        _tx = line_str.Mid(_sx, _ex - _sx);
                        _t = _tx;
                        _t.Trim(_T("0123456789"));
                        if (!_t.IsEmpty())
                            break;
                        _y = atoi((LPCTSTR)_ty);
                        _x = atoi((LPCTSTR)_tx);
                    }
                    while (0);
                    if (0 < _x && 0 < _y)
                    {
                        ptr += sprintf(ptr, "\x1B[%d;%dH", _y, _x); // goto y and x
                        y = _y + 1;
                        line_str = line_str.Mid(_ex + 1);
                    }
                    else
                    {
                        ptr += sprintf(ptr, "\x1B[%d;1H", y); // goto y and x(=1)
                        y++;
                    }
                }
                tokenpos = 0;
                for (i = 0; i < line_str.GetLength(); i++)
                {
                    if (0 == tokenpos)
                    {
                        *ptr = line_str.GetAt(i);
                        if ('%' == *ptr)
                            tokenpos = i + 1;
                        else
                            ptr++;
                    }
                    else
                    {
                        token[i - tokenpos] = line_str.GetAt(i);
                        if ('%' == token[i - tokenpos])
                        {
                            if (tokenpos < i)
                            {
                                token[i - tokenpos] = '\0';
                                if (m_mapVarName.Lookup(token, (void *&)pVar))
                                {
                                    switch (pVar->type)
                                    {
                                    case 'd': case 'i': // signed decimal integer
                                        if ((INT32_MIN == pVar->signed_val && UINT32_MAX == pVar->unsigned_val) ||
                                            (pVar->check_invalid && pVar->signed_invalid == pVar->signed_val))
                                        {
                                            sprintf(temp, "%%%s%ds", (strchr(pVar->out_fmt, '-')) ? "-" : "", pVar->empty_chars);
                                            ptr += sprintf(ptr, temp, "-");
                                        }
                                        else
                                        {
                                            if ('%' == pVar->multiple_var[0])
                                            {
                                                if (0 != GetSignedVal(&pVar->multiple_var[1], &multiple, 0))
                                                {
                                                    multiple = 1;
                                                }
                                            }
                                            else
                                            {
                                                multiple = pVar->multiple;
                                            }
                                            if ('%' == pVar->divider_var[0])
                                            {
                                                if (0 != GetSignedVal(&pVar->divider_var[1], &divider, 0))
                                                {
                                                    divider = 0;
                                                }
                                            }
                                            else
                                            {
                                                divider = pVar->divider;
                                            }
                                            if (0 == divider || 1 == divider)
                                            {
                                                if (!pVar->bler_count)
                                                    ptr += sprintf(ptr, pVar->out_fmt, pVar->signed_val * multiple);
                                                else
                                                    ptr += sprintf(ptr, pVar->out_fmt, (pVar->signed_val - pVar->signed_start));
                                            }
                                            else
                                            {
                                                if (!pVar->bler_count)
                                                    ptr += sprintf(ptr, pVar->out_fmt, (int)((double)pVar->signed_val * multiple / divider));
                                                else
                                                    ptr += sprintf(ptr, pVar->out_fmt, (int)((double)(pVar->signed_val - pVar->signed_start) * multiple / divider));
                                            }
                                        }
                                        break;
                                    case 'c': // character
                                    case 'o': // unsigned octal integer
                                    case 'u': // unsigned decimal integer
                                    case 'x': case 'X': // unsigned hexadecimal integer
                                        if ((INT32_MIN == pVar->signed_val && UINT32_MAX == pVar->unsigned_val) ||
                                            (pVar->check_invalid && pVar->unsigned_invalid == pVar->unsigned_val))
                                        {
                                            sprintf(temp, "%%%s%ds", (strchr(pVar->out_fmt, '-')) ? "-" : "", pVar->empty_chars);
                                            ptr += sprintf(ptr, temp, "-");
                                        }
                                        else
                                        {
                                            if ('%' == pVar->multiple_var[0])
                                            {
                                                if (0 != GetSignedVal(&pVar->multiple_var[1], &multiple, 0))
                                                {
                                                    multiple = 1;
                                                }
                                            }
                                            else
                                            {
                                                multiple = pVar->multiple;
                                            }
                                            if ('%' == pVar->divider_var[0])
                                            {
                                                if (0 != GetSignedVal(&pVar->divider_var[1], &divider, 0))
                                                {
                                                    divider = 0;
                                                }
                                            }
                                            else
                                            {
                                                divider = pVar->divider;
                                            }
                                            if (0 == divider || 1 == divider)
                                            {
                                                if (!pVar->bler_count)
                                                    ptr += sprintf(ptr, pVar->out_fmt, pVar->unsigned_val * multiple);
                                                else
                                                    ptr += sprintf(ptr, pVar->out_fmt, (pVar->unsigned_val - pVar->unsigned_start) * multiple);
                                            }
                                            else
                                            {
                                                if (!pVar->bler_count)
                                                    ptr += sprintf(ptr, pVar->out_fmt, (unsigned int)((double)pVar->unsigned_val * multiple / divider));
                                                else
                                                    ptr += sprintf(ptr, pVar->out_fmt, (unsigned int)((double)(pVar->unsigned_val - pVar->unsigned_start) * multiple / divider));
                                            }
                                        }
                                        break;
                                    case 'e': case 'E': // floating-point
                                    case 'f': case 'F': // floating-point
                                    case 'g': case 'G': // floating-point
                                    case 'a': case 'A': // floating-point
                                        if ((INT32_MIN == pVar->signed_val && UINT32_MAX == pVar->unsigned_val) ||
                                            (pVar->check_invalid && pVar->signed_invalid == pVar->signed_val))
                                        {
                                            sprintf(temp, "%%%s%ds", (strchr(pVar->out_fmt, '-')) ? "-" : "", pVar->empty_chars);
                                            ptr += sprintf(ptr, temp, "-");
                                        }
                                        else
                                        {
                                            if ('%' == pVar->multiple_var[0])
                                            {
                                                if (0 != GetSignedVal(&pVar->multiple_var[1], &multiple, 0))
                                                {
                                                    multiple = 1;
                                                }
                                            }
                                            else
                                            {
                                                multiple = pVar->multiple;
                                            }
                                            if ('%' == pVar->divider_var[0])
                                            {
                                                if (0 != GetSignedVal(&pVar->divider_var[1], &divider, 0))
                                                {
                                                    divider = 0;
                                                }
                                            }
                                            else
                                            {
                                                divider = pVar->divider;
                                            }
                                            if (0 == divider)
                                            {
                                                sprintf(temp, "%%%s%ds", (strchr(pVar->out_fmt, '-')) ? "-" : "", pVar->empty_chars);
                                                ptr += sprintf(ptr, temp, "-");
                                            }
                                            else if (!pVar->bler_count)
                                            {
                                                ptr += sprintf(ptr, pVar->out_fmt, (double)pVar->signed_val * multiple / divider);
                                            }
                                            else
                                            {
                                                ptr += sprintf(ptr, pVar->out_fmt, (double)(pVar->signed_val - pVar->signed_start) * multiple / divider);
                                            }
                                        }
                                        break;
                                    case 's': // string
                                        if (INT32_MIN == pVar->signed_val && UINT32_MAX == pVar->unsigned_val)
                                        {
                                            sprintf(temp, "%%%s%ds", (strchr(pVar->out_fmt, '-')) ? "-" : "", pVar->empty_chars);
                                            ptr += sprintf(ptr, temp, "-");
                                        }
                                        else
                                        {
                                            if (NULL != pVar->text_arr && pVar->unsigned_val < (unsigned int)pVar->text_arr->GetCount())
                                            {
                                                ptr += sprintf(ptr, pVar->out_fmt, (LPCTSTR)pVar->text_arr->GetAt(pVar->unsigned_val));
                                            }
                                            else
                                            {
                                                sprintf(temp, "?%u?", pVar->unsigned_val);
                                                ptr += sprintf(ptr, pVar->out_fmt, temp);
                                            }
                                            
                                        }
                                        break;
                                    default:
                                        ptr += sprintf(ptr, "%%%s%%", token);
                                        break;
                                    }
                                }
                                else
                                {
                                    ptr += sprintf(ptr, "%%%s%%", token);
                                }
                            }
                            else
                            {
                                *ptr++ = '%';
                            }
                            token[0] = '\0';
                            tokenpos = 0;
                        }
                    }
                }
                if (0 < strlen(token))
                {
                    ptr += sprintf(ptr, "%s", token);
                }
            }
        }
        else
        {
            ptr += sprintf(ptr, "\x1B[%d;1H", y++); // goto y and x(=1)
            ptr += sprintf(ptr, "%s", (LPCTSTR)m_strPartName[part]);
        }
        ptr += sprintf(ptr, "\x1B[u"); // pop position
        ParseVT100(buff, ptr - buff);
#if 0
        for (unsigned int i = 0; i < ptr - buff; i+=16)
        {
            TRACE("%04X : %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X\n", i,
                buff[i + 0], buff[i + 1], buff[i + 2], buff[i + 3], buff[i + 4], buff[i + 5], buff[i + 6], buff[i + 7],
                buff[i + 8], buff[i + 9], buff[i + 10], buff[i + 11], buff[i + 12], buff[i + 13], buff[i + 14], buff[i + 15]);
        }
#endif
    }

    delete buff;
}

int CDlgUeStatus::GetBlerCount(UeStatusVar *pVar, void *val, int cnt)
{
    if (NULL == pVar || NULL == val || MAX_REFER_CNT <= cnt)
        return -1;

    if (pVar->bler_count)
    {
        if (pVar->is_signed)
        {
            if ((INT32_MIN == pVar->signed_start && UINT32_MAX == pVar->unsigned_start) ||
                (pVar->signed_val < pVar->signed_start))
                return -11;
            else
                *((int *)val) = (pVar->signed_val - pVar->signed_start);
        }
        else
        {
            if ((INT32_MIN == pVar->signed_start && UINT32_MAX == pVar->unsigned_start) ||
                (pVar->unsigned_val < pVar->unsigned_start))
                return -21;
            else
                *((unsigned int *)val) = (pVar->unsigned_val - pVar->unsigned_start);
        }
    }
    else
    {
        if (pVar->is_signed)
            return GetSignedVal(pVar, (int *)val, cnt + 1);
        else
            return GetUnsignedVal(pVar, (unsigned int *)val, cnt + 1);
    }

    return 0;
}

int CDlgUeStatus::GetBlerCount(LPCTSTR str, void *val, int cnt)
{
    UeStatusVar *pVar;
    if (NULL == str || NULL == val || MAX_REFER_CNT <= cnt)
        return -1;
    if (m_mapVarName.Lookup(str, (void *&)pVar))
        return GetBlerCount(pVar, val, cnt);
    return -111;
}

int CDlgUeStatus::GetSignedVal(UeStatusVar *pVar, int *val, int cnt)
{
    if (NULL == pVar || NULL == val || MAX_REFER_CNT <= cnt)
        return -1;

    if (pVar->bler_count)
    {
        return GetBlerCount(pVar, val, cnt + 1);
    }
    else
    {
        if (pVar->is_signed)
        {
            if ((INT32_MIN == pVar->signed_val && UINT32_MAX == pVar->unsigned_val) ||
                (pVar->check_invalid && pVar->signed_invalid == pVar->signed_val))
                return -61;
            else
                *val = pVar->signed_val;
        }
        else
        {
            if ((INT32_MIN == pVar->signed_val && UINT32_MAX == pVar->unsigned_val) ||
                (pVar->check_invalid && pVar->unsigned_invalid == pVar->unsigned_val))
                return -71;
            else
                *val = (int)pVar->unsigned_val;
        }
    }

    return 0;
}

int CDlgUeStatus::GetSignedVal(LPCTSTR str, int *val, int cnt)
{
    UeStatusVar *pVar;
    if (NULL == str || NULL == val || MAX_REFER_CNT <= cnt)
        return -1;
    if (m_mapVarName.Lookup(str, (void *&)pVar))
        return GetSignedVal(pVar, val, cnt);
    return -111;
}

int CDlgUeStatus::GetUnsignedVal(UeStatusVar *pVar, unsigned int *val, int cnt)
{
    if (NULL == pVar || NULL == val || MAX_REFER_CNT <= cnt)
        return -1;

    if (pVar->bler_count)
    {
        return GetBlerCount(pVar, val, cnt + 1);
    }
    else
    {
        if (pVar->is_signed)
        {
            if ((INT32_MIN == pVar->signed_val && UINT32_MAX == pVar->unsigned_val) ||
                (pVar->check_invalid && pVar->signed_invalid == pVar->signed_val))
                return -61;
            else
                *val = (unsigned int)pVar->signed_val;
        }
        else
        {
            if ((INT32_MIN == pVar->signed_val && UINT32_MAX == pVar->unsigned_val) ||
                (pVar->check_invalid && pVar->unsigned_invalid == pVar->unsigned_val))
                return -71;
            else
                *val = pVar->unsigned_val;
        }
    }

    return 0;
}

int CDlgUeStatus::GetUnsignedVal(LPCTSTR str, unsigned int *val, int cnt)
{
    UeStatusVar *pVar;
    if (NULL == str || NULL == val || MAX_REFER_CNT <= cnt)
        return -1;
    if (m_mapVarName.Lookup(str, (void *&)pVar))
        return GetUnsignedVal(pVar, val, cnt);
    return -111;
}


#endif // defined(PSASN1)
