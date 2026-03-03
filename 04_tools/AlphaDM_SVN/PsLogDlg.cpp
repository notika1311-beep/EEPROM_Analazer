// PsLogDlg.cpp: Dialog to view PS logs
//

#include "stdafx.h"
#include <strsafe.h>
#include "R2D.h"
#include "R2DDlg.h"
#include "ListCtrlEx.h"
#include "PsLogFile.h"
#include "PsLogDlg.h"

#if defined(PSASN1) //ASN.1 For PS
#include "./PS/pslogapi.h"

extern CR2DDlg *pMainDlg;

IMPLEMENT_DYNAMIC(CPsLogDlg, CDialog)

CPsLogDlg::CPsLogDlg(CWnd* pParent /*=nullptr*/)
    : CDialog(IDD_DLG_PSLOG, pParent)
{
    m_filterMode = ShowAll;
#if !defined(PSLIGHT)
    m_strTextMatch = _T("");
#endif
    m_iLastFocus = -1;
    m_bFwTime = FALSE;
}

CPsLogDlg::~CPsLogDlg()
{
}

void CPsLogDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
#if !defined(PSLIGHT)
    DDX_Radio(pDX, IDC_RADIO_SHOWALL, m_filterMode);
    DDX_Control(pDX, IDC_RADIO_SHOWALL, m_rdoShowAll);
    DDX_Control(pDX, IDC_RADIO_ONLYAIR, m_rdoOnlyAir);
    DDX_Control(pDX, IDC_RADIO_TEXTMATCH, m_rdoTextMatch);
    DDX_Text(pDX, IDC_EDIT_TEXTMATCH, m_strTextMatch);
    DDX_Control(pDX, IDC_EDIT_TEXTMATCH, m_edtTextMatch);
    DDX_Check(pDX, IDC_CHECK_FWTIME, m_bFwTime);
    DDX_Control(pDX, IDC_CHECK_SCROLL_PS, m_chkScrollPs);
    DDX_Control(pDX, IDC_PROGRESS_PSLOG, m_prgFilter);
#endif
    DDX_Control(pDX, IDC_LIST_PSLOG, m_lstPsLog);
    DDX_Control(pDX, IDC_SPLIT_BAR_PS, m_splitBar);
    DDX_Control(pDX, IDC_EDIT_PSDETAIL, m_edtPsDetail);
}


BEGIN_MESSAGE_MAP(CPsLogDlg, CDialog)
#if !defined(PSLIGHT)
    ON_CONTROL_RANGE(BN_CLICKED, IDC_RADIO_SHOWALL, IDC_RADIO_TEXTMATCH, &CPsLogDlg::OnBnClickedRadioFilter)
    ON_BN_CLICKED(IDC_CHECK_FWTIME, &CPsLogDlg::OnBnClickedCheckFwtime)
    ON_BN_CLICKED(IDC_BUTTON_CLEAR_PS, &CPsLogDlg::OnBnClickedButtonClearPs)
    ON_BN_CLICKED(IDC_CHECK_SCROLL_PS, &CPsLogDlg::OnBnClickedCheckScrollPs)
    ON_BN_CLICKED(IDC_BUTTON_SAVE_AIR, &CPsLogDlg::OnBnClickedButtonSaveAir)
    ON_BN_CLICKED(IDC_BUTTON_SAVE_IP, &CPsLogDlg::OnBnClickedButtonSaveIp)
#endif
    ON_WM_MOUSEMOVE()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_SIZE()
    ON_WM_SHOWWINDOW()
    ON_NOTIFY(LVN_GETDISPINFO, IDC_LIST_PSLOG, &CPsLogDlg::OnGetdispinfoListPslog)
    ON_WM_TIMER()
    ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_PSLOG, &CPsLogDlg::OnItemchangedListPslog)
    ON_NOTIFY(NM_CLICK, IDC_LIST_PSLOG, &CPsLogDlg::OnClickListPslog)
    ON_NOTIFY(NM_DBLCLK, IDC_LIST_PSLOG, &CPsLogDlg::OnDblclkListPslog)
    ON_MESSAGE(PSLOG_POST_TEXT, OnPostText)
    ON_WM_CTLCOLOR()
