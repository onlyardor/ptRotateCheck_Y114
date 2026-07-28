// ptRotateCheck_Y114Inspection.cpp : Rotate(Z-axis) Check via 4-point marker detection
//
// See ptRotateCheck_Y114Inspection.h for the full design rationale (chart/
// marker background, detection approach validated against the user's real
// reference raw file, and the rotation-angle formula).
//

#include "stdafx.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <vector>

#include "ptRotateCheck_Y114.h"
#include "ptRotateCheck_Y114Inspection.h"
#include "DialogOptions.h"

#include "Profile.h"
#include "ImageProcessor.h"		// full CImageProcessor definition (getWidth/getHeight/getPixels) - isBase.h only forward-declares it

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#if _IS_SDK_VER >= _IS_SDK_VER_4700
#define PLOGGER		m_pInterface->GetLogger(this)
#else
#define PLOGGER		m_pInterface->GetLogger()
#endif

#define GET_NAME	m_pInterface->GetName()
#define IS_DEBUG	m_pInterface->IsDebug()
#define IS_OFFLINE	m_pInterface->IsOffline()

#ifndef M_PI
#define M_PI		3.14159265358979323846
#endif

#if _IS_SDK_VER_5000 // SDK 5.0
extern "C" IVI_EXP
int GetSdkVersion(void)
{
	return _IS_SDK_VER;
}
#endif

//////////////////////////////////////////////////////////////////////
// isMedia formatted extern function.
//////////////////////////////////////////////////////////////////////
extern "C" IVI_EXP
CisInspection * CreateInspection(LPCTSTR lpszName, CisInterface * pInterface)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());

	return new CisRotateCheck_Y114Inspection(lpszName, pInterface);
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CisRotateCheck_Y114Inspection::CisRotateCheck_Y114Inspection(LPCTSTR lpszName, CisInterface * pInterface)
: CisInspection(lpszName, IVI_INSPECTION_TYPE_IMAGE, IVI_INSPECTION_METHOD_ONCE, pInterface)
, m_bUpdatedOptions( TRUE )
, m_bOptionsLoaded( FALSE )
, m_pDlgOptions( NULL )
{
	m_key = CisBinManager::KEY(this, GetName());

	m_pInterface->GetBinManager()->AddBin(m_key, 350);

	// NOTE: this runs BEFORE LoadOptions() is ever called for the first time,
	// so OnInitDialog() only sees COption's constructor defaults here, not the
	// real saved profile values yet. m_pDlgOptions is kept so LoadOptions()
	// can push the real values into the dialog once it actually loads them
	// (see RefreshFromOptions() / the same pattern used by the ChipID/
	// SensorCal DLL family).
	m_pDlgOptions = new CDialogOptions(this);
	SetOptionDialog(m_pDlgOptions->GetSafeHwnd());
}

BOOL CisRotateCheck_Y114Inspection::SaveOptions()
{
	BOOL	bResult = CisInspection::SaveOptions();

	if(bResult && m_bUpdatedOptions)
	{
		LPCTSTR	lpszConfigName = m_pInterface->GetLotInfo()->GetConfigFilePath();
		LPCTSTR lpInspName = GetName();
		CProfile profile(lpszConfigName);

		profile.SetInt		(lpInspName,	KEY_MARKER_SHAPE,		m_Options.m_nMarkerShape);
		profile.SetString	(lpInspName,	KEY_TOLERANCE_PX,		m_Options.m_strTolerancePx);
		profile.SetString	(lpInspName,	KEY_FILTER_RADIUS_PX,	m_Options.m_strFilterRadiusPx);
		profile.SetInt		(lpInspName,	KEY_REUSE_LAST_FRAME,	m_Options.m_bReuseLastFrame);

		for (int i = 0; i < DEF_MARKER_POINT_COUNT; i++)
		{
			CString strKeyX, strKeyY;
			strKeyX.Format(KEY_NOM_X, i);
			strKeyY.Format(KEY_NOM_Y, i);
			profile.SetString(lpInspName, strKeyX, m_Options.m_strNomX[i]);
			profile.SetString(lpInspName, strKeyY, m_Options.m_strNomY[i]);
		}

		profile.SetString	(lpInspName,	KEY_SPEC_MIN,			m_Options.m_strSpecMin);
		profile.SetString	(lpInspName,	KEY_SPEC_MAX,			m_Options.m_strSpecMax);

		m_bUpdatedOptions = FALSE;
	}

	return bResult;
}

