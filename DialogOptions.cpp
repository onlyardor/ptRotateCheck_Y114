// DialogOptions.cpp : options dialog for ptRotateCheck_Y114
//

#include "stdafx.h"
#include "ptRotateCheck_Y114.h"
#include "ptRotateCheck_Y114Inspection.h"
#include "DialogOptions.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CDialogOptions

CDialogOptions::CDialogOptions(CisRotateCheck_Y114Inspection * pInsp, CWnd* pParent /*=NULL*/)
	: CDialog(CDialogOptions::IDD, pParent)
	, m_pInsp(pInsp)
{
	m_bRadioMarkerCircle	= TRUE;
	m_bRadioMarkerSquare	= FALSE;

	m_strTolerancePx		= _T("");
	m_strFilterRadiusPx	= _T("");
	m_bReuseLastFrame		= FALSE;

	m_strP1X = _T(""); m_strP1Y = _T("");
	m_strP2X = _T(""); m_strP2Y = _T("");
	m_strP3X = _T(""); m_strP3Y = _T("");
	m_strP4X = _T(""); m_strP4Y = _T("");

	m_strSpecMin = _T("");
	m_strSpecMax = _T("");

	Create(IDD, pParent);
}

void CDialogOptions::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);

	DDX_Check(pDX,	IDC_RADIO_MARKER_CIRCLE,	m_bRadioMarkerCircle);
	DDX_Check(pDX,	IDC_RADIO_MARKER_SQUARE,	m_bRadioMarkerSquare);

	DDX_Text(pDX,	IDC_EDIT_TOLERANCE,		m_strTolerancePx);
	DDX_Text(pDX,	IDC_EDIT_FILTER_RADIUS,	m_strFilterRadiusPx);
	DDX_Check(pDX,	IDC_CHECK_REUSE_FRAME,	m_bReuseLastFrame);

	DDX_Text(pDX,	IDC_EDIT_P1_X,	m_strP1X);
	DDX_Text(pDX,	IDC_EDIT_P1_Y,	m_strP1Y);
	DDX_Text(pDX,	IDC_EDIT_P2_X,	m_strP2X);
	DDX_Text(pDX,	IDC_EDIT_P2_Y,	m_strP2Y);
	DDX_Text(pDX,	IDC_EDIT_P3_X,	m_strP3X);
	DDX_Text(pDX,	IDC_EDIT_P3_Y,	m_strP3Y);
	DDX_Text(pDX,	IDC_EDIT_P4_X,	m_strP4X);
	DDX_Text(pDX,	IDC_EDIT_P4_Y,	m_strP4Y);

	DDX_Text(pDX,	IDC_EDIT_SPEC_MIN,	m_strSpecMin);
	DDX_Text(pDX,	IDC_EDIT_SPEC_MAX,	m_strSpecMax);
}

BEGIN_MESSAGE_MAP(CDialogOptions, CDialog)
	ON_BN_CLICKED(IDC_RADIO_MARKER_CIRCLE,		OnClickRadioMarkerCircle)
	ON_BN_CLICKED(IDC_RADIO_MARKER_SQUARE,		OnClickRadioMarkerSquare)

	ON_EN_KILLFOCUS(IDC_EDIT_TOLERANCE,		OnKillfocusEditTolerance)
	ON_EN_KILLFOCUS(IDC_EDIT_FILTER_RADIUS,	OnKillfocusEditFilterRadius)
	ON_BN_CLICKED(IDC_CHECK_REUSE_FRAME,		OnClickCheckReuseFrame)

	ON_EN_KILLFOCUS(IDC_EDIT_P1_X,	OnKillfocusEditP1X)
	ON_EN_KILLFOCUS(IDC_EDIT_P1_Y,	OnKillfocusEditP1Y)
	ON_EN_KILLFOCUS(IDC_EDIT_P2_X,	OnKillfocusEditP2X)
	ON_EN_KILLFOCUS(IDC_EDIT_P2_Y,	OnKillfocusEditP2Y)
	ON_EN_KILLFOCUS(IDC_EDIT_P3_X,	OnKillfocusEditP3X)
	ON_EN_KILLFOCUS(IDC_EDIT_P3_Y,	OnKillfocusEditP3Y)
	ON_EN_KILLFOCUS(IDC_EDIT_P4_X,	OnKillfocusEditP4X)
	ON_EN_KILLFOCUS(IDC_EDIT_P4_Y,	OnKillfocusEditP4Y)

	ON_EN_KILLFOCUS(IDC_EDIT_SPEC_MIN,	OnKillfocusEditSpecMin)
	ON_EN_KILLFOCUS(IDC_EDIT_SPEC_MAX,	OnKillfocusEditSpecMax)
END_MESSAGE_MAP()

BOOL CDialogOptions::OnInitDialog()
{
	CDialog::OnInitDialog();

	RefreshFromOptions();

	return TRUE;
}