END_MESSAGE_MAP()


BOOL CPsLogDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    m_nWndWidth = 0;
    m_bLBtnDown = FALSE;

#if !defined(PSLIGHT)
    if (pMainDlg)
    {
        // initialize button state
        if (pMainDlg->m_bAutoScroll)
            m_chkScrollPs.SetCheck(BST_CHECKED);
        else
            m_chkScrollPs.SetCheck(BST_UNCHECKED);
    }

    m_prgFilter.SetRange(0, 100);
    m_prgFilter.ShowWindow(SW_HIDE);
#else
    GetDlgItem(IDC_RADIO_SHOWALL)->ShowWindow(SW_HIDE);
    GetDlgItem(IDC_RADIO_ONLYAIR)->ShowWindow(SW_HIDE);
    GetDlgItem(IDC_RADIO_TEXTMATCH)->ShowWindow(SW_HIDE);
    GetDlgItem(IDC_EDIT_TEXTMATCH)->ShowWindow(SW_HIDE);
    GetDlgItem(IDC_CHECK_FWTIME)->ShowWindow(SW_HIDE);
    GetDlgItem(IDC_BUTTON_CLEAR_PS)->ShowWindow(SW_HIDE);
    GetDlgItem(IDC_CHECK_SCROLL_PS)->ShowWindow(SW_HIDE);
    GetDlgItem(IDC_BUTTON_SAVE_AIR)->ShowWindow(SW_HIDE);
    GetDlgItem(IDC_BUTTON_SAVE_IP)->ShowWindow(SW_HIDE);
    GetDlgItem(IDC_PROGRESS_PSLOG)->ShowWindow(SW_HIDE);
#endif

    ListView_SetExtendedListViewStyle(m_lstPsLog.m_hWnd, LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
    m_lstPsLog.SetColorMode(LM_PSP, NULL);
    m_lstPsLog.InsertColumn(0, "No", LVCFMT_LEFT, 40);
    m_lstPsLog.InsertColumn(1, "Time", LVCFMT_LEFT, 40);
    m_lstPsLog.InsertColumn(2, "PS Log", LVCFMT_LEFT, 480);

    m_blackColor = RGB(0, 0, 0);                    // black color
    m_whiteColor = RGB(255, 255, 255);              // white color
    m_blackBrush.CreateSolidBrush(m_blackColor);    // black background
    m_whiteBrush.CreateSolidBrush(m_whiteColor);    // white background

    return TRUE;  // return TRUE unless you set the focus to a control
}


BOOL CPsLogDlg::PreTranslateMessage(MSG* pMsg)
{
    if (WM_KEYDOWN == pMsg->message)
    {
        if (&m_lstPsLog == GetFocus())
        {
            if (VK_RETURN == pMsg->wParam)
            {
                if (NULL != pMainDlg)
                {
                    pMainDlg->RequestPsLogDetail(m_iLastFocus);
                }
                return TRUE;
            }
            else if ('C' == pMsg->wParam)
            {
                if (GetAsyncKeyState (VK_CONTROL))
                {
                    Copy();
                    return TRUE;
                }
            }
            else if ('G' == pMsg->wParam)
            {
                if (GetAsyncKeyState (VK_CONTROL))
                {
                    pMainDlg->OnBtnGoto();
                    return TRUE;
                }
            }
        }
#if !defined(PSLIGHT)
        else if (&m_edtTextMatch == GetFocus())
        {
            if (VK_RETURN == pMsg->wParam)
            {
                // text match entered
                m_rdoShowAll.SetCheck(BST_UNCHECKED);
                m_rdoOnlyAir.SetCheck(BST_UNCHECKED);
                m_rdoTextMatch.SetCheck(BST_CHECKED);
                OnBnClickedRadioFilter(IDC_RADIO_TEXTMATCH);
                return TRUE;
            }
        }
#endif
    }

    return CDialog::PreTranslateMessage(pMsg);
}


