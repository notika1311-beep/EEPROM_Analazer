// DlgFdpMask.cpp : implementation file
//

#include "stdafx.h"
#include "R2D.h"
#include "DlgFdpMask.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDlgFdpMask dialog

extern CR2DDlg *pMainDlg;

CDlgFdpMask::CDlgFdpMask(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgFdpMask::IDD, pParent)
{
	//{{AFX_DATA_INIT(CDlgFdpMask)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CDlgFdpMask::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CDlgFdpMask)
	DDX_Control(pDX, IDC_CBO_UD_MASK, m_cboUdMaskFile);
	DDX_Control(pDX, IDC_CBO_DEBUG_LEVEL, m_cboDebugLevel);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CDlgFdpMask, CDialog)
	//{{AFX_MSG_MAP(CDlgFdpMask)
	ON_BN_CLICKED(IDC_BTN_ALL_SET, OnBtnAllSet)
	ON_BN_CLICKED(IDC_BTN_ALL_CLEAR, OnBtnAllClear)
	ON_BN_CLICKED(IDC_BTN_OK, OnBtnOk)
	ON_BN_CLICKED(IDC_CHK_RX_ALL, OnChkRxAll)
	ON_BN_CLICKED(IDC_CHK_TX_ALL, OnChkTxAll)
	ON_BN_CLICKED(IDC_CHK_RX_LTE_ALL, OnChkRxLte)
	ON_BN_CLICKED(IDC_CHK_TX_LTE_ALL, OnChkTxLte)
	ON_WM_DESTROY()
	ON_BN_CLICKED(IDC_CHK_USER_DEF_MASK, OnChkUserDefMask)
	ON_CBN_SELCHANGE(IDC_CBO_UD_MASK, OnSelchangeCboUdMask)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDlgFdpMask message handlers

static const int itemId[] = {
	IDC_FDP_MASK0, IDC_FDP_MASK1, IDC_FDP_MASK2, IDC_FDP_MASK3, IDC_FDP_MASK4, IDC_FDP_MASK5, IDC_FDP_MASK6,
	IDC_FDP_MASK7, IDC_FDP_MASK8, IDC_FDP_MASK9, IDC_FDP_MASK10, IDC_FDP_MASK11, IDC_FDP_MASK12, IDC_FDP_MASK13,
    IDC_FDP_MASK14, 0,            IDC_FDP_MASK16,IDC_FDP_MASK17,IDC_FDP_MASK18,IDC_FDP_MASK19,IDC_FDP_MASK20,
    IDC_FDP_MASK21, IDC_FDP_MASK22, IDC_FDP_MASK23, IDC_FDP_MASK24, IDC_FDP_MASK25, IDC_FDP_MASK26, IDC_FDP_MASK27
};

static const int udmItemId[] = 
{
    IDC_FDP_UD_MASK0, IDC_FDP_UD_MASK1, IDC_FDP_UD_MASK2, IDC_FDP_UD_MASK3, IDC_FDP_UD_MASK4, IDC_FDP_UD_MASK5, IDC_FDP_UD_MASK6, IDC_FDP_UD_MASK7,
    IDC_FDP_UD_MASK8, IDC_FDP_UD_MASK9, IDC_FDP_UD_MASK10, IDC_FDP_UD_MASK11, IDC_FDP_UD_MASK12, IDC_FDP_UD_MASK13, IDC_FDP_UD_MASK14, IDC_FDP_UD_MASK15,
    IDC_FDP_UD_MASK16,IDC_FDP_UD_MASK17,IDC_FDP_UD_MASK18, IDC_FDP_UD_MASK19, IDC_FDP_UD_MASK20, IDC_FDP_UD_MASK21, IDC_FDP_UD_MASK22, IDC_FDP_UD_MASK23,
    IDC_FDP_UD_MASK24, IDC_FDP_UD_MASK25, IDC_FDP_UD_MASK26, IDC_FDP_UD_MASK27, IDC_FDP_UD_MASK28, IDC_FDP_UD_MASK29, IDC_FDP_UD_MASK30    
};

