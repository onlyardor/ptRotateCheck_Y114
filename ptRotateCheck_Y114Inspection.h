// ptRotateCheck_Y114Inspection.h : interface for the CisRotateCheck_Y114Inspection class.
//
// Measures the mechanical/optical rotation (roll, around the Z / optical
// axis) of the captured image by locating 4 fiducial marker positions on a
// checkerboard-style chart and fitting the best rotation angle between the
// user-entered nominal (ideal, non-rotated) 4-point layout and the actually
// measured 4-point layout.
//
// ----- Chart / marker background (per user, 2026-07-22) -----
//   Target: "ypsilon_wide_sk22_chart" fisheye checkerboard chart. 4 solid
//   marker dots (Circle, or on some chart variants a filled Square) are
//   printed near 4 known-ish grid locations - P1(LeftTop) P2(RightTop)
//   P3(LeftBottom) P4(RightBottom). Because chart/mount placement varies
//   shot-to-shot, each marker's real position can drift noticeably from its
//   nominal design position (confirmed via analysis of the user's reference
//   raw file: real offsets up to ~60px), so each point is searched within a
//   user-adjustable +/-Tolerance window (default 100px, freely changeable to
//   200/250/etc - per user request 2026-07-22) around its nominal (X,Y).
//
// ----- Detection approach (confirmed against the user's actual uploaded raw
//   file, "ypsilon_wide_sk22_chart.raw", 5120x3840 10bit Bayer raw,
//   2026-07-22 - see FindMarkerCenter() in the .cpp for the implementation) -----
//   The marker is typically LARGER than one checkerboard cell and always the
//   same color (black) as the checker squares, so it visually FUSES with
//   whichever checker diamond(s) it overlaps - a plain "largest dark blob"
//   centroid is measurably biased by these fused checker "wings" (confirmed
//   by prototyping against the real file: naive largest-blob centroid landed
//   up to ~40px off the visual marker center). The robust fix (also
//   confirmed by prototyping, visually verified against the real raw file):
//   compute, for every pixel in the search window, the LOCAL fraction of
//   dark pixels within a disk whose radius approximates one checker period
//   (the "Filter Radius" option) - a plain checkerboard region can never
//   sustain a high dark-fraction over an area that large (it always
//   straddles both colors at that scale), but the marker (being bigger than
//   one cell) does, so the local dark-fraction map peaks sharply and
//   specifically at the marker center. The centroid of the near-peak
//   plateau (>=92% of the window's peak value) is taken as the sub-pixel
//   marker position.
//
//   Bayer raw input is first averaged 2x2 (e.g. RGGB->mono, half
//   resolution) purely to remove per-channel CFA sensitivity ripple before
//   thresholding - a harmless no-op in effect if the source image already
//   happens to be mono.
//
// ----- Rotation value (per user, 2026-07-22: "the image rotation around the
//   Z (optical axis)") -----
//   Best-fit rotation-only 2D alignment (a restricted orthogonal Procrustes /
//   Kabsch fit) between the 4 nominal points and the 4 measured points:
//     angle = atan2( sum_i(u_i x v_i) , sum_i(u_i . v_i) )
//   where u_i/v_i are the nominal/measured points relative to their own
//   centroids. This uses all 4 points together (least-squares) - it is not
//   just a single edge/diagonal angle - is insensitive to any single point's
//   own small measurement noise, and does not require the 4 points to form a
//   perfect rectangle. See ComputeRotationDeg() in the .cpp. Positive angle =
//   measured layout is rotated clockwise vs nominal, in image pixel
//   coordinates (Y axis down).
//
//////////////////////////////////////////////////////////////////////

#pragma once

#define DEF_MARKER_POINT_COUNT				4

enum eMarkerShape
{
	eMarkerShape_Circle = 0,
	eMarkerShape_Square,
};

// index order matches the layout the user described: LT, RT, LB, RB
enum
{
	ePt_LeftTop = 0,
	ePt_RightTop,
	ePt_LeftBottom,
	ePt_RightBottom,
};