void CPsLogDlg::Copy()
{
    static const char *format[] = {"%-7s\t", "%s ", "%s"};
    POSITION    pos;    
    UINT        j, idx;
    CListCtrl   *pList;
    char        *str, *ptr;

    pList = &m_lstPsLog;

    if (pList->GetSelectedCount() == 0)
    {
        return;
    }

    pos = pList->GetFirstSelectedItemPosition();

    if (pos == NULL)
    {
        return;
    }

    str = (char*)malloc(pList->GetSelectedCount() * (PSP_MSG_SIZE+8+32));

    if (!str)
    {
        AfxMessageBox("Memory allocation failed !!");
        return;
    }

    ptr = str;

    while (pos != NULL)
    {
        idx = pList->GetNextSelectedItem(pos);
        
        for (j = 0; j < 3; j++)
        {
            ptr += sprintf(ptr, format[j], pList->GetItemText(idx, j));
        }
        ptr += sprintf(ptr, "\r\n");
    }

    if (NULL != pMainDlg)
    {
        pMainDlg->ToClipboard(str);
    }

    free (str);
}


#if !defined(PSLIGHT)
void CPsLogDlg::EnableFilterControl(BOOL bEnable)
{
    m_rdoShowAll.EnableWindow(bEnable);
    m_rdoOnlyAir.EnableWindow(bEnable);
    m_rdoTextMatch.EnableWindow(bEnable);
    m_edtTextMatch.EnableWindow(bEnable);
}

void CPsLogDlg::PrepareTextMatch()
{
    m_saOrTexts.RemoveAll();
    m_saAndTexts.RemoveAll();
    m_saNotTexts.RemoveAll();
    
    int curPos;
    CString strMatch;
    CString strToken;
    CString strDelim;
    
    // exclude unwanted characters
    for (curPos = 0; _T("") != m_strTextMatch; )
    {
        strToken = m_strTextMatch.Tokenize(_T("`\"'\\"), curPos);
        if (_T("") == strToken)
            break;
        strMatch += strToken;
    }
    
    if (0 <= strMatch.Find(_T(';')))
        strDelim = _T(";");
    else
        strDelim = _T(" ");
    
    // change to thext match filter
    for (curPos = 0; _T("") != strMatch; )
    {
        strToken = strMatch.Tokenize(strDelim, curPos);
        if (_T("") == strToken)
            break;
        strToken.MakeLower(); // ignore case
        switch (strToken[0])
        {
        default:
            m_saOrTexts.Add(strToken);
            break;
        case _T('+'):
            m_saAndTexts.Add(strToken.Mid(1));
            break;
        case _T('-'):
            m_saNotTexts.Add(strToken.Mid(1));
            break;
        }
    }
}
#endif

