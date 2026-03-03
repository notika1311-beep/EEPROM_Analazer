// License.cpp: License Dialog
//

#include "stdafx.h"
#include "Define.h"
#include "R2D.h"
#include "License.h"
#include "afxdialogex.h"

#if defined(SHOWLICENSE)

IMPLEMENT_DYNAMIC(License, CDialog)

CString Line = "***************************************************************\r\n\r\n";

#if defined(PSASN1) //ASN.1 For PS
CString ASN1c = "* ASN.1 MODULE:\r\n\
Copyright(c) 2003 - 2017 Lev Walkin <vlm@lionet.info> and contributors.\r\n\
All rights reserved.\r\n\r\n\
Redistribution and use in source and binary forms, with or without\r\n\
modification, are permitted provided that the following conditions\r\n\
are met :\r\n\
1. Redistributions of source code must retain the above copyright\r\n\
notice, this list of conditions and the following disclaimer.\r\n\
2. Redistributions in binary form must reproduce the above copyright\r\n\
notice, this list of conditions and the following disclaimer in the\r\n\
documentation and/or other materials provided with the distribution.\r\n\r\n\
THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND\r\n\
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE\r\n\
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE\r\n\
ARE DISCLAIMED.IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE\r\n\
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL\r\n\
DAMAGES(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS\r\n\
OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)\r\n\
HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT\r\n\
LIABILITY, OR TORT(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY\r\n\
OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF\r\n\
SUCH DAMAGE.\r\n\r\n\r\n";
#endif

CString CStotal;

License::License(CWnd* pParent /*=nullptr*/)
	//: CDialog(IDD_DLG_LICENSE, pParent)
{
}

License::~License()
{
}

void License::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST_LICENSE, m_LIST_LICENSE);
	DDX_Control(pDX, IDC_EDIT_LICENSE, m_EDIT_LICENSE);
}


BEGIN_MESSAGE_MAP(License, CDialog)
	ON_BN_CLICKED(IDOK, &License::OnBnClickedOk)
	//ON_LBN_SELCHANGE(IDC_LIST_LICENSE, &License::OnLbnSelchangeListLicense)
	ON_EN_CHANGE(IDC_EDIT_LICENSE, &License::OnEnChangeEditLicense)
END_MESSAGE_MAP()


void License::OnBnClickedOk()
{
	CDialog::OnOK();
}


void License::OnLbnSelchangeListLicense()
{
	//CDialog::OnOK();
}


BOOL License::OnInitDialog()
{
	CDialog::OnInitDialog();

	//m_LIST_LICENSE.AddString(ASN1c);
#if defined(PSASN1) //ASN.1 For PS
	CStotal = Line + ASN1c + Line;
#endif
	m_EDIT_LICENSE.SetWindowTextA(CStotal);
	UpdateData(FALSE);

	//m_LIST_LICENSE.InsertString(ASN1c);
	return TRUE;  // return TRUE unless you set the focus to a control
}


void License::OnEnChangeEditLicense()
{
}

#endif // defined(SHOWLICENSE)