BOOL CisRotateCheck_Y114Inspection::LoadOptions()
{
	BOOL	bResult = CisInspection::LoadOptions();

	// Only pull from the on-disk profile ONCE per DLL instance (gated on
	// m_bOptionsLoaded, decoupled from the dialog's own "dirty" flag) - same
	// fix/rationale as the ChipID/SensorCal DLL family's LoadOptions().
	if (bResult && !m_bOptionsLoaded)
	{
		LPCTSTR	lpszConfigName = m_pInterface->GetLotInfo()->GetConfigFilePath();
		LPCTSTR lpInspName = GetName();
		CProfile profile(lpszConfigName);

		m_Options.m_nMarkerShape		= profile.GetInt	(lpInspName, KEY_MARKER_SHAPE,		eMarkerShape_Circle);
		m_Options.m_strTolerancePx		= profile.GetString	(lpInspName, KEY_TOLERANCE_PX,		DEF_DEFAULT_TOLERANCE_PX);
		m_Options.m_strFilterRadiusPx	= profile.GetString	(lpInspName, KEY_FILTER_RADIUS_PX,	DEF_DEFAULT_FILTER_RADIUS_PX);
		m_Options.m_bReuseLastFrame		= profile.GetInt	(lpInspName, KEY_REUSE_LAST_FRAME,	FALSE);

		static const LPCTSTR s_lpszDefX[DEF_MARKER_POINT_COUNT] = { DEF_DEFAULT_P1_X, DEF_DEFAULT_P2_X, DEF_DEFAULT_P3_X, DEF_DEFAULT_P4_X };
		static const LPCTSTR s_lpszDefY[DEF_MARKER_POINT_COUNT] = { DEF_DEFAULT_P1_Y, DEF_DEFAULT_P2_Y, DEF_DEFAULT_P3_Y, DEF_DEFAULT_P4_Y };

		for (int i = 0; i < DEF_MARKER_POINT_COUNT; i++)
		{
			CString strKeyX, strKeyY;
			strKeyX.Format(KEY_NOM_X, i);
			strKeyY.Format(KEY_NOM_Y, i);
			m_Options.m_strNomX[i] = profile.GetString(lpInspName, strKeyX, s_lpszDefX[i]);
			m_Options.m_strNomY[i] = profile.GetString(lpInspName, strKeyY, s_lpszDefY[i]);
		}

		m_Options.m_strSpecMin	= profile.GetString	(lpInspName, KEY_SPEC_MIN, DEF_EMPTY_OPTION_DEFAULT);
		m_Options.m_strSpecMax	= profile.GetString	(lpInspName, KEY_SPEC_MAX, DEF_EMPTY_OPTION_DEFAULT);

		m_bOptionsLoaded = TRUE;

		if (m_pDlgOptions != NULL)
			m_pDlgOptions->RefreshFromOptions();
	}

	return bResult;
}

BOOL CisRotateCheck_Y114Inspection::Initialize()
{
	if(!CisInspection::Initialize())	return FALSE;

	// Clear any overlay drawn on a previous shot (same pattern as the
	// isMedia "draw_and_log_sample" reference DLL) - DrawResultOverlay()
	// below repopulates it fresh every Measure().
	CisDrawable * pDrawableClr;
	if (m_pInterface->GetDrawable(this, pDrawableClr, INFINITE))
	{
		pDrawableClr->ClearOverlay();
		m_pInterface->ReleaseDrawable(pDrawableClr);
	}

	return TRUE;
}
void CisRotateCheck_Y114Inspection::Finalize()
{
	if(!GetInspectionResult())
		m_pInterface->GetBinManager()->SetResultBin(m_key);

	CisInspection::Finalize();
}

//////////////////////////////////////////////////////////////////////
// Options validation - parses every CString option field into the numeric
// value the algorithm actually needs, and fails loudly (with a specific
// log message) rather than silently falling back to some hardcoded number,
// per this DLL family's established convention that spec/position/tolerance
// values must be explicitly set by the test engineer.
//////////////////////////////////////////////////////////////////////

BOOL CisRotateCheck_Y114Inspection::ValidateOptions(int & nTolerancePx, int & nFilterRadiusPx,
	double dNomX[DEF_MARKER_POINT_COUNT], double dNomY[DEF_MARKER_POINT_COUNT],
	double & dSpecMin, double & dSpecMax)
{
	BOOL bResult = TRUE;

	nTolerancePx = _ttoi(m_Options.m_strTolerancePx);
	if (nTolerancePx <= 0)
	{
		PLOGGER->AddFormatLog(FALSE, _T("%s(%s) : Tolerance(px) is not a valid positive number ('%s')."),
			SZ_FAIL, GetName(), m_Options.m_strTolerancePx);
		bResult = FALSE;
	}

	nFilterRadiusPx = _ttoi(m_Options.m_strFilterRadiusPx);
	if (nFilterRadiusPx <= 0)
	{
		PLOGGER->AddFormatLog(FALSE, _T("%s(%s) : Filter Radius(px) is not a valid positive number ('%s')."),
			SZ_FAIL, GetName(), m_Options.m_strFilterRadiusPx);
		bResult = FALSE;
	}

	for (int i = 0; i < DEF_MARKER_POINT_COUNT; i++)
	{
		if (m_Options.m_strNomX[i].IsEmpty() || m_Options.m_strNomY[i].IsEmpty())
		{
			PLOGGER->AddFormatLog(FALSE, _T("%s(%s) : Point %d nominal X/Y is not set."), SZ_FAIL, GetName(), i + 1);
			bResult = FALSE;
			continue;
		}
		dNomX[i] = _ttof(m_Options.m_strNomX[i]);
		dNomY[i] = _ttof(m_Options.m_strNomY[i]);
	}

	if (m_Options.m_strSpecMin.IsEmpty() || m_Options.m_strSpecMax.IsEmpty())
	{
		PLOGGER->AddFormatLog(FALSE, _T("%s(%s) : Rotation spec Min/Max(deg) is not set."), SZ_FAIL, GetName());
		bResult = FALSE;
	}
	else
	{
		dSpecMin = _ttof(m_Options.m_strSpecMin);
		dSpecMax = _ttof(m_Options.m_strSpecMax);
		if (dSpecMin > dSpecMax)
		{
			PLOGGER->AddFormatLog(FALSE, _T("%s(%s) : Rotation spec Min(%.4f) > Max(%.4f)."), SZ_FAIL, GetName(), dSpecMin, dSpecMax);
			bResult = FALSE;
		}
	}

	return bResult;
}