#define DEF_DEFAULT_TOLERANCE_PX			_T("100")		// +/- search window half-size (px, full-res), user-adjustable (100/200/250/...)
#define DEF_DEFAULT_FILTER_RADIUS_PX		_T("53")		// local dark-fraction disk radius (px, full-res) ~= 1 checker period, confirmed against the reference chart

// Default nominal 4-point layout, per user-provided values (2026-07-22) -
// freely editable per model/chart in the options dialog, same as every
// other module/board-varying value in this DLL family.
#define DEF_DEFAULT_P1_X	_T("1700")
#define DEF_DEFAULT_P1_Y	_T("1050")
#define DEF_DEFAULT_P2_X	_T("3700")
#define DEF_DEFAULT_P2_Y	_T("1050")
#define DEF_DEFAULT_P3_X	_T("1700")
#define DEF_DEFAULT_P3_Y	_T("2500")
#define DEF_DEFAULT_P4_X	_T("3700")
#define DEF_DEFAULT_P4_Y	_T("2500")

// Rotation spec Min/Max(deg) - NO hardcoded default (established isMedia
// convention): must be entered by the test engineer before this inspection
// can pass/fail meaningfully.
#define DEF_EMPTY_OPTION_DEFAULT			_T("")

// Shape-plausibility check ranges (extent = blob area / bounding-box area,
// measured on the >=50%-of-peak dark-fraction mask). Inherent to marker
// GEOMETRY (not module/board specific) - unlike the tolerance/filter/spec
// values above, these are fixed constants rather than user-editable options
// (same convention as e.g. DEF_XTC_* in the ChipID/SensorCal DLL family).
// (min widened to 0.50, from an initial 0.55, after validating against the
// user's real reference raw file - one of its 4 real markers measured 0.57,
// too close to a tighter bound for comfortable margin.)
#define DEF_SHAPE_EXTENT_CIRCLE_MIN			0.50
#define DEF_SHAPE_EXTENT_CIRCLE_MAX			0.92
#define DEF_SHAPE_EXTENT_SQUARE_MIN			0.85
#define DEF_SHAPE_EXTENT_SQUARE_MAX			1.05

// Below this local peak dark-fraction, there is no plausible marker inside
// the search window at all (empty/blown-out ROI, wrong tolerance, wrong
// nominal position, etc.) - treated as "marker not found" (NG).
#define DEF_MIN_PEAK_DARKFRACTION			0.55

// ----- IVI screen overlay (CisDrawable) draw style - per user's own
// hand-annotated reference screenshot, 2026-07-22: blue marker circles,
// blue connecting rectangle, "deg = x.xxxx" text centered inside it. -----
#define DEF_DRAW_MARKER_RADIUS_PX			60		// blue circle radius drawn at each found marker
#define DEF_DRAW_PEN_WIDTH					6		// line/ellipse pen thickness
// 2026-07-22 FIX: the previous 3.0x-scale attempt got visibly clipped to
// just "1." on screen - root cause was NOT the box size, it was that plain
// Win32 DrawText() (which CisDrawable::DrawText wraps) CLIPS output to the
// given rect by default whenever DT_NOCLIP isn't in the format flags. See
// the DT_NOCLIP flag added at the DrawText() call site in the .cpp - that is
// the actual fix; HALF_W/H below only need to be "reasonable", not exact.
#define DEF_DRAW_TEXT_HALF_W				260		// text bounding box half-width/height (only affects centering pivot now that DT_NOCLIP is set - not a hard clip boundary)
#define DEF_DRAW_TEXT_HALF_H				110
#define DEF_DRAW_TEXT_Y_OFFSET				300		// per user request 2026-07-22: push the "deg = x.xxxx" text down from the rectangle's center by this many px (100 -> 200 -> 50 -> 300)
#define DEF_DRAW_TEXT_FONT_SCALE			2.0		// multiplier over DEF_FONT_SIZE(), per user request 2026-07-22 ("글씨 크기를 좀 키워줘" -> 1.8 -> "더 키워줘" -> 3.0 -> "너무 크다, 쫌만 줄여줘" -> 2.0)
#define DEF_DRAW_TEXT_BOLD_STROKE_PX		3		// CisDrawable::DrawText() has no bold/weight parameter (see draw_and_log_sample reference) - simulate bold by re-stroking the text at small pixel offsets around the true position