BOOL CPsLogDlg::CheckFilter(char *str)
{
#if !defined(PSLIGHT)
    switch (m_filterMode)
    {
    case ShowAll:
        return TRUE;
    case OnlyAir:
        if (PSLOG_TYPE_RRC == str[PSLOG_TYPE_POS] 
                || PSLOG_TYPE_NAS == str[PSLOG_TYPE_POS]
                || PSLOG_TYPE_IP == str[PSLOG_TYPE_POS])
            return TRUE;
        return FALSE;
    case TextMatch:
        if (m_strTextMatch.IsEmpty())
            return TRUE;
        if (0 == m_saOrTexts.GetCount() 
                && 0 == m_saAndTexts.GetCount() 
                && 0 == m_saNotTexts.GetCount())
            return TRUE;
        break; // check text match below
    default:
        return FALSE;
    }

    // check text match
    CString strTest = str;
    strTest.MakeLower(); // ignore case
    for (int i = 0; i < m_saNotTexts.GetCount(); i++)
    {
        if (0 <= strTest.Find(m_saNotTexts.GetAt(i)))
            return FALSE;
    }
    for (int i = 0; i < m_saAndTexts.GetCount(); i++)
    {
        if (strTest.Find(m_saAndTexts.GetAt(i)) < 0)
            return FALSE;
    }
    if (0 == m_saOrTexts.GetCount())
        return TRUE;
    for (int i = 0; i < m_saOrTexts.GetCount(); i++)
    {
        if (0 <= strTest.Find(m_saOrTexts.GetAt(i)))
            return TRUE;
    }
#else
    switch (m_filterMode)
    {
    case OnlyAir:
        if (PSLOG_TYPE_RRC == str[PSLOG_TYPE_POS] 
                || PSLOG_TYPE_NAS == str[PSLOG_TYPE_POS]
                || PSLOG_TYPE_IP == str[PSLOG_TYPE_POS])
            return TRUE;
        return FALSE;
    }
#endif
    return FALSE;
}

#if !defined(PSLIGHT)
void CPsLogDlg::OnBnClickedRadioFilter(UINT id)
{
    if (pMainDlg)
    {
        int prevMode = m_filterMode;
        CString prevText = m_strTextMatch;
        PSP_MSG_INFO psp;
        UpdateData(TRUE); // update variables
        switch (m_filterMode)
        {
        default:
        case ShowAll:
            if (m_filterMode == prevMode)
                break;
            if (0 <= m_iLastFocus)
            {
                pMainDlg->m_psLogInfoList.get(&psp, m_iLastFocus);
            }
            m_lstPsLog.SetItemCount(0);
            pMainDlg->SetPsLogFilter(ShowAll);
            m_lstPsLog.SetItemCount(pMainDlg->m_psLogInfoList.size());
            if (0 <= m_iLastFocus)
            {
                pMainDlg->GotoTimeStampPsLogWithPsLog(&psp, TRUE);
            }
            break;
        case OnlyAir:
            if (m_filterMode == prevMode)
                break;
            if (0 <= m_iLastFocus)
            {
                pMainDlg->m_psLogInfoList.get(&psp, m_iLastFocus);
            }
            m_lstPsLog.SetItemCount(0);
            pMainDlg->SetPsLogFilter(OnlyAir);
            m_lstPsLog.SetItemCount(pMainDlg->m_psLogInfoList.size());
            if (0 <= m_iLastFocus)
            {
                pMainDlg->GotoTimeStampPsLogWithPsLog(&psp, TRUE);
            }
            break;
        case TextMatch:
            if (m_filterMode == prevMode && m_strTextMatch == prevText)
                break;
            PrepareTextMatch();
            if (0 <= m_iLastFocus)
            {
                pMainDlg->m_psLogInfoList.get(&psp, m_iLastFocus);
            }
            m_lstPsLog.SetItemCount(0);
            pMainDlg->SetPsLogFilter(TextMatch);
            m_lstPsLog.SetItemCount(pMainDlg->m_psLogInfoList.size());
            if (0 <= m_iLastFocus)
            {
                pMainDlg->GotoTimeStampPsLogWithPsLog(&psp, TRUE);
            }
            break;
        }
    }
}


void CPsLogDlg::OnBnClickedCheckFwtime()
{
    UpdateData(TRUE); // update variables
    m_lstPsLog.Invalidate();
}


void CPsLogDlg::OnBnClickedButtonClearPs()
{
    if (pMainDlg)
    {
        pMainDlg->OnTbClear();
    }
    else
    {
        TRACE0("Clear button clicked, but no action!\n");
    }
}


