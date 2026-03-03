// DlgAtCommand.cpp: AT Command dialog
//

#include "stdafx.h"
#include "R2D.h"
#include "R2DDlg.h"
#include "DlgAtCommand.h"

#if defined(PSASN1) //ASN.1 For PS

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern CR2DDlg *pMainDlg;

IMPLEMENT_DYNAMIC(CDlgAtCommand, CDialog)

CDlgAtCommand::CDlgAtCommand(CWnd* pParent /*=nullptr*/)
    : CDialog(IDD_DLG_AT_COMMAND, pParent)
{
}

CDlgAtCommand::~CDlgAtCommand()
{
}

void CDlgAtCommand::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_ATCMD_TEXT1, m_cboAtCommandBox1);
    DDX_Control(pDX, IDC_ATCMD_TEXT2, m_cboAtCommandBox2);
    DDX_Control(pDX, IDC_ATCMD_TEXT3, m_cboAtCommandBox3);
    DDX_Control(pDX, IDC_ATCMD_TEXT4, m_cboAtCommandBox4);
    DDX_Control(pDX, IDC_ATCMD_TEXT5, m_cboAtCommandBox5);
}

BEGIN_MESSAGE_MAP(CDlgAtCommand, CDialog)
    ON_WM_DESTROY()
    ON_CONTROL_RANGE(BN_CLICKED, IDC_ATCMD_SEND1, IDC_ATCMD_SEND5, &CDlgAtCommand::OnBnClickedAtcmdSend)
    ON_CONTROL_RANGE(BN_CLICKED, IDC_ATCMD_CLEAR1, IDC_ATCMD_CLEAR5, &CDlgAtCommand::OnBnClickedAtcmdClear)
END_MESSAGE_MAP()

BOOL CDlgAtCommand::OnInitDialog()
{
    int n;
    CComboBox* pCbo;
    CStringList* pLst;
    POSITION pos;
    CDialog::OnInitDialog();
    for (n = 0; n < MAX_AT_COMMAND_BOX; n++)
    {
        switch (n)
        {
        case 0:
            pCbo = &m_cboAtCommandBox1;
            pLst = &m_lstAtCommandList1;
            break;
        case 1:
            pCbo = &m_cboAtCommandBox2;
            pLst = &m_lstAtCommandList2;
            break;
        case 2:
            pCbo = &m_cboAtCommandBox3;
            pLst = &m_lstAtCommandList3;
            break;
        case 3:
            pCbo = &m_cboAtCommandBox4;
            pLst = &m_lstAtCommandList4;
            break;
        case 4:
            pCbo = &m_cboAtCommandBox5;
            pLst = &m_lstAtCommandList5;
            break;
        default:
            pCbo = NULL;
            pLst = NULL;
            break;
        }
        if (NULL == pCbo || NULL == pLst)
        {
            break;
        }
        if (0 < pLst->GetCount())
        {
            pCbo->ResetContent();
            for (pos = pLst->GetHeadPosition(); pos != NULL; )
            {
                pCbo->AddString(pLst->GetNext(pos));
            }
            pCbo->SetWindowText(pLst->GetHead());
        }
    }
    return TRUE;
}

void CDlgAtCommand::OnDestroy()
{
    GetWindowRect(&pMainDlg->m_wndPosAtCommand);
    CDialog::OnDestroy();
}

void CDlgAtCommand::SendAtCommand(LPCTSTR strCmd)
{
    if (NULL != pMainDlg && 0 < strlen(strCmd))
    {
        pMainDlg->SendString((LPSTR)((LPCTSTR)pMainDlg->m_strAtCommandToWake), strlen(pMainDlg->m_strAtCommandToWake));
        Sleep(pMainDlg->m_xAtCommandDelay_ms);
        pMainDlg->SendString((LPSTR)strCmd, strlen(strCmd));
    }
}

