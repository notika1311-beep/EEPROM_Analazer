// CLICDialog.cpp: 구현 파일
//

#include "stdafx.h"
#include "Define.h"
#include "R2D.h"
// #include "R2DDlg.h"
#include "CLICDialog.h"
#include "afxdialogex.h"

#include "aria.h"

#if defined(MACCHECK)

// MAC Address Check
#pragma comment(lib, "iphlpapi.lib")


typedef struct _tagST_MAX_ADDR
{
	BYTE abyMac[6];
}ST_MAX_ADDR, *PST_MAX_ADDR;

typedef struct _tagST_MAX_ADDR_INFO
{
	int				nMacCnt;
	ST_MAX_ADDR		astMacInfo[32];
}ST_MAX_ADDR_INFO, *PST_MAX_ADDR_INFO;

typedef struct _tagST_STR_MAC
{
	char    acMacAddrp[32];
}ST_STR_MAC, *PST_STR_MAC;

typedef struct _tagST_STR_MAC_INFO
{
	int						nMacCnt;
	ST_STR_MAC              aMacAddr[128];
	//ST_TIME_LIMITE		limite_date;
}ST_STR_MAC_INFO, *PST_STR_MAC_INFO;


extern ST_MAX_ADDR_INFO		m_pstLoadMacInfo;
extern ST_STR_MAC_INFO		m_stStrMacInfo;


extern ST_MAX_ADDR*	GetMacInfoValue(int nIndex);

// CLICDialog 대화 상자

IMPLEMENT_DYNAMIC(CLICDialog, CDialog)

CLICDialog::CLICDialog(CWnd* pParent /*=nullptr*/)
	: CDialog(IDD_DIALOG1, pParent)
{

}

int CLICDialog::SetLoadLicenseMacListFile()
{
	BYTE* pOutStr;
	CString strPath, str_new_path;
	CFile hFile;
	char abyDirBuff[1024];
	int nLength, nLoop, status = 1;

	memset(&m_stStrMacInfo, 0, sizeof(ST_STR_MAC_INFO));

	::GetCurrentDirectory(1024, abyDirBuff);
	strPath.Format("%s\\%s", abyDirBuff, LICENSE_FILE_NAME);

	if (hFile.Open(strPath, CFile::modeReadWrite) == FALSE)
	{
		return -1;
	}

	nLength = (int)hFile.GetLength();
	pOutStr = new BYTE[nLength];
	hFile.Read(pOutStr, nLength);
	hFile.Close();

	nLength = sizeof(ST_STR_MAC_INFO) / ARIA_MAX_BYTE;

	BYTE* pValue = (UINT8*)&m_stStrMacInfo;
	for (nLoop = 0; nLoop < nLength; nLoop++)
	{
		aria_descrypt(&pOutStr[nLoop*ARIA_MAX_BYTE], (UINT8*)ARIA_MASTER_KEY_VALUE, (UINT8*)pValue);
		pValue += ARIA_MAX_BYTE;
	}

	delete pOutStr;

	return status;
}

void CLICDialog::SetUpdateLicenseFile(CString str_lecese_file)
{
	CString strMac, strMsg;
	int nLoop, nLength;
	BYTE* pOutStr;
	BYTE* pValue;
	CFile hFile;

	if (hFile.Open(str_lecese_file, CFile::modeCreate | CFile::modeReadWrite) == FALSE)
	{
		return;
	}

	pOutStr = new BYTE[sizeof(ST_STR_MAC_INFO)];
	nLength = sizeof(ST_STR_MAC_INFO) / ARIA_MAX_BYTE;

	pValue = (UINT8*)&m_stStrMacInfo;
	for (nLoop = 0; nLoop < nLength; nLoop++)
	{
		aria_encrypt((UINT8*)pValue, (UINT8*)ARIA_MASTER_KEY_VALUE, &pOutStr[nLoop*ARIA_MAX_BYTE]);
		pValue += ARIA_MAX_BYTE;
	}

	hFile.Write(pOutStr, sizeof(ST_STR_MAC_INFO));
	hFile.Close();

	delete pOutStr;
}