void CPsLogDlg::OnBnClickedCheckScrollPs()
{
    if (pMainDlg)
    {
        pMainDlg->OnTbAutoscroll();
    }
    else
    {
        TRACE0("Scroll button clicked, but no action!\n");
    }
}


void CPsLogDlg::OnBnClickedButtonSaveAir()
{
    if (pMainDlg && pMainDlg->m_psLogDataFile)
    {
        char szFilter[] = "Wireshark pcap file (*.pcap)|*.pcap||";
        CFileDialog fileDlg(FALSE, NULL, "ltenb.pcap", OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);
        if (IDOK == fileDlg.DoModal())
        {
            pMainDlg->m_psLogDataFile->SavePcap((LPCTSTR)fileDlg.GetPathName());
        }
    }
    else
    {
        TRACE0("Save button clicked, but no action!\n");
    }
}


void CPsLogDlg::OnBnClickedButtonSaveIp()
{
    if (pMainDlg && pMainDlg->m_psLogDataFile)
    {
        char szFilter[] = "Wireshark pcap file (*.pcap)|*.pcap||";
        CFileDialog fileDlg(FALSE, NULL, "ippkt.pcap", OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);
        if (IDOK == fileDlg.DoModal())
        {
            pMainDlg->m_psLogDataFile->SaveIp((LPCTSTR)fileDlg.GetPathName());
        }
    }
    else
    {
        TRACE0("Save button clicked, but no action!\n");
    }
}
#endif


BOOL CPsLogDlg::IsInSplitBar(CPoint point)
{
    CRect rc;
    POINT MousePosition = point;
    m_splitBar.GetWindowRect(&rc);
    ScreenToClient(&rc);
    return PtInRect(&rc, MousePosition);
}


void CPsLogDlg::OnMouseMove(UINT nFlags, CPoint point)
{
    HCURSOR hcur = NULL;

    // change mouse cursor
    if (IsInSplitBar(point))
    {
        hcur = AfxGetApp()->LoadStandardCursor(IDC_SIZEWE);
    }
    else
    {
        hcur = AfxGetApp()->LoadStandardCursor(IDC_ARROW);
    }
    SetCursor(hcur);

    if (m_bLBtnDown)
    {
        // adjust control windows by center bar
        UINT32 dx = point.x - m_posSplitBar.x;
        if (dx)
        {
            CRect rc;
            m_posSplitBar = point;
            m_splitBar.GetWindowRect(&rc);
            ScreenToClient(&rc);
            rc.left += dx;
            rc.right += dx;
            m_splitBar.MoveWindow(&rc);
            m_lstPsLog.GetWindowRect(&rc);
            ScreenToClient(&rc);
            rc.right += dx;
            m_lstPsLog.MoveWindow(&rc);
            m_edtPsDetail.GetWindowRect(&rc);
            ScreenToClient(&rc);
            rc.left += dx;
            m_edtPsDetail.MoveWindow(&rc);
            ResizeColumn();
        }
    }

    CDialog::OnMouseMove(nFlags, point);
}


void CPsLogDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
    if (IsInSplitBar(point))
    {
        SetCapture();
        m_bLBtnDown = TRUE;
        m_posSplitBar = point;
    }

    CDialog::OnLButtonDown(nFlags, point);
}


void CPsLogDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
    if (m_bLBtnDown)
    {
        ReleaseCapture();
        m_bLBtnDown = FALSE;
        m_posSplitBar = point;
    }

    CDialog::OnLButtonUp(nFlags, point);
}


