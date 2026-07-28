// ptRotateCheck_Y114.h : main header file for the ptRotateCheck_Y114 DLL
//

#pragma once

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols

/////////////////////////////////////////////////////////////////////////////
// CptRotateCheck_Y114App
// See ptRotateCheck_Y114.cpp for the implementation of this class
//

class CptRotateCheck_Y114App : public CWinApp
{
public:
	CptRotateCheck_Y114App();

// Overrides
public:
	virtual BOOL InitInstance();
	virtual int ExitInstance();

	DECLARE_MESSAGE_MAP()
};