BOOL CLICDialog::GetNetworkInfo()
{

	ST_MAX_ADDR* pMacInfo;
	PFIXED_INFO pFixedInfo;
	PIP_ADAPTER_INFO pAdapterInfo, pAdapt;
	DWORD AdapterInfoSize;
	DWORD FixedInfoSize = 0;
	DWORD dwError;
	CString strResult, strTemp, strPath;

	CFile hFile;
	char abyDirBuff[1024];
	memset(&m_pstLoadMacInfo, 0, sizeof(m_pstLoadMacInfo));

	if ((dwError = GetNetworkParams(NULL, &FixedInfoSize)) != 0)
	{
		if (dwError != ERROR_BUFFER_OVERFLOW)
		{
			return FALSE;
		}
	}

	pFixedInfo = (PFIXED_INFO)GlobalAlloc(GPTR, FixedInfoSize);
	if (pFixedInfo == NULL)
	{
		return FALSE;
	}


	if ((dwError = GetNetworkParams(pFixedInfo, &FixedInfoSize)) == 0)
	{

	}
	else
	{
		return FALSE;
	}

	AdapterInfoSize = 0;
	if ((dwError = GetAdaptersInfo(NULL, &AdapterInfoSize)) != 0)
	{
		if (dwError != ERROR_BUFFER_OVERFLOW)
		{
			return FALSE;
		}
	}

	if ((pAdapterInfo = (PIP_ADAPTER_INFO)GlobalAlloc(GPTR, AdapterInfoSize)) == NULL)
	{
		return FALSE;
	}

	if ((dwError = GetAdaptersInfo(pAdapterInfo, &AdapterInfoSize)) != 0)
	{
		return FALSE;
	}

	::GetCurrentDirectory(1024, abyDirBuff);
	strPath.Format("%s\\your_mac_list.ini", abyDirBuff);
	hFile.Open(strPath, CFile::modeCreate | CFile::modeReadWrite);

	pAdapt = pAdapterInfo;
	while (pAdapt)
	{

		strResult.Empty();
		pMacInfo = &m_pstLoadMacInfo.astMacInfo[m_pstLoadMacInfo.nMacCnt++]; //  GetMacInfoValue(m_pstLoadMacInfo->nMacCnt++);
		for (UINT i = 0; i<pAdapt->AddressLength; i++)
		{
			pMacInfo->abyMac[i] = (BYTE)pAdapt->Address[i];
			if (i == (pAdapt->AddressLength - 1))
			{
				strTemp.Format("%.2X", (int)pAdapt->Address[i]);
			}
			else
			{
				strTemp.Format("%.2X-", (int)pAdapt->Address[i]);
			}
			strResult += strTemp;
		}

		strResult += "\r\n";
		hFile.Write(strResult.GetBuffer(), strResult.GetLength());
		pAdapt = pAdapt->Next;
	}
	hFile.Close();

	if (m_pstLoadMacInfo.nMacCnt)
	{
		return TRUE;
	}

	return FALSE;
}

BOOL CLICDialog::GetYourMacAddressCheck()
{
	int nLoop, nIndex;
	CString strMac, strMsg;
	ST_MAX_ADDR* pMacInfo;
	char*		pEntryMac;

	if (GetNetworkInfo() == FALSE)
	{
		AfxMessageBox("네트워크 정보를 확인 할 수 없습니다.");
		return FALSE;
	}

	if (m_pstLoadMacInfo.nMacCnt == 0)
	{
		AfxMessageBox("네트워크 정보를 확인 할 수 없습니다.");
		return FALSE;
	}

	int get_license_file;
	get_license_file = SetLoadLicenseMacListFile();

	if (get_license_file == -1)
	{
		strMsg.Format("PC에 license 파일이 없습니다. 해당 업체에 문의 바랍니다.\r\n\r\n경기도 성남시 분당구 판교로 255번길 24 아이앤씨테크놀로지\r\n031-696-3300");
		AfxMessageBox(strMsg);
		return FALSE;
	}

	for (nLoop = 0; nLoop < m_pstLoadMacInfo.nMacCnt; nLoop++)
	{
		pMacInfo = GetMacInfoValue(nLoop);
		strMac.Format("%.2X-%.2X-%.2X-%.2X-%.2X-%.2X",
			(BYTE)pMacInfo->abyMac[0], (BYTE)pMacInfo->abyMac[1], (BYTE)pMacInfo->abyMac[2],
			(BYTE)pMacInfo->abyMac[3], (BYTE)pMacInfo->abyMac[4], (BYTE)pMacInfo->abyMac[5]);

		int nListCnt;
		ST_STR_MAC*	pMacInfo;
		nListCnt = m_stStrMacInfo.nMacCnt;

		for (nIndex = 0; nIndex < nListCnt; nIndex++)
		{
			pMacInfo = &m_stStrMacInfo.aMacAddr[nIndex];
			pEntryMac = pMacInfo->acMacAddrp;
			if (strMac.Compare(pEntryMac) == 0)
			{
				return TRUE;
			}
		}
	}

	strMsg.Format("등록되지 않는 PC 입니다. 해당 업체에 문의 바랍니다.\r\n\r\n경기도 성남시 분당구 판교로 255번길 24 아이앤씨테크놀로지\r\n031-696-3300");
	AfxMessageBox(strMsg);
	return FALSE;
}