void CPsLogDlg::OnSize(UINT nType, int cx, int cy)
{
    CDialog::OnSize(nType, cx, cy);

    if (!IsWindowVisible())
    {
        return;
    }

    // adjust control windows by window size

    RECT rtW;
    GetClientRect(&rtW);
    if (0 == m_nWndWidth)
    {
        m_nWndWidth = rtW.right - rtW.left;
    }

    RECT rtC;
#if !defined(PSLIGHT)
    m_edtTextMatch.GetWindowRect(&rtC);

    LONG topHeight = rtC.bottom - rtC.top;
#else
    LONG topHeight = 0;
#endif

    m_edtPsDetail.GetWindowRect(&rtC);
    ScreenToClient(&rtC);

    LONG width = rtW.right - rtW.left;
    if (width != m_nWndWidth)
    {
        width = (rtC.right - rtC.left) * width / m_nWndWidth;
    }
    else
    {
        width = rtC.right - rtC.left;
    }
    rtW.top += topHeight;
    m_nWndWidth = rtW.right - rtW.left;

    rtC.left = rtW.right - width;
    rtC.top = rtW.top;
    rtC.right = rtW.right;
    rtC.bottom = rtW.bottom;
    m_edtPsDetail.MoveWindow(&rtC);

    rtC.right = rtC.left;
    rtC.left = rtC.left - 5;
    m_splitBar.MoveWindow(&rtC);

    rtC.right = rtC.left;
    rtC.left = rtW.left;
    m_lstPsLog.MoveWindow(&rtC);

    ResizeColumn();
}


void CPsLogDlg::ResizeColumn()
{
    RECT trt;
    m_lstPsLog.GetClientRect(&trt);
    m_lstPsLog.SetColumnWidth(2, trt.right - trt.left - m_lstPsLog.GetColumnWidth(0) - m_lstPsLog.GetColumnWidth(1));
}


void CPsLogDlg::Clear()
{
    m_lstPsLog.SetItemCount(0);
    m_edtPsDetail.SetWindowText(_T(""));
}


void CPsLogDlg::ThemeColor()
{
    m_lstPsLog.Invalidate();
    m_edtPsDetail.Invalidate();
}


void CPsLogDlg::OnShowWindow(BOOL bShow, UINT nStatus)
{
    CDialog::OnShowWindow(bShow, nStatus);

    if (bShow)
    {
        // adjust control windows by window size
        PostMessage(WM_SIZE);
    }
}


void CPsLogDlg::OnGetdispinfoListPslog(NMHDR *pNMHDR, LRESULT *pResult)
{
    NMLVDISPINFO *pDispInfo = reinterpret_cast<NMLVDISPINFO*>(pNMHDR);
    LV_ITEM *pItem = &(pDispInfo)->item;

    if (pItem->iItem < 0 || NULL == pMainDlg)
    {
        return;
    }

    if (pMainDlg->m_psLogInfoList.size() <= (UINT32)pItem->iItem)
    {
        return;
    }

    if (pItem->mask & LVIF_TEXT)
    {
        static PSP_MSG_INFO psp;
        CString text;

        switch (pItem->iSubItem)
        {
        case 0: /* index */
            text.Format(_T("%u"), pItem->iItem);
            break;

        case 1: /* time */
            pMainDlg->m_psLogInfoList.get(&psp, pItem->iItem);
            if (!m_bFwTime)
            {
                TIME_INFO *t = (TIME_INFO *)&psp.time;
                text.Format(_T("%02d/%02d-%02d:%02d:%02d"), t->month, t->day, t->hour, t->minute, t->sec);
            }
            else
            {
                UINT32 time = *((UINT32 *)&psp.hdr[7]);
                UINT32 sec = time / 1000;
                UINT32 msec = time % 1000;
                UINT32 min = sec / 60;
                UINT32 hour = min / 60;
                sec = sec % 60;
                min = min % 60;
                text.Format(_T("%02u:%02u:%02u.%03u"), hour, min, sec, msec);
            }
            break;

        case 2: /* title */
            text = psp.str;
            break;

        default:
            return;
        }

        HRESULT hr = StringCchCopy(pItem->pszText, pItem->cchTextMax, text);
        if (FAILED(hr))
        {
            return;
        }
    }

    *pResult = 0;
}