void CDlgFdpMask::FindUdMaskFiles (void)
{
    WIN32_FIND_DATA fndData;
    HANDLE h;
    DWORD  err;
    char   filePath[128];
    UINT32 i = 0;
    int    idx = -1;
        
    sprintf (filePath, "%s*.udm", (LPCTSTR)pMainDlg->m_appPath);

    h = FindFirstFile (filePath, &fndData);

    if (h != INVALID_HANDLE_VALUE)
    {
        SetLastError (0);
        do
        {
            m_cboUdMaskFile.AddString (fndData.cFileName);
            if (!strcmp (fndData.cFileName, pMainDlg->m_udmFile)) idx = i;
            FindNextFile (h, &fndData);
            err = GetLastError ();
            i++;
        } 
        while (err != ERROR_NO_MORE_FILES);
    }

    FindClose (h);

    if (idx >= 0)
    {
        m_cboUdMaskFile.SetCurSel (idx);
    }
}

void CDlgFdpMask::LoadUDM (void)
{
    FILE    *fp;
    char    path[512];
    UINT32  i;
    int     idx;
    char    buff[1024], *ptr, *tok;

    sprintf (path, "%s%s", (LPCTSTR)pMainDlg->m_appPath, (LPCTSTR)pMainDlg->m_udmFile);
    fp = fopen (path, "r");
    
    if (!fp)
    {
        CString err;
        err.Format ("%s user defined mask file open error", pMainDlg->m_udmFile);
        AfxMessageBox (err);
        return;
    }

    for (i = 0; i < 31; i++)
    {
        SET_TEXT (udmItemId[i], "-");
        SET_ITEM (udmItemId[i], FALSE);
        SET_ITEM_ENA (udmItemId[i], FALSE);
    }

    while (!feof (fp))
    {
        buff[0] = 0;
        
        fgets (buff, sizeof(buff), fp);
        
        ptr = trimLeft (buff);
        trimRight (ptr);
        
        if (ptr[0] == '#' || !ptr[0])
        {
            continue;
        }
        
        tok = strtok (ptr, ",");        
        
        if (isNumber (tok, &idx) && idx >= 0 && idx <= 30)
        {
            tok = strtok (NULL, "\r\n");
            SET_TEXT (udmItemId[idx], tok);
            SET_ITEM_ENA (udmItemId[idx], TRUE);
        }
    }

    fclose (fp);
}

void CDlgFdpMask::SetMask (UINT32 mask)
{
	UINT32      i;
    const int   *pI; 
    UINT32      size;

    if (pMainDlg->m_bUseUdmFile)
    {
        pI = udmItemId;
        size =  sizeof (udmItemId)/sizeof(int);
    }
    else
    {
        pI = itemId;
        size =  sizeof (itemId)/sizeof(int);
    }
    
	for (i = 0; i < size; i++)
	{
        if (pI[i] && GET_ITEM_ENA (pI[i]))
        {
    		if (mask & (1<<i))
    		{
    			SET_ITEM (pI[i], 1);
    		}
    		else
    		{
    			SET_ITEM (pI[i], 0);
    		}
        }
	}
}

