// DlgLogin.cpp: Login dialog
//

#include "stdafx.h"
#include "R2D.h"
#include "R2DDlg.h"
#include "DlgLogin.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern CR2DDlg *pMainDlg;

IMPLEMENT_DYNAMIC(CDlgLogin, CDialog)

CDlgLogin::CDlgLogin(CWnd* pParent /*=nullptr*/)
    : CDialog(IDD_DLG_LOGIN, pParent)
    , m_username(_T(""))
    , m_password(_T(""))
    , m_showpass(FALSE)
{
    m_passchar = '*';
}

CDlgLogin::~CDlgLogin()
{
}

void CDlgLogin::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Text(pDX, IDC_EDIT_USERNAME, m_username);
    DDX_Text(pDX, IDC_EDIT_PASSWORD, m_password);
    DDX_Check(pDX, IDC_CHECK_SHOWPASS, m_showpass);
}


BEGIN_MESSAGE_MAP(CDlgLogin, CDialog)
    ON_BN_CLICKED(IDOK, &CDlgLogin::OnBnClickedOk)
    ON_BN_CLICKED(IDC_CHECK_SHOWPASS, &CDlgLogin::OnClickedCheckShowpass)
    ON_BN_CLICKED(IDCANCEL, &CDlgLogin::OnBnClickedCancel)
END_MESSAGE_MAP()


BOOL CDlgLogin::OnInitDialog()
{
    CDialog::OnInitDialog();

    {
        CEdit *pEditPass = (CEdit *)GetDlgItem(IDC_EDIT_PASSWORD);
        m_passchar = pEditPass->GetPasswordChar();
    }

    return TRUE;
}


void CDlgLogin::OnBnClickedOk()
{
    UpdateData(TRUE);
    if (!m_username.IsEmpty())
    {
        pMainDlg->SendString((char *)((LPCTSTR)m_username), m_username.GetLength());
        m_username = _T("");
        GetDlgItem(IDC_EDIT_USERNAME)->SetWindowText(_T(""));
    }
    else if (!m_password.IsEmpty())
    {
        pMainDlg->SendString((char *)((LPCTSTR)m_password), m_password.GetLength());
        m_password = _T("");
        GetDlgItem(IDC_EDIT_PASSWORD)->SetWindowText(_T(""));
    }
    CDialog::OnOK();
}


void CDlgLogin::OnBnClickedCancel()
{
    ClearData();
    CDialog::OnCancel();
}


void CDlgLogin::OnClickedCheckShowpass()
{
    CEdit *pEditPass = (CEdit *)GetDlgItem(IDC_EDIT_PASSWORD);
    UpdateData(TRUE);
    if (m_showpass)
    {
        pEditPass->SetPasswordChar(0);
    }
    else
    {
        pEditPass->SetPasswordChar(m_passchar);
    }
    pEditPass->RedrawWindow();
}


void CDlgLogin::ShowUsernameAndPassword()
{
    GetDlgItem(IDC_TEXT_USERNAME)->ShowWindow(TRUE);
    GetDlgItem(IDC_EDIT_USERNAME)->ShowWindow(TRUE);
    m_username = _T("");
    m_password = _T("");
    m_showpass = FALSE;
    GetDlgItem(IDC_EDIT_USERNAME)->SetWindowText(_T(""));
    GetDlgItem(IDC_EDIT_PASSWORD)->SetWindowText(_T(""));
    ((CButton *)GetDlgItem(IDC_CHECK_SHOWPASS))->SetCheck(FALSE);
    this->ShowWindow(TRUE);
}


void CDlgLogin::ShowPasswordOnly()
{
    GetDlgItem(IDC_TEXT_USERNAME)->ShowWindow(FALSE);
    GetDlgItem(IDC_EDIT_USERNAME)->ShowWindow(FALSE);
    m_username = _T("");
    m_password = _T("");
    m_showpass = FALSE;
    GetDlgItem(IDC_EDIT_USERNAME)->SetWindowText(_T(""));
    GetDlgItem(IDC_EDIT_PASSWORD)->SetWindowText(_T(""));
    ((CButton *)GetDlgItem(IDC_CHECK_SHOWPASS))->SetCheck(FALSE);
    this->ShowWindow(TRUE);
}


void CDlgLogin::SendPassword()
{
    if (!m_password.IsEmpty())
    {
        pMainDlg->SendString((char *)((LPCTSTR)m_password), m_password.GetLength());
        m_password = _T("");
        GetDlgItem(IDC_EDIT_PASSWORD)->SetWindowText(_T(""));
    }
    else
    {
        ShowPasswordOnly();
    }
}


void CDlgLogin::ClearData()
{
    m_username = _T("");
    m_password = _T("");
    m_showpass = FALSE;
    GetDlgItem(IDC_EDIT_USERNAME)->SetWindowText(_T(""));
    GetDlgItem(IDC_EDIT_PASSWORD)->SetWindowText(_T(""));
    ((CButton *)GetDlgItem(IDC_CHECK_SHOWPASS))->SetCheck(FALSE);
}