// Pulls every option value from m_pInsp->m_Options into the dialog's
// controls. Called once from OnInitDialog(), and AGAIN from
// CisRotateCheck_Y114Inspection::LoadOptions() every time it actually
// reloads values from disk - see the LoadOptions() comment in
// ptRotateCheck_Y114Inspection.cpp (this dialog is created inside the
// Inspection constructor, before LoadOptions() is ever called for the first
// time, so without this re-push it would keep showing stale
// constructor-time defaults forever).
void CDialogOptions::RefreshFromOptions()
{
	m_bRadioMarkerCircle	= (m_pInsp->m_Options.m_nMarkerShape == eMarkerShape_Circle);
	m_bRadioMarkerSquare	= (m_pInsp->m_Options.m_nMarkerShape == eMarkerShape_Square);

	m_strTolerancePx		= m_pInsp->m_Options.m_strTolerancePx;
	m_strFilterRadiusPx	= m_pInsp->m_Options.m_strFilterRadiusPx;
	m_bReuseLastFrame		= m_pInsp->m_Options.m_bReuseLastFrame;

	m_strP1X = m_pInsp->m_Options.m_strNomX[ePt_LeftTop];		m_strP1Y = m_pInsp->m_Options.m_strNomY[ePt_LeftTop];
	m_strP2X = m_pInsp->m_Options.m_strNomX[ePt_RightTop];		m_strP2Y = m_pInsp->m_Options.m_strNomY[ePt_RightTop];
	m_strP3X = m_pInsp->m_Options.m_strNomX[ePt_LeftBottom];	m_strP3Y = m_pInsp->m_Options.m_strNomY[ePt_LeftBottom];
	m_strP4X = m_pInsp->m_Options.m_strNomX[ePt_RightBottom];	m_strP4Y = m_pInsp->m_Options.m_strNomY[ePt_RightBottom];

	m_strSpecMin = m_pInsp->m_Options.m_strSpecMin;
	m_strSpecMax = m_pInsp->m_Options.m_strSpecMax;

	// Show the inspection name in the group box caption, e.g. "[ RotateCheck ]"
	CString strGroupCaption;
	strGroupCaption.Format(_T("[ %s ]"), m_pInsp->GetName());
	GetDlgItem(IDC_GROUP_NAME)->SetWindowText(strGroupCaption);

	UpdateData(FALSE);
}

// ----- Marker Shape: manual mutual exclusivity (BS_RADIOBUTTON, not
// BS_AUTORADIOBUTTON - kept consistent with the rest of this DLL family's
// dialogs even though there's no non-radio control interspersed here) -----
void CDialogOptions::OnClickRadioMarkerCircle()
{
	m_bRadioMarkerCircle = TRUE;
	m_bRadioMarkerSquare = FALSE;
	UpdateData(FALSE);

	m_pInsp->m_Options.m_nMarkerShape = eMarkerShape_Circle;
	m_pInsp->m_bUpdatedOptions = TRUE;
}

void CDialogOptions::OnClickRadioMarkerSquare()
{
	m_bRadioMarkerCircle = FALSE;
	m_bRadioMarkerSquare = TRUE;
	UpdateData(FALSE);

	m_pInsp->m_Options.m_nMarkerShape = eMarkerShape_Square;
	m_pInsp->m_bUpdatedOptions = TRUE;
}

// ----- Detection tolerance / filter -----
void CDialogOptions::OnKillfocusEditTolerance()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_strTolerancePx = m_strTolerancePx;
	m_pInsp->m_bUpdatedOptions = TRUE;
}

void CDialogOptions::OnKillfocusEditFilterRadius()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_strFilterRadiusPx = m_strFilterRadiusPx;
	m_pInsp->m_bUpdatedOptions = TRUE;
}

void CDialogOptions::OnClickCheckReuseFrame()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_bReuseLastFrame = m_bReuseLastFrame;
	m_pInsp->m_bUpdatedOptions = TRUE;
}

// ----- 4 point nominal position -----
void CDialogOptions::OnKillfocusEditP1X()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_strNomX[ePt_LeftTop] = m_strP1X;
	m_pInsp->m_bUpdatedOptions = TRUE;
}
void CDialogOptions::OnKillfocusEditP1Y()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_strNomY[ePt_LeftTop] = m_strP1Y;
	m_pInsp->m_bUpdatedOptions = TRUE;
}
void CDialogOptions::OnKillfocusEditP2X()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_strNomX[ePt_RightTop] = m_strP2X;
	m_pInsp->m_bUpdatedOptions = TRUE;
}
void CDialogOptions::OnKillfocusEditP2Y()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_strNomY[ePt_RightTop] = m_strP2Y;
	m_pInsp->m_bUpdatedOptions = TRUE;
}
void CDialogOptions::OnKillfocusEditP3X()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_strNomX[ePt_LeftBottom] = m_strP3X;
	m_pInsp->m_bUpdatedOptions = TRUE;
}
void CDialogOptions::OnKillfocusEditP3Y()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_strNomY[ePt_LeftBottom] = m_strP3Y;
	m_pInsp->m_bUpdatedOptions = TRUE;
}
void CDialogOptions::OnKillfocusEditP4X()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_strNomX[ePt_RightBottom] = m_strP4X;
	m_pInsp->m_bUpdatedOptions = TRUE;
}
void CDialogOptions::OnKillfocusEditP4Y()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_strNomY[ePt_RightBottom] = m_strP4Y;
	m_pInsp->m_bUpdatedOptions = TRUE;
}

// ----- Rotation spec -----
void CDialogOptions::OnKillfocusEditSpecMin()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_strSpecMin = m_strSpecMin;
	m_pInsp->m_bUpdatedOptions = TRUE;
}
void CDialogOptions::OnKillfocusEditSpecMax()
{
	UpdateData(TRUE);
	m_pInsp->m_Options.m_strSpecMax = m_strSpecMax;
	m_pInsp->m_bUpdatedOptions = TRUE;
}

void CDialogOptions::PostNcDestroy()
{
	// Clear the Inspection's back-pointer first so LoadOptions() can never
	// call RefreshFromOptions() on an about-to-be-deleted/dangling dialog.
	if (m_pInsp != NULL && m_pInsp->m_pDlgOptions == this)
		m_pInsp->m_pDlgOptions = NULL;

	delete this;
}
