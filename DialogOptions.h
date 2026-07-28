#pragma once

class CisRotateCheck_Y114Inspection;

/////////////////////////////////////////////////////////////////////////////
// CDialogOptions
//
// Options-only dialog (no live result preview, matching the established
// isMedia DLL convention - measurement results go to the report/log via
// CisRotateCheck_Y114Inspection::MakeReport(), not this dialog):
//
//   - Marker Shape : Circle / Square (2 mutually-exclusive radio, manual
//     exclusivity in the OnClick handlers below, same reasoning as the
//     ChipID/SensorCal DLL family - keeps this dialog's code consistent
//     even though here the 2 radios happen to be adjacent).
//   - Tolerance(px) / Filter Radius(px) : detection window controls.
//   - 4 point nominal X/Y (P1 LeftTop ~ P4 RightBottom).
//   - Rotation spec Min/Max(deg).
//
class CDialogOptions : public CDialog
{
public:
	CDialogOptions(CisRotateCheck_Y114Inspection * pInsp, CWnd* pParent = NULL);

	enum { IDD = IDD_DIALOG_OPTIONS };

	// Re-pulls every value from m_pInsp->m_Options into this dialog's
	// controls. Called from OnInitDialog(), and again from
	// CisRotateCheck_Y114Inspection::LoadOptions() every time it actually
	// reloads from disk (see the LoadOptions() comment there).
	void	RefreshFromOptions();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void PostNcDestroy();

	// ----- Marker Shape (manual exclusivity) -----
	afx_msg void OnClickRadioMarkerCircle();
	afx_msg void OnClickRadioMarkerSquare();

	// ----- Detection tolerance / filter -----
	afx_msg void OnKillfocusEditTolerance();
	afx_msg void OnKillfocusEditFilterRadius();
	afx_msg void OnClickCheckReuseFrame();

	// ----- 4 point nominal position -----
	afx_msg void OnKillfocusEditP1X();
	afx_msg void OnKillfocusEditP1Y();
	afx_msg void OnKillfocusEditP2X();
	afx_msg void OnKillfocusEditP2Y();
	afx_msg void OnKillfocusEditP3X();
	afx_msg void OnKillfocusEditP3Y();
	afx_msg void OnKillfocusEditP4X();
	afx_msg void OnKillfocusEditP4Y();

	// ----- Rotation spec -----
	afx_msg void OnKillfocusEditSpecMin();
	afx_msg void OnKillfocusEditSpecMax();

	DECLARE_MESSAGE_MAP()

protected:
	CisRotateCheck_Y114Inspection * m_pInsp;

public:
	// ----- Marker Shape -----
	BOOL	m_bRadioMarkerCircle;
	BOOL	m_bRadioMarkerSquare;

	// ----- Detection tolerance / filter -----
	CString	m_strTolerancePx;
	CString	m_strFilterRadiusPx;
	BOOL	m_bReuseLastFrame;		// skip CaptureSingle() and reuse whatever frame a preceding image-type inspection (e.g. "rotate") already captured this cycle

	// ----- 4 point nominal position -----
	CString	m_strP1X, m_strP1Y;
	CString	m_strP2X, m_strP2Y;
	CString	m_strP3X, m_strP3Y;
	CString	m_strP4X, m_strP4Y;

	// ----- Rotation spec -----
	CString	m_strSpecMin;
	CString	m_strSpecMax;
};