//////////////////////////////////////////////////////////////////////
// FindMarkerCenter - see ptRotateCheck_Y114Inspection.h header comment for
// the full rationale. Self-contained (no external image-processing library
// dependency): 2x2 Bayer->mono bin, local-percentile threshold, integral-
// image box filter for the local dark-fraction map, near-peak-plateau
// centroid. All working buffers are sized to the (padded) search ROI only,
// never the full frame.
//////////////////////////////////////////////////////////////////////

namespace
{
	// 2x2 average of the (possibly Bayer-mosaiced) raw buffer at half-res
	// coordinate (hx,hy) - clamped to image bounds at the far edge.
	inline double SampleMonoHalfRes(const unsigned short * pPixels, int nWidth, int nHeight, int hx, int hy)
	{
		int x0 = hx * 2, y0 = hy * 2;
		int x1 = (x0 + 1 < nWidth ) ? x0 + 1 : nWidth  - 1;
		int y1 = (y0 + 1 < nHeight) ? y0 + 1 : nHeight - 1;
		if (x0 >= nWidth)  x0 = nWidth  - 1;
		if (y0 >= nHeight) y0 = nHeight - 1;

		double sum =	(double)pPixels[(size_t)y0 * nWidth + x0] + (double)pPixels[(size_t)y0 * nWidth + x1]
					+	(double)pPixels[(size_t)y1 * nWidth + x0] + (double)pPixels[(size_t)y1 * nWidth + x1];
		return sum / 4.0;
	}
}