void CDlgAtCommand::AppendAtCommand(UINT n, LPCTSTR strCmd)
{
    CComboBox* pCbo;
    CStringList* pLst;
    POSITION pos;
    if (n < MAX_AT_COMMAND_BOX)
    {
        switch (n)
        {
        case 0:
            pCbo = &m_cboAtCommandBox1;
            pLst = &m_lstAtCommandList1;
            break;
        case 1:
            pCbo = &m_cboAtCommandBox2;
            pLst = &m_lstAtCommandList2;
            break;
        case 2:
            pCbo = &m_cboAtCommandBox3;
            pLst = &m_lstAtCommandList3;
            break;
        case 3:
            pCbo = &m_cboAtCommandBox4;
            pLst = &m_lstAtCommandList4;
            break;
        case 4:
            pCbo = &m_cboAtCommandBox5;
            pLst = &m_lstAtCommandList5;
            break;
        default:
            return;
        }
        if (0 < pLst->GetCount())
        {
            pos = pLst->Find(strCmd);
            if (NULL != pos)
            {
                CString temp = pLst->GetAt(pos);
                pLst->RemoveAt(pos);
                pLst->AddHead(temp);
            }
            else
            {
                if (MAX_AT_COMMAND_NUM <= pLst->GetCount())
                {
                    delete pLst->RemoveTail();
                }
                pLst->AddHead(strCmd);
            }
        }
        else
        {
            pLst->AddTail(strCmd);
        }
        if (0 < pLst->GetCount())
        {
            pCbo->ResetContent();
            for (pos = pLst->GetHeadPosition(); pos != NULL; )
            {
                pCbo->AddString(pLst->GetNext(pos));
            }
        }
    }
}

BOOL CDlgAtCommand::PreTranslateMessage(MSG* pMsg)
{
    CWnd* pWnd;
    int nID;
    CString strCmd;
    switch (pMsg->message)
    {
    case WM_KEYDOWN:
        if (VK_RETURN == pMsg->wParam)
        {
            pWnd = GetFocus();
            if (NULL != pWnd)
            {
                nID = pWnd->GetDlgCtrlID();
                if (1001 == nID)
                {
                    pWnd = pWnd->GetParent();
                    if (NULL != pWnd)
                    {
                        nID = pWnd->GetDlgCtrlID();
                        switch (nID)
                        {
                        case IDC_ATCMD_TEXT1:
                        case IDC_ATCMD_TEXT2:
                        case IDC_ATCMD_TEXT3:
                        case IDC_ATCMD_TEXT4:
                        case IDC_ATCMD_TEXT5:
                            if (GetDlgItemText(nID, strCmd))
                            {
                                SendAtCommand((LPCTSTR)strCmd);
                                AppendAtCommand(nID - IDC_ATCMD_TEXT1, (LPCTSTR)strCmd);
                            }
                            return FALSE;
                        }
                    }
                }
            }
        }
        break;
    }
    return CDialog::PreTranslateMessage(pMsg);
}

void CDlgAtCommand::OnBnClickedAtcmdSend(UINT nID)
{
    CComboBox* pWnd;
    CString strCmd;
    switch (nID)
    {
    case IDC_ATCMD_SEND1:
        pWnd = (CComboBox *)GetDlgItem(IDC_ATCMD_TEXT1);
        break;
    case IDC_ATCMD_SEND2:
        pWnd = (CComboBox *)GetDlgItem(IDC_ATCMD_TEXT2);
        break;
    case IDC_ATCMD_SEND3:
        pWnd = (CComboBox *)GetDlgItem(IDC_ATCMD_TEXT3);
        break;
    case IDC_ATCMD_SEND4:
        pWnd = (CComboBox *)GetDlgItem(IDC_ATCMD_TEXT4);
        break;
    case IDC_ATCMD_SEND5:
        pWnd = (CComboBox *)GetDlgItem(IDC_ATCMD_TEXT5);
        break;
    default:
        return;
    }
    if (NULL == pWnd)
        return;
    if (0 <= pWnd->GetCurSel())
    {
        pWnd->GetLBText(pWnd->GetCurSel(), strCmd);
    }
    else
    {
        pWnd->GetWindowText(strCmd);
    }
    if (0 == strCmd.GetLength())
        return;
    SendAtCommand((LPCTSTR)strCmd);
    AppendAtCommand(nID - IDC_ATCMD_SEND1, (LPCTSTR)strCmd);
    pWnd->SetWindowText(strCmd); // not to clear text in the editbox
}

void CDlgAtCommand::OnBnClickedAtcmdClear(UINT nID)
{
    CString strCmd;
    switch (nID)
    {
    case IDC_ATCMD_CLEAR1:
        SetDlgItemText(IDC_ATCMD_TEXT1, _T(""));
        break;
    case IDC_ATCMD_CLEAR2:
        SetDlgItemText(IDC_ATCMD_TEXT2, _T(""));
        break;
    case IDC_ATCMD_CLEAR3:
        SetDlgItemText(IDC_ATCMD_TEXT3, _T(""));
        break;
    case IDC_ATCMD_CLEAR4:
        SetDlgItemText(IDC_ATCMD_TEXT4, _T(""));
        break;
    case IDC_ATCMD_CLEAR5:
        SetDlgItemText(IDC_ATCMD_TEXT5, _T(""));
        break;
    default:
        return;
    }
}

#endif // defined(PSASN1)