#define SUB_ISMEDIA_KEY						(_T("Software\\isMedia"))

#define KEY_MARKER_SHAPE					_T("MARKER_SHAPE")
#define KEY_TOLERANCE_PX					_T("TOLERANCE_PX")
#define KEY_FILTER_RADIUS_PX				_T("FILTER_RADIUS_PX")
#define KEY_REUSE_LAST_FRAME				_T("REUSE_LAST_FRAME")
#define KEY_NOM_X							_T("NOM_X_%d")
#define KEY_NOM_Y							_T("NOM_Y_%d")
#define KEY_SPEC_MIN						_T("SPEC_MIN")
#define KEY_SPEC_MAX						_T("SPEC_MAX")

class CDialogOptions;

class CisRotateCheck_Y114Inspection : public CisInspection
{
	friend class CDialogOptions;

public:

	// Simple 2D point (subpixel) - kept as a plain nested struct rather than
	// pulling in any external geometry/image-processing type, per this DLL's
	// no-extra-dependency approach (see class header comment).
	struct SPointF
	{
		double x, y;
	};

	class COption
	{
	public:
		int				m_nMarkerShape;					// eMarkerShape - Circle / Square (radio, mutually exclusive)

		CString			m_strTolerancePx;				// +/- search window half-size (px), applied to X & Y, all 4 points
		CString			m_strFilterRadiusPx;			// local dark-fraction disk radius (px) ~= 1 checker period
		BOOL			m_bReuseLastFrame;				// skip CaptureSingle() - reuse whatever frame a preceding image-type inspection already captured this cycle (per user request 2026-07-22, to avoid a ~12.7s redundant capture)

		CString			m_strNomX[DEF_MARKER_POINT_COUNT];		// nominal (ideal, non-rotated) X per point, editable
		CString			m_strNomY[DEF_MARKER_POINT_COUNT];		// nominal (ideal, non-rotated) Y per point, editable

		CString			m_strSpecMin;					// Rotation spec Min (deg)
		CString			m_strSpecMax;					// Rotation spec Max (deg)

		// ----- Measurement result (for report / log) -----
		CString			m_strRPT_MeasX[DEF_MARKER_POINT_COUNT];
		CString			m_strRPT_MeasY[DEF_MARKER_POINT_COUNT];
		CString			m_strRPT_RotationDeg;

		COption()
		{
			m_nMarkerShape = eMarkerShape_Circle;

			m_strTolerancePx    = DEF_DEFAULT_TOLERANCE_PX;
			m_strFilterRadiusPx = DEF_DEFAULT_FILTER_RADIUS_PX;
			m_bReuseLastFrame   = FALSE;

			m_strNomX[ePt_LeftTop]     = DEF_DEFAULT_P1_X;	m_strNomY[ePt_LeftTop]     = DEF_DEFAULT_P1_Y;
			m_strNomX[ePt_RightTop]    = DEF_DEFAULT_P2_X;	m_strNomY[ePt_RightTop]    = DEF_DEFAULT_P2_Y;
			m_strNomX[ePt_LeftBottom]  = DEF_DEFAULT_P3_X;	m_strNomY[ePt_LeftBottom]  = DEF_DEFAULT_P3_Y;
			m_strNomX[ePt_RightBottom] = DEF_DEFAULT_P4_X;	m_strNomY[ePt_RightBottom] = DEF_DEFAULT_P4_Y;

			m_strSpecMin = DEF_EMPTY_OPTION_DEFAULT;
			m_strSpecMax = DEF_EMPTY_OPTION_DEFAULT;

			for (int i = 0; i < DEF_MARKER_POINT_COUNT; i++)
			{
				m_strRPT_MeasX[i] = _T("");
				m_strRPT_MeasY[i] = _T("");
			}
			m_strRPT_RotationDeg = _T("");
		}
		~COption() {}