BOOL CisRotateCheck_Y114Inspection::FindMarkerCenter(
	const unsigned short * pPixels, int nImgWidth, int nImgHeight,
	double dNomX, double dNomY, int nTolerancePx, int nFilterRadiusPx,
	SPointF & outCenter, double & outPeakDarkFraction, double & outShapeExtent)
{
	outCenter.x = dNomX;
	outCenter.y = dNomY;
	outPeakDarkFraction = 0.0;
	outShapeExtent = 0.0;

	const int nHalfImgW = nImgWidth  / 2;
	const int nHalfImgH = nImgHeight / 2;

	const int nHalfTol      = max(1, nTolerancePx   / 2);
	const int nHalfFilterR  = max(1, nFilterRadiusPx / 2);
	const int nPad          = nHalfFilterR + 2;		// extra margin so the box filter never reads outside the ROI buffer

	const int hNomX = (int)(dNomX / 2.0 + 0.5);
	const int hNomY = (int)(dNomY / 2.0 + 0.5);

	const int x0 = max(0, hNomX - nHalfTol - nPad);
	const int x1 = min(nHalfImgW - 1, hNomX + nHalfTol + nPad);
	const int y0 = max(0, hNomY - nHalfTol - nPad);
	const int y1 = min(nHalfImgH - 1, hNomY + nHalfTol + nPad);

	const int nRoiW = x1 - x0 + 1;
	const int nRoiH = y1 - y0 + 1;
	if (nRoiW <= 2 * nPad || nRoiH <= 2 * nPad)
		return FALSE;		// image too small / ROI fell off the edge - caller logs "not found"

	// ----- (1) build the half-res mono ROI buffer (2x2 bin) -----
	std::vector<float> roi((size_t)nRoiW * nRoiH);
	for (int y = 0; y < nRoiH; y++)
		for (int x = 0; x < nRoiW; x++)
			roi[(size_t)y * nRoiW + x] = (float)SampleMonoHalfRes(pPixels, nImgWidth, nImgHeight, x0 + x, y0 + y);

	// ----- (2) local percentile-based threshold (2nd/98th pct via histogram) -----
	float fMin = roi[0], fMax = roi[0];
	for (size_t i = 1; i < roi.size(); i++)
	{
		if (roi[i] < fMin) fMin = roi[i];
		if (roi[i] > fMax) fMax = roi[i];
	}

	const int nHistBins = 4096;
	std::vector<long> hist(nHistBins, 0);
	float fRange = ((fMax - fMin) > 1.0f) ? (fMax - fMin) : 1.0f;
	for (size_t i = 0; i < roi.size(); i++)
	{
		int b = (int)((roi[i] - fMin) / fRange * (nHistBins - 1));
		if (b < 0) b = 0;
		if (b >= nHistBins) b = nHistBins - 1;
		hist[b]++;
	}

	const long nTotalPx = (long)roi.size();
	long nAcc = 0;
	float fLo = fMin, fHi = fMax;
	BOOL bLoFound = FALSE;
	for (int b = 0; b < nHistBins; b++)
	{
		nAcc += hist[b];
		if (!bLoFound && nAcc >= nTotalPx * 2L / 100L)
		{
			fLo = fMin + fRange * b / (nHistBins - 1);
			bLoFound = TRUE;
		}
		if (nAcc >= nTotalPx * 98L / 100L)
		{
			fHi = fMin + fRange * b / (nHistBins - 1);
			break;
		}
	}
	const float fThresh = fLo + 0.5f * (fHi - fLo);

	// ----- (3) binarize (1 = dark) -----
	std::vector<unsigned char> bin((size_t)nRoiW * nRoiH);
	for (size_t i = 0; i < roi.size(); i++)
		bin[i] = (roi[i] < fThresh) ? 1 : 0;

	// ----- (4) integral image of the binary mask, for O(1) box-sum lookups -----
	std::vector<long> integ((size_t)(nRoiW + 1) * (nRoiH + 1), 0);
	for (int y = 0; y < nRoiH; y++)
	{
		for (int x = 0; x < nRoiW; x++)
		{
			long v = bin[(size_t)y * nRoiW + x];
			integ[(size_t)(y + 1) * (nRoiW + 1) + (x + 1)] =
				  integ[(size_t)y * (nRoiW + 1) + (x + 1)]
				+ integ[(size_t)(y + 1) * (nRoiW + 1) + x]
				- integ[(size_t)y * (nRoiW + 1) + x]
				+ v;
		}
	}

	auto BoxSum = [&](int xa, int ya, int xb, int yb) -> long
	{
		// inclusive box [xa,xb] x [ya,yb], already guaranteed in-bounds by the caller
		return  integ[(size_t)(yb + 1) * (nRoiW + 1) + (xb + 1)]
			  - integ[(size_t)ya       * (nRoiW + 1) + (xb + 1)]
			  - integ[(size_t)(yb + 1) * (nRoiW + 1) + xa]
			  + integ[(size_t)ya       * (nRoiW + 1) + xa];
	};

	// ----- (5) local dark-fraction map, evaluated only over the actual
	// +/-Tolerance search window (the nPad margin around it exists solely so
	// every one of these box lookups stays fully inside the ROI buffer) -----
	const int nCoreW = nRoiW - 2 * nPad;
	const int nCoreH = nRoiH - 2 * nPad;
	const long nBoxArea = (long)(2 * nHalfFilterR + 1) * (2 * nHalfFilterR + 1);

	std::vector<float> darkFrac((size_t)nCoreW * nCoreH);
	float fPeak = -1.0f;
	int nPeakX = 0, nPeakY = 0;

	for (int cy = 0; cy < nCoreH; cy++)
	{
		int y = cy + nPad;
		for (int cx = 0; cx < nCoreW; cx++)
		{
			int x = cx + nPad;
			long nSum = BoxSum(x - nHalfFilterR, y - nHalfFilterR, x + nHalfFilterR, y + nHalfFilterR);
			float frac = (float)nSum / (float)nBoxArea;
			darkFrac[(size_t)cy * nCoreW + cx] = frac;
			if (frac > fPeak)
			{
				fPeak = frac;
				nPeakX = cx;
				nPeakY = cy;
			}
		}
	}

	if (fPeak <= 0.0f)
		return FALSE;

	outPeakDarkFraction = fPeak;

	// ----- (6) sub-pixel centroid = mean of the near-peak plateau (>=92% of peak) -----
	double dSumX = 0, dSumY = 0;
	long   nCountPeak = 0;
	for (int cy = 0; cy < nCoreH; cy++)
	{
		for (int cx = 0; cx < nCoreW; cx++)
		{
			if (darkFrac[(size_t)cy * nCoreW + cx] >= 0.92f * fPeak)
			{
				dSumX += cx;
				dSumY += cy;
				nCountPeak++;
			}
		}
	}
	if (nCountPeak > 0)
	{
		double cxAvg = dSumX / nCountPeak;
		double cyAvg = dSumY / nCountPeak;
		// core-local (half-res) -> ROI-local (half-res) -> global half-res -> global full-res
		outCenter.x = (x0 + nPad + cxAvg) * 2.0;
		outCenter.y = (y0 + nPad + cyAvg) * 2.0;
	}
	else
	{
		outCenter.x = (x0 + nPad + nPeakX) * 2.0;
		outCenter.y = (y0 + nPad + nPeakY) * 2.0;
	}

	// ----- (7) shape-plausibility diagnostic: area/bbox extent on a broader
	// (>=50% of peak) mask, i.e. roughly the marker's full visible footprint -----
	int nBX0 = nCoreW, nBX1 = -1, nBY0 = nCoreH, nBY1 = -1;
	long nAreaWide = 0;
	for (int cy = 0; cy < nCoreH; cy++)
	{
		for (int cx = 0; cx < nCoreW; cx++)
		{
			if (darkFrac[(size_t)cy * nCoreW + cx] >= 0.50f * fPeak)
			{
				nAreaWide++;
				if (cx < nBX0) nBX0 = cx;
				if (cx > nBX1) nBX1 = cx;
				if (cy < nBY0) nBY0 = cy;
				if (cy > nBY1) nBY1 = cy;
			}
		}
	}
	if (nBX1 >= nBX0 && nBY1 >= nBY0)
	{
		long nBBoxArea = (long)(nBX1 - nBX0 + 1) * (long)(nBY1 - nBY0 + 1);
		outShapeExtent = (nBBoxArea > 0) ? ((double)nAreaWide / (double)nBBoxArea) : 0.0;
	}

	return TRUE;
}

