// ptRotateCheck_Y114.cpp : Defines the initialization routines for the DLL.
//

#include "stdafx.h"
#include "ptRotateCheck_Y114.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//
//	Note!
//
//		If this DLL is dynamically linked against the MFC
//		DLLs, any functions exported from this DLL which
//		call into MFC must have the AFX_MANAGE_STATE macro
//		added at the very beginning of the function.
//

/////////////////////////////////////////////////////////////////////////////
// CptRotateCheck_Y114App

BEGIN_MESSAGE_MAP(CptRotateCheck_Y114App, CWinApp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CptRotateCheck_Y114App construction

CptRotateCheck_Y114App::CptRotateCheck_Y114App()
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CptRotateCheck_Y114App object

CptRotateCheck_Y114App theApp;

BOOL CptRotateCheck_Y114App::InitInstance()
{
	switch (CoInitialize(NULL))
	{
	case E_INVALIDARG:
	case E_OUTOFMEMORY:
	case E_UNEXPECTED:
		return FALSE;
	}

	AfxEnableControlContainer();

	m_pMainWnd = new CWnd();

	return CWinApp::InitInstance();
}

int CptRotateCheck_Y114App::ExitInstance()
{
	delete m_pMainWnd;

	return CWinApp::ExitInstance();
}