		const COption & operator=(const COption & Option)
		{
			m_nMarkerShape			= Option.m_nMarkerShape;
			m_strTolerancePx		= Option.m_strTolerancePx;
			m_strFilterRadiusPx	= Option.m_strFilterRadiusPx;
			m_bReuseLastFrame		= Option.m_bReuseLastFrame;

			for (int i = 0; i < DEF_MARKER_POINT_COUNT; i++)
			{
				m_strNomX[i]		= Option.m_strNomX[i];
				m_strNomY[i]		= Option.m_strNomY[i];
				m_strRPT_MeasX[i]	= Option.m_strRPT_MeasX[i];
				m_strRPT_MeasY[i]	= Option.m_strRPT_MeasY[i];
			}

			m_strSpecMin			= Option.m_strSpecMin;
			m_strSpecMax			= Option.m_strSpecMax;
			m_strRPT_RotationDeg	= Option.m_strRPT_RotationDeg;

			return *this;
		}
	};

public:
	CisRotateCheck_Y114Inspection(LPCTSTR lpszName, CisInterface * pInterface);

protected:
	BOOL	Initialize();
	void	Finalize();

	CisBinManager::KEY	m_key;

	BOOL	MeasureTest();
	BOOL	Measure();

	// ----- core algorithm (see .cpp for full implementation notes) -----
	BOOL	FindMarkerCenter(const unsigned short * pPixels, int nImgWidth, int nImgHeight,
					double dNomX, double dNomY, int nTolerancePx, int nFilterRadiusPx,
					SPointF & outCenter, double & outPeakDarkFraction, double & outShapeExtent);

	double	ComputeRotationDeg(const SPointF nominal[DEF_MARKER_POINT_COUNT], const SPointF measured[DEF_MARKER_POINT_COUNT]);

	// Draws the live inspection-screen overlay (IVI CisDrawable) - a blue
	// circle at each successfully-found marker, and (only once all 4 are
	// found) the connecting rectangle plus a "deg = x.xxxx" rotation readout
	// centered inside it. Per user request 2026-07-22, matching their own
	// hand-annotated reference screenshot.
	void	DrawResultOverlay(const SPointF measured[DEF_MARKER_POINT_COUNT], const BOOL bFoundPoint[DEF_MARKER_POINT_COUNT],
					BOOL bAllFound, double dRotationDeg);

	BOOL	ValidateOptions(int & nTolerancePx, int & nFilterRadiusPx,
					double dNomX[DEF_MARKER_POINT_COUNT], double dNomY[DEF_MARKER_POINT_COUNT],
					double & dSpecMin, double & dSpecMax);

public:
	BOOL	SaveOptions();
	BOOL	LoadOptions();

public:
	LPCTSTR	GetReportHeaders();
	LPCTSTR	GetReportLowerLimits();
	LPCTSTR	GetReportUpperLimits();
	LPCTSTR	GetReportContents();
	void	MakeReport();

private:
	COption			m_Options;

	CString			m_strHeaders;
	CString			m_strLowerLimits;
	CString			m_strUpperLimits;
	CString			m_strContents;

	BOOL			m_bUpdatedOptions;		// dirty flag for SaveOptions() ("dialog changed something, needs disk write")
	BOOL			m_bOptionsLoaded;		// TRUE once the one-time initial LoadOptions()-from-disk has completed

	// Back-pointer to the (single, persistent) options dialog, so LoadOptions()
	// can push freshly-loaded values back into the UI (see RefreshFromOptions(),
	// same pattern/rationale as the ChipID/SensorCal DLL family).
	CDialogOptions *	m_pDlgOptions;
};