CLICDialog::~CLICDialog()
{
	delete this;
}

void CLICDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(CLICDialog, CDialog)
	ON_BN_CLICKED(IDOK, &CLICDialog::OnBnClickedOk)
	ON_BN_CLICKED(IDCANCEL, &CLICDialog::OnBnClickedCancel)
	ON_WM_DESTROY()
	ON_LBN_SELCHANGE(IDC_LIST3, &CLICDialog::OnLbnSelchangeList3)
	ON_BN_CLICKED(IDC_BUTTON1, &CLICDialog::OnBnClickedButton1)
	ON_BN_CLICKED(IDC_BUTTON2, &CLICDialog::OnBnClickedButton2)
END_MESSAGE_MAP()


// CLICDialog 메시지 처리기
CString strPath, str_new_path;

void CLICDialog::OnBnClickedOk()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	BYTE* pOutStr;
	
	CFile hFile;
	char abyDirBuff[1024];
	int nLength, nLoop, status = 1;

	memset(&m_stStrMacInfo, 0, sizeof(ST_STR_MAC_INFO));

	::GetCurrentDirectory(1024, abyDirBuff);
	strPath.Format("%s\\%s", abyDirBuff, LICENSE_FILE_NAME);

	if (hFile.Open(strPath, CFile::modeReadWrite) == FALSE)
	{
		//return -1;
	}

	nLength = (int)hFile.GetLength();
	pOutStr = new BYTE[nLength];
	hFile.Read(pOutStr, nLength);
	hFile.Close();

	nLength = sizeof(ST_STR_MAC_INFO) / ARIA_MAX_BYTE;

	BYTE* pValue = (UINT8*)&m_stStrMacInfo;
	for (nLoop = 0; nLoop < nLength; nLoop++)
	{
		aria_descrypt(&pOutStr[nLoop*ARIA_MAX_BYTE], (UINT8*)ARIA_MASTER_KEY_VALUE, (UINT8*)pValue);
		pValue += ARIA_MAX_BYTE;
	}

	delete pOutStr;


	// 리스트 스타일 설정 m_List.SetExtendedStyle(LVS_EX_GRIDLINES); 
	CListBox *pList = (CListBox*)GetDlgItem(IDC_LIST3);//리스트 박스 얻어옴 

	for (nLoop = 0; nLoop < m_stStrMacInfo.nMacCnt; nLoop++)
	{
		pList->InsertString(pList->GetCount(), m_stStrMacInfo.aMacAddr[nLoop].acMacAddrp);
	}
}


void CLICDialog::OnBnClickedCancel()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.

	CListBox *pList = (CListBox*)GetDlgItem(IDC_LIST3);//리스트 박스 얻어옴 
	int count = pList->GetCount();
	int nLoop;
	m_stStrMacInfo.nMacCnt = count;

	for (nLoop = 0; nLoop < m_stStrMacInfo.nMacCnt; nLoop++)
	{
		CString str;
		pList->GetText(nLoop, str);
		strncpy(m_stStrMacInfo.aMacAddr[nLoop].acMacAddrp, str, 32);
	}

	SetUpdateLicenseFile(strPath);


	CDialog::OnCancel();
}


void CLICDialog::OnDestroy()
{
	CDialog::OnDestroy();
	//delete this;
	// TODO: 여기에 메시지 처리기 코드를 추가합니다.
}


void CLICDialog::OnLvnItemchangedList1(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	*pResult = 0;
}


void CLICDialog::OnLbnSelchangeList3()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
}


void CLICDialog::OnBnClickedButton1()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	CString str;                                  
	GetDlgItem(IDC_EDIT1)->GetWindowText(str);
	CListBox *pList = (CListBox*)GetDlgItem(IDC_LIST3);//리스트 박스 얻어옴 
	pList->InsertString(pList->GetCount(), str);
}


void CLICDialog::OnBnClickedButton2()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	CListBox *pList = (CListBox*)GetDlgItem(IDC_LIST3);//리스트 박스 얻어옴 
	int Del = pList->GetCurSel();
	pList->DeleteString(Del);
}

#endif /* MACCHECK */
