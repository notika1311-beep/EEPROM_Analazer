// R2D.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "R2D.h"
#include "R2DDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CR2DApp

BEGIN_MESSAGE_MAP(CR2DApp, CWinApp)
	//{{AFX_MSG_MAP(CR2DApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
	ON_COMMAND(ID_ACCELERATOR32831, &CR2DApp::OnAccelerator32831)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CR2DApp construction

CR2DApp::CR2DApp()
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CR2DApp object

CR2DApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CR2DApp initialization

BOOL CR2DApp::InitInstance()
{
	if (!AfxSocketInit())
	{
		AfxMessageBox(IDP_SOCKETS_INIT_FAILED);
		return FALSE;
	}
    
	AfxEnableControlContainer();

	// Standard initialization
	// If you are not using these features and wish to reduce the size
	//  of your final executable, you should remove from the following
	//  the specific initialization routines you do not need.

#ifdef _AFXDLL
#pragma warning(suppress:4996) // warning C4996: 'CWinApp::Enable3dControls': CWinApp::Enable3dControls is no longer needed. You should remove this call.
	Enable3dControls();			// Call this when using MFC in a shared DLL
#else
	Enable3dControlsStatic();	// Call this when linking to MFC statically
#endif

	CR2DDlg dlg;
	m_pMainWnd = &dlg;
	// BMSMMDrv.dll 관련 예외설정 > win32 Exceptions에서 제외
	int nResponse = dlg.DoModal();
	if (nResponse == IDOK)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with OK
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with Cancel
	}

	// Since the dialog has been closed, return FALSE so that we exit the
	//  application, rather than start the application's message pump.
	return FALSE;
}


void CR2DApp::OnAccelerator32831()
{
	// AfxMessageBox("[Filter] OnAccelerator32831");
	// TODO: 여기에 명령 처리기 코드를 추가합니다.
}