//////////////////////////////////////////////////////////////////////
// ComputeRotationDeg - best-fit rotation-only alignment (all 4 points at
// once, least-squares) between the nominal and measured layouts. See the
// class header comment for the formula/derivation.
//////////////////////////////////////////////////////////////////////

double CisRotateCheck_Y114Inspection::ComputeRotationDeg(
	const SPointF nominal[DEF_MARKER_POINT_COUNT], const SPointF measured[DEF_MARKER_POINT_COUNT])
{
	SPointF cNom = { 0, 0 }, cMeas = { 0, 0 };
	for (int i = 0; i < DEF_MARKER_POINT_COUNT; i++)
	{
		cNom.x  += nominal[i].x;  cNom.y  += nominal[i].y;
		cMeas.x += measured[i].x; cMeas.y += measured[i].y;
	}
	cNom.x  /= DEF_MARKER_POINT_COUNT; cNom.y  /= DEF_MARKER_POINT_COUNT;
	cMeas.x /= DEF_MARKER_POINT_COUNT; cMeas.y /= DEF_MARKER_POINT_COUNT;

	double dCross = 0, dDot = 0;
	for (int i = 0; i < DEF_MARKER_POINT_COUNT; i++)
	{
		double ux = nominal[i].x  - cNom.x,  uy = nominal[i].y  - cNom.y;
		double vx = measured[i].x - cMeas.x, vy = measured[i].y - cMeas.y;

		dCross += ux * vy - uy * vx;
		dDot   += ux * vx + uy * vy;
	}

	double dAngleRad = atan2(dCross, dDot);
	return dAngleRad * 180.0 / M_PI;
}

//////////////////////////////////////////////////////////////////////
// Measure
//////////////////////////////////////////////////////////////////////

BOOL CisRotateCheck_Y114Inspection::MeasureTest()
{
	return TRUE;
}

