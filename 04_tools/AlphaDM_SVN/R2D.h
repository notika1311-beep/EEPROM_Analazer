// R2D.h : main header file for the R2D application
//

#if !defined(AFX_R2D_H__1FA11A09_8CCD_4001_AF77_C66D985EBF20__INCLUDED_)
#define AFX_R2D_H__1FA11A09_8CCD_4001_AF77_C66D985EBF20__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols
#include "Define.h"			// main Define

extern void DPRINT (char *fmt,...);

/////////////////////////////////////////////////////////////////////////////
// CR2DApp:
// See R2D.cpp for the implementation of this class
//

class CR2DApp : public CWinApp
{
public:
	CR2DApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CR2DApp)
	public:
	virtual BOOL InitInstance();
	//}}AFX_VIRTUAL

// Implementation

	//{{AFX_MSG(CR2DApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
	afx_msg void OnAccelerator32831();
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_R2D_H__1FA11A09_8CCD_4001_AF77_C66D985EBF20__INCLUDED_)