BOOL CDlgFdpMask::OnInitDialog() 
{
    UINT32  i;
    CString str;
    BOOL    bUseUdmFile = pMainDlg->m_bUseUdmFile;
    
	CDialog::OnInitDialog();
	
    m_cboDebugLevel.AddString ("NO DISPLAY");
    m_cboDebugLevel.AddString ("ERROR");
    m_cboDebugLevel.AddString ("WARNING");
    m_cboDebugLevel.AddString ("TRACE");
    m_cboDebugLevel.AddString ("INFO");
    m_cboDebugLevel.AddString ("NONE");
    m_cboDebugLevel.SetCurSel (pMainDlg->m_mdpDbgLevel);

    SET_ITEM (IDC_CHK_USER_DEF_MASK, pMainDlg->m_bUseUdmFile);
    FindUdMaskFiles ();

    if (m_cboUdMaskFile.GetCurSel () < 0)
    {
        for (i = 0; i < 31; i++)
        {
            str.Format ("UserDef Mask%d", i);
            SET_TEXT (udmItemId[i], str);
        }
    }
    else
    {
        LoadUDM ();
    }

#if defined(INC_FDP_MASK) // [LV]FDP
    pMainDlg->m_bUseUdmFile = 1;
    SetMask (pMainDlg->m_udFdpMask);
    pMainDlg->m_bUseUdmFile = 0;
    SetMask (pMainDlg->m_fdpMask);
    pMainDlg->m_bUseUdmFile = bUseUdmFile;
#endif

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CDlgFdpMask::OnBtnAllSet() 
{
	SetMask (0xFFFFFFFF);	
}

void CDlgFdpMask::OnBtnAllClear() 
{
	SetMask (0x80000000);
}

void CDlgFdpMask::OnBtnOk() 
{
	UINT32 i, tempMask;

    UpdateData (FALSE);

	tempMask = 0x80000000;

    for (i = 0; i < sizeof (udmItemId)/sizeof(int); i++)
	{
        tempMask |= (GET_ITEM (udmItemId[i]) << i);		
	}
#if defined(INC_FDP_MASK) // [LV]FDP
    pMainDlg->m_udFdpMask = tempMask;
#endif

    tempMask = 0x80000000;
	for (i = 0; i < sizeof (itemId)/sizeof(int); i++)
	{
        if (itemId[i])
        {
		    tempMask |= (GET_ITEM (itemId[i]) << i);		
        }
	}
#if defined(INC_FDP_MASK) // [LV]FDP
    pMainDlg->m_fdpMask = tempMask;        
	
	pMainDlg->SetFdpMask ();
#endif
    pMainDlg->SetMdpDebugLevel (m_cboDebugLevel.GetCurSel ());

	ShowWindow (SW_HIDE);
}

void CDlgFdpMask::OnChkRxAll() 
{
    BOOL flag = GET_ITEM(IDC_CHK_RX_ALL) == 1;

    SET_ITEM (IDC_FDP_MASK0, flag);
    SET_ITEM (IDC_FDP_MASK1, flag);
    SET_ITEM (IDC_FDP_MASK2, flag);
    SET_ITEM (IDC_FDP_MASK13, flag);    

    SET_ITEM_ENA (IDC_FDP_MASK0, !flag);
    SET_ITEM_ENA (IDC_FDP_MASK1, !flag);
    SET_ITEM_ENA (IDC_FDP_MASK2, !flag);
    SET_ITEM_ENA (IDC_FDP_MASK13, !flag);
}

void CDlgFdpMask::OnChkTxAll() 
{
    BOOL flag = GET_ITEM(IDC_CHK_TX_ALL) == 1;

    SET_ITEM (IDC_FDP_MASK3, flag);
    SET_ITEM (IDC_FDP_MASK4, flag);
    SET_ITEM (IDC_FDP_MASK5, flag);
    SET_ITEM (IDC_FDP_MASK14, flag);    	

    SET_ITEM_ENA (IDC_FDP_MASK3, !flag);
    SET_ITEM_ENA (IDC_FDP_MASK4, !flag);
    SET_ITEM_ENA (IDC_FDP_MASK5, !flag);
    SET_ITEM_ENA (IDC_FDP_MASK14, !flag);    
}


void CDlgFdpMask::OnChkRxLte() 
{
    BOOL flag = GET_ITEM(IDC_CHK_RX_LTE_ALL) == 1;

    SET_ITEM (IDC_FDP_MASK16, flag);
    SET_ITEM (IDC_FDP_MASK17, flag);
    SET_ITEM (IDC_FDP_MASK18, flag);

    SET_ITEM_ENA (IDC_FDP_MASK16, !flag);
    SET_ITEM_ENA (IDC_FDP_MASK17, !flag);
    SET_ITEM_ENA (IDC_FDP_MASK18, !flag);	
}

void CDlgFdpMask::OnChkTxLte() 
{
    BOOL flag = GET_ITEM(IDC_CHK_TX_LTE_ALL) == 1;

    SET_ITEM (IDC_FDP_MASK19, flag);
    SET_ITEM (IDC_FDP_MASK20, flag);
    SET_ITEM (IDC_FDP_MASK21, flag);

    SET_ITEM_ENA (IDC_FDP_MASK19, !flag);
    SET_ITEM_ENA (IDC_FDP_MASK20, !flag);
    SET_ITEM_ENA (IDC_FDP_MASK21, !flag);	
}

void CDlgFdpMask::OnDestroy() 
{
	CDialog::OnDestroy();	
#if defined(INC_FDP_MASK) // [LV]FDP
    GetWindowRect (&pMainDlg->m_wndPosFdpMask);
#endif
}

void CDlgFdpMask::OnChkUserDefMask() 
{
    pMainDlg->m_bUseUdmFile = GET_ITEM (IDC_CHK_USER_DEF_MASK);
}

void CDlgFdpMask::OnSelchangeCboUdMask() 
{
    m_cboUdMaskFile.GetLBText (m_cboUdMaskFile.GetCurSel(), pMainDlg->m_udmFile);
	LoadUDM ();	
}