BOOL CisRotateCheck_Y114Inspection::Measure()
{
	PLOGGER->AddFormatLog(TRUE, "%s(%s) : ========= Rotate(Z-axis) Check =========", SZ_PASS, GetName());

	// ----- timing instrumentation (per user report of a ~12.7s cycle time,
	// 2026-07-22) - the 4-point detection math itself is a handful of small
	// (~150x150px) ROI passes, which should take well under a millisecond
	// total; this breakdown tells us whether the time is actually going into
	// hardware capture / image acquisition (outside this DLL's control) or
	// somewhere in our own code, so log it every run for now. -----
	DWORD dwT0 = ::GetTickCount();

	int nTolerancePx = 0, nFilterRadiusPx = 0;
	double dNomX[DEF_MARKER_POINT_COUNT] = {0}, dNomY[DEF_MARKER_POINT_COUNT] = {0};
	double dSpecMin = 0, dSpecMax = 0;

	if (!ValidateOptions(nTolerancePx, nFilterRadiusPx, dNomX, dNomY, dSpecMin, dSpecMax))
	{
		SetInspectionResult(FALSE);
		return FALSE;
	}

	if (!IS_OFFLINE && !m_Options.m_bReuseLastFrame)
	{
		m_pInterface->CaptureSingle(TRUE);
	}
	else if (m_Options.m_bReuseLastFrame)
	{
		PLOGGER->AddFormatLog(TRUE, _T("[%s] Reuse Last Frame is ON - skipping CaptureSingle(), reusing the current frame."), GetName());
	}

	DWORD dwT1 = ::GetTickCount();

	CImageProcessor * pImg = m_pInterface->GetValidImageProcessor(VFMT_DEFAULT, VSEQ_DEFAULT, BAND_DEFAULT, FALSE, FALSE, NULL);
	if (pImg == NULL)
	{
		PLOGGER->AddFormatLog(FALSE, _T("%s(%s) : could not capture/acquire image"), SZ_FAIL, GetName());
		SetInspectionResult(FALSE);
		return FALSE;
	}

	DWORD dwT2 = ::GetTickCount();

	int nImgWidth  = pImg->getWidth();
	int nImgHeight = pImg->getHeight();
	const unsigned short * pPixels = (const unsigned short *)pImg->getPixels();

	static const LPCTSTR s_lpszPtLabel[DEF_MARKER_POINT_COUNT] = { _T("P1(LT)"), _T("P2(RT)"), _T("P3(LB)"), _T("P4(RB)") };
	LPCTSTR lpszShapeName = (m_Options.m_nMarkerShape == eMarkerShape_Circle) ? _T("Circle") : _T("Square");

	SPointF nominal[DEF_MARKER_POINT_COUNT], measured[DEF_MARKER_POINT_COUNT];
	BOOL bFoundPoint[DEF_MARKER_POINT_COUNT] = { FALSE, FALSE, FALSE, FALSE };
	BOOL bAllFound = TRUE;

	for (int i = 0; i < DEF_MARKER_POINT_COUNT; i++)
	{
		nominal[i].x = dNomX[i];
		nominal[i].y = dNomY[i];

		SPointF center;
		double dPeak = 0, dExtent = 0;
		BOOL bFoundThis = FindMarkerCenter(pPixels, nImgWidth, nImgHeight, dNomX[i], dNomY[i],
			nTolerancePx, nFilterRadiusPx, center, dPeak, dExtent);

		BOOL bPeakOk = bFoundThis && (dPeak >= DEF_MIN_PEAK_DARKFRACTION);

		double dExtMin = (m_Options.m_nMarkerShape == eMarkerShape_Circle) ? DEF_SHAPE_EXTENT_CIRCLE_MIN : DEF_SHAPE_EXTENT_SQUARE_MIN;
		double dExtMax = (m_Options.m_nMarkerShape == eMarkerShape_Circle) ? DEF_SHAPE_EXTENT_CIRCLE_MAX : DEF_SHAPE_EXTENT_SQUARE_MAX;
		BOOL bShapeOk = bPeakOk && (dExtent >= dExtMin && dExtent <= dExtMax);

		measured[i] = center;
		bFoundPoint[i] = bPeakOk && bShapeOk;
		m_Options.m_strRPT_MeasX[i].Format(_T("%.2f"), center.x);
		m_Options.m_strRPT_MeasY[i].Format(_T("%.2f"), center.y);

		PLOGGER->AddFormatLog(bPeakOk && bShapeOk,
			_T("[%s] %s : Nominal(%.0f,%.0f) Tol=+-%d -> Measured(%.2f,%.2f), PeakDarkFrac=%.2f, ShapeExtent=%.2f(%s) => %s"),
			GetName(), s_lpszPtLabel[i], dNomX[i], dNomY[i], nTolerancePx, center.x, center.y,
			dPeak, dExtent, lpszShapeName, (bPeakOk && bShapeOk) ? SZ_PASS : SZ_FAIL);

		if (!bPeakOk)
		{
			PLOGGER->AddFormatLog(FALSE, _T("%s(%s) : %s marker not found within +-%d tolerance (PeakDarkFrac=%.2f < %.2f)"),
				SZ_FAIL, GetName(), s_lpszPtLabel[i], nTolerancePx, dPeak, DEF_MIN_PEAK_DARKFRACTION);
			bAllFound = FALSE;
		}
		else if (!bShapeOk)
		{
			PLOGGER->AddFormatLog(FALSE, _T("%s(%s) : %s blob shape extent %.2f is outside the expected %s range [%.2f, %.2f] - check the Marker Shape setting / image quality"),
				SZ_FAIL, GetName(), s_lpszPtLabel[i], dExtent, lpszShapeName, dExtMin, dExtMax);
			bAllFound = FALSE;
		}
	}

	delete pImg;

	DWORD dwT3 = ::GetTickCount();

	if (!bAllFound)
	{
		m_Options.m_strRPT_RotationDeg = _T("");
		DrawResultOverlay(measured, bFoundPoint, FALSE, 0.0);

		DWORD dwT4 = ::GetTickCount();
		PLOGGER->AddFormatLog(TRUE, _T("[%s] Timing(ms) : Capture=%lu, GetImage=%lu, Detect(4pt)=%lu, Draw=%lu, TOTAL=%lu"),
			GetName(), dwT1 - dwT0, dwT2 - dwT1, dwT3 - dwT2, dwT4 - dwT3, dwT4 - dwT0);

		SetInspectionResult(FALSE);
		return FALSE;
	}

	double dRotationDeg = ComputeRotationDeg(nominal, measured);
	m_Options.m_strRPT_RotationDeg.Format(_T("%.4f"), dRotationDeg);

	BOOL bSpecPass = (dRotationDeg >= dSpecMin && dRotationDeg <= dSpecMax);

	PLOGGER->AddFormatLog(bSpecPass, _T("[%s] Rotation(Z-axis) = %.4f deg  (Spec %.4f ~ %.4f) => %s"),
		GetName(), dRotationDeg, dSpecMin, dSpecMax, bSpecPass ? SZ_PASS : SZ_FAIL);

	DrawResultOverlay(measured, bFoundPoint, TRUE, dRotationDeg);

	DWORD dwT4 = ::GetTickCount();
	PLOGGER->AddFormatLog(TRUE, _T("[%s] Timing(ms) : Capture=%lu, GetImage=%lu, Detect(4pt)=%lu, Rotation+Draw=%lu, TOTAL=%lu"),
		GetName(), dwT1 - dwT0, dwT2 - dwT1, dwT3 - dwT2, dwT4 - dwT3, dwT4 - dwT0);

	SetInspectionResult(bSpecPass);

	return bSpecPass;
}