void CPsLogDlg::OnTimer(UINT_PTR nIDEvent)
{
    switch (nIDEvent)
    {
    case UpdateList:
        break;

    case UpdateProgress:
        break;

    default:
        break;
    }

    CDialog::OnTimer(nIDEvent);
}


void CPsLogDlg::OnItemchangedListPslog(NMHDR *pNMHDR, LRESULT *pResult)
{
    LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);

    if (pNMLV->uChanged & LVIF_STATE)
    {
        if ((pNMLV->uNewState & LVIS_SELECTED) || (pNMLV->uNewState & LVIS_FOCUSED))
        {
            m_iLastFocus = pNMLV->iItem;
        }
    }

    *pResult = 0;
}


void CPsLogDlg::OnClickListPslog(NMHDR *pNMHDR, LRESULT *pResult)
{
    LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);

    pMainDlg->m_bMdpSel = FALSE;
    pMainDlg->m_bTermSel = FALSE;
    pMainDlg->m_bFdpSel = FALSE;
    pMainDlg->m_bPspSel = TRUE;

    if (0 <= pNMItemActivate->iItem && NULL != pMainDlg)
    {
        pMainDlg->RequestPsLogDetail(pNMItemActivate->iItem);
    }

    *pResult = 0;
}


void CPsLogDlg::OnDblclkListPslog(NMHDR *pNMHDR, LRESULT *pResult)
{
    LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);

    {
        int temp = m_lstPsLog.GetSelectionMark();
        if (0 <= temp && NULL != pMainDlg)
        {
            pMainDlg->GotoTimeStampFDPwithPsLogIndex(temp, TRUE);
            pMainDlg->GotoTimeStampMDPwithPsLogIndex(temp, TRUE);
        }
    }

    *pResult = 0;
}


LRESULT CPsLogDlg::OnPostText(WPARAM wParam, LPARAM lParam)
{
    char *text = (char *)lParam;
    int textSize = (int)wParam;
    if (NULL != text)
    {
        CString str = text;
        str.Replace(_T("\n"), _T("\r\n"));
        m_edtPsDetail.SetWindowText((LPCTSTR)str);
        delete[] text;
#ifdef _DEBUG
    #define LONG_TEXT_SIZE  (32 * 1024)     // 32KB
        if (LONG_TEXT_SIZE < textSize)
        {
            int start_pos = str.Find(_T("message: "));
            if (0 < start_pos)
            {
                CString temp = str.Mid(start_pos, 256);
                int end_pos = temp.Find(_T(" ["));
                if (0 < end_pos)
                {
                    TRACE(_T("too long %s (%u)\n"), (LPCTSTR)temp.Left(end_pos), textSize);
                }
                else
                {
                    TRACE(_T("too long %s (%u)\n"), (LPCTSTR)temp, textSize);
                }
            }
            else
            {
                TRACE0(text);
            }
        }
#endif
        return 0;
    }
    return -1;
}


HBRUSH CPsLogDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);

    switch (nCtlColor)
    {
    case CTLCOLOR_EDIT:
    case CTLCOLOR_MSGBOX:
    case CTLCOLOR_STATIC:
        switch (pWnd->GetDlgCtrlID())
        {
        case IDC_EDIT_PSDETAIL:
            if (NULL != pMainDlg)
            {
                switch (pMainDlg->m_theme)
                {
                default:
                case THM_WHITE:
                    pDC->SetBkColor(m_whiteColor);
                    pDC->SetTextColor(m_blackColor);
                    hbr = (HBRUSH)m_whiteBrush;
                    break;
                case THM_BLACK:
                    pDC->SetBkColor(m_blackColor);
                    pDC->SetTextColor(m_whiteColor);
                    hbr = (HBRUSH)m_blackBrush;
                    break;
                }
            }
            break;
        default:
            break;
        }
        break;
    default:
        break;
    }

    return hbr;
}

#endif // defined(PSASN1)