//////////////////////////////////////////////////////////////////////
// DrawResultOverlay - IVI live-screen overlay (see draw_and_log_sample
// reference DLL for the CisDrawable API this is built on: GetDrawable() /
// StartDraw() / DrawEllipse() / DrawLine() / DrawText() / FinishDraw() /
// ReleaseDrawable(); ClearOverlay() itself is called once per shot from
// Initialize(), not here).
//
// Per user's own hand-annotated reference screenshot (2026-07-22): a blue
// circle at each successfully-found marker, and - only once all 4 points
// are found - the blue rectangle connecting them (LT-RT-RB-LB-LT) plus a
// "deg = x.xxxx" readout centered inside that rectangle.
//////////////////////////////////////////////////////////////////////

void CisRotateCheck_Y114Inspection::DrawResultOverlay(
	const SPointF measured[DEF_MARKER_POINT_COUNT], const BOOL bFoundPoint[DEF_MARKER_POINT_COUNT],
	BOOL bAllFound, double dRotationDeg)
{
	CisDrawable * pDrawable;
	BOOL bGotDrawable = m_pInterface->GetDrawable(this, pDrawable, INFINITE);

	PLOGGER->AddFormatLog(bGotDrawable, _T("[%s] DrawResultOverlay : GetDrawable() => %s"),
		GetName(), bGotDrawable ? _T("OK") : _T("FAIL"));

	if (!bGotDrawable)
		return;

	pDrawable->StartDraw();

	// ----- a blue circle at every successfully-found marker -----
	int nDrawnCircles = 0;
	for (int i = 0; i < DEF_MARKER_POINT_COUNT; i++)
	{
		if (!bFoundPoint[i])
			continue;

		CRect rcMarker(
			(int)(measured[i].x - DEF_DRAW_MARKER_RADIUS_PX), (int)(measured[i].y - DEF_DRAW_MARKER_RADIUS_PX),
			(int)(measured[i].x + DEF_DRAW_MARKER_RADIUS_PX), (int)(measured[i].y + DEF_DRAW_MARKER_RADIUS_PX));

		pDrawable->DrawEllipse(rcMarker, PS_SOLID, DEF_DRAW_PEN_WIDTH, COLOR_BLUE);
		nDrawnCircles++;
	}

	// ----- connecting rectangle + rotation readout, only once all 4 points
	// were actually found (matches the reference screenshot, a PASS case) -----
	if (bAllFound)
	{
		static const int s_nOrder[5] = { ePt_LeftTop, ePt_RightTop, ePt_RightBottom, ePt_LeftBottom, ePt_LeftTop };

		for (int i = 0; i < 4; i++)
		{
			CPoint ptStart((int)measured[s_nOrder[i]].x,     (int)measured[s_nOrder[i]].y);
			CPoint ptEnd  ((int)measured[s_nOrder[i + 1]].x, (int)measured[s_nOrder[i + 1]].y);

			pDrawable->DrawLine(&ptStart, &ptEnd, PS_SOLID, DEF_DRAW_PEN_WIDTH, COLOR_BLUE);
		}

		double dCenterX = (measured[0].x + measured[1].x + measured[2].x + measured[3].x) / 4.0;
		double dCenterY = (measured[0].y + measured[1].y + measured[2].y + measured[3].y) / 4.0;

		// per user request 2026-07-22: push the text down below the
		// rectangle's center by DEF_DRAW_TEXT_Y_OFFSET(50px), rather than
		// dead-centering it inside the rectangle.
		double dTextY = dCenterY + DEF_DRAW_TEXT_Y_OFFSET;

		CString strDegText;
		strDegText.Format(_T("deg = %.4f"), dRotationDeg);

		CRect rcText(
			(int)(dCenterX - DEF_DRAW_TEXT_HALF_W), (int)(dTextY - DEF_DRAW_TEXT_HALF_H),
			(int)(dCenterX + DEF_DRAW_TEXT_HALF_W), (int)(dTextY + DEF_DRAW_TEXT_HALF_H));

		// Bigger font (per user request, "글씨 크기를 좀 키워줘"): scale up the
		// SDK's own resolution-based DEF_FONT_SIZE().
		int nFontSize = (int)(DEF_FONT_SIZE(m_pInterface->GetVerRes()) * DEF_DRAW_TEXT_FONT_SCALE);

		// Bolder (per user request, "진하게 해줘"): CisDrawable::DrawText() has
		// no font-weight parameter (see draw_and_log_sample reference - only
		// text/rect/format/size/color), so simulate bold the same way a lot
		// of simple overlay APIs do - re-stroke the identical string at a few
		// small pixel offsets around the true position, thickening the
		// rendered strokes.
		static const int s_nBoldOffset[5][2] =
		{
			{ 0, 0 },
			{  DEF_DRAW_TEXT_BOLD_STROKE_PX, 0 }, { -DEF_DRAW_TEXT_BOLD_STROKE_PX, 0 },
			{ 0,  DEF_DRAW_TEXT_BOLD_STROKE_PX }, { 0, -DEF_DRAW_TEXT_BOLD_STROKE_PX },
		};

		for (int b = 0; b < 5; b++)
		{
			CRect rcTextStroke = rcText;
			rcTextStroke.OffsetRect(s_nBoldOffset[b][0], s_nBoldOffset[b][1]);

			// DT_NOCLIP : plain Win32 DrawText() clips output to the given rect
			// by default - without this flag, a font this large relative to
			// rcText's size gets visibly cut off (this was the actual cause
			// of the "only shows '1.'" bug, not the box dimensions).
			pDrawable->DrawText(strDegText, strDegText.GetLength(), rcTextStroke,
				DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP, nFontSize, COLOR_BLUE);
		}

		PLOGGER->AddFormatLog(TRUE, _T("[%s] DrawResultOverlay : drew %d circle(s) + rectangle(center %.0f,%.0f) + text '%s' at (%.0f,%.0f), fontSize=%d"),
			GetName(), nDrawnCircles, dCenterX, dCenterY, strDegText, dCenterX, dTextY, nFontSize);
	}
	else
	{
		PLOGGER->AddFormatLog(TRUE, _T("[%s] DrawResultOverlay : drew %d circle(s), no rectangle/text (not all 4 points found)"),
			GetName(), nDrawnCircles);
	}

	pDrawable->FinishDraw();

	m_pInterface->ReleaseDrawable(pDrawable);
}

//////////////////////////////////////////////////////////////////////
// Report
//////////////////////////////////////////////////////////////////////

LPCTSTR CisRotateCheck_Y114Inspection::GetReportHeaders()
{
	MakeReport();
	return m_strHeaders;
}
LPCTSTR CisRotateCheck_Y114Inspection::GetReportLowerLimits()
{
	MakeReport();
	return m_strLowerLimits;
}
LPCTSTR CisRotateCheck_Y114Inspection::GetReportUpperLimits()
{
	MakeReport();
	return m_strUpperLimits;
}
LPCTSTR CisRotateCheck_Y114Inspection::GetReportContents()
{
	MakeReport();
	return m_strContents;
}
void CisRotateCheck_Y114Inspection::MakeReport()
{
	m_strHeaders.Format(_T("P1_X, P1_Y, P2_X, P2_Y, P3_X, P3_Y, P4_X, P4_Y, RotationDeg"));
	m_strLowerLimits.Format(_T(",,,,,,,,%s"), m_Options.m_strSpecMin);
	m_strUpperLimits.Format(_T(",,,,,,,,%s"), m_Options.m_strSpecMax);

	m_strContents.Format(_T("%s,%s,%s,%s,%s,%s,%s,%s,%s"),
		m_Options.m_strRPT_MeasX[ePt_LeftTop],		m_Options.m_strRPT_MeasY[ePt_LeftTop],
		m_Options.m_strRPT_MeasX[ePt_RightTop],	m_Options.m_strRPT_MeasY[ePt_RightTop],
		m_Options.m_strRPT_MeasX[ePt_LeftBottom],	m_Options.m_strRPT_MeasY[ePt_LeftBottom],
		m_Options.m_strRPT_MeasX[ePt_RightBottom],	m_Options.m_strRPT_MeasY[ePt_RightBottom],
		m_Options.m_strRPT_RotationDeg
	);
}
