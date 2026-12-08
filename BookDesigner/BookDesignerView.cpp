/////////////////////////////////////////////////////////////////////////////
// Copyright (c) 2025 by W. T. Block, All Rights Reserved
/////////////////////////////////////////////////////////////////////////////
#include "pch.h"
#include "framework.h"
#include "BookDesigner.h"
#include "BookDesignerDoc.h"
#include "BookDesignerView.h"
#include "MainFrm.h"
#include "ThumbnailDialog.h"
#include "ImagePlus.h"
#include "PdfWriter.h"
#include "ColorPlus.h"
#include "ClimateStation.h"

/////////////////////////////////////////////////////////////////////////////
#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
IMPLEMENT_DYNCREATE(CBookDesignerView, CBaseView)

/////////////////////////////////////////////////////////////////////////////
BEGIN_MESSAGE_MAP(CBookDesignerView, CBaseView)
	// Standard printing commands
	ON_COMMAND(ID_FILE_PRINT, &CBaseView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_DIRECT, &CBaseView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_PREVIEW, &CBookDesignerView::OnFilePrintPreview)
	ON_WM_CONTEXTMENU()
	ON_WM_RBUTTONUP()
	ON_COMMAND(ID_SCROLL_TOP, &CBookDesignerView::OnScrollTop)
	ON_COMMAND(ID_SCROLL_BOTTOM, &CBookDesignerView::OnScrollBottom)
	ON_COMMAND(ID_SCROLL_PAGEUP, &CBookDesignerView::OnScrollPageup)
	ON_COMMAND(ID_SCROLL_PAGEDOWN, &CBookDesignerView::OnScrollPagedown)
	ON_COMMAND(ID_SCROLL_LINEUP, &CBookDesignerView::OnScrollLineup)
	ON_COMMAND(ID_SCROLL_LINEDOWN, &CBookDesignerView::OnScrollLinedown)
	ON_COMMAND(ID_FILE_EXPORTPAGES, &CBookDesignerView::OnFileExportPages)
	ON_UPDATE_COMMAND_UI(ID_FILE_EXPORTPAGES, &CBookDesignerView::OnUpdateFileExportPages)
	ON_COMMAND(ID_FILE_PDF, &CBookDesignerView::OnFilePdf)
	ON_UPDATE_COMMAND_UI(ID_FILE_PDF, &CBookDesignerView::OnUpdateFilePdf)
	ON_COMMAND(ID_FILE_EXPORTIMAGES, &CBookDesignerView::OnFileExportimages)
	ON_UPDATE_COMMAND_UI(ID_FILE_EXPORTIMAGES, &CBookDesignerView::OnUpdateFileExportimages)
	ON_WM_LBUTTONDOWN()
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
CBookDesignerView::CBookDesignerView() noexcept
{	
	VerticalPrinterMargin = 0;
	HorizontalPrinterMargin = 0;
}

/////////////////////////////////////////////////////////////////////////////
CBookDesignerView::~CBookDesignerView()
{
}

/////////////////////////////////////////////////////////////////////////////
// PreCreateWindow
//
// Forces classic scrollbars and disables composited rendering.
//
// Reason:
//   • WS_EX_COMPOSITED causes scrollbars to flicker and behave poorly
//     with custom mapping modes.
//   • WS_EX_CLIENTEDGE restores classic scrollbar appearance.
/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerView::PreCreateWindow(CREATESTRUCT& cs)
{
	cs.style |= WS_VSCROLL | WS_HSCROLL; // Ensure scrollbars are enabled
	cs.dwExStyle &= ~WS_EX_COMPOSITED;   // Disable modern composited rendering
	cs.dwExStyle |= WS_EX_CLIENTEDGE;    // Force classic scrollbar appearance

	return CBaseView::PreCreateWindow(cs);
} // PreCreateWindow

/////////////////////////////////////////////////////////////////////////////
// The margin rectangle in inches
Gdiplus::RectF CBookDesignerView::GetRealMargin()
{
	Gdiplus::RectF value;
	CBookDesignerDoc* pDoc = GetDocument();
	if (pDoc != nullptr)
	{
		const double dTopOfPage = pDoc->TopOfPage;
		const double dBottomOfPage = pDoc->BottomOfPage;
		const double dRightOfPage = pDoc->Width;

		double dTopMargin = pDoc->TopMargin;
		double dBottomMargin = pDoc->BottomMargin;
		double dLeftMargin = pDoc->LeftMargin;
		double dRightMargin = pDoc->RightMargin;

		const REAL fTop = float(dTopOfPage + dTopMargin);
		const REAL fBottom = float(dBottomOfPage - dBottomMargin);
		const REAL fLeft = float(dLeftMargin);
		const REAL fRight = float(dRightOfPage - dRightMargin);
		value = Gdiplus::RectF(fLeft, fTop, fRight - fLeft, fBottom - fTop);

		bool bPrinting = Printing;
		if (bPrinting)
		{
			const double dMarginV = VerticalPrinterMargin;
			const double dMarginH = HorizontalPrinterMargin;
			value.Offset(-dMarginV, -dMarginH);
		}
	}

	return value;
} // GetRealMargin

/////////////////////////////////////////////////////////////////////////////
// DrawViewRulers
//
// Draws rulers along the top and left edges of the *view*, not the margin
// rectangle. This allows visual comparison between Kindle margins and the
// absolute page coordinate system.
//
// Major ticks: 1.0 inch
// Minor ticks: 0.1 inch
/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::DrawViewRulers
(
	CDC* pDC,
	int nLeftOfView, int nTopOfView,
	int nRightOfView, int nBottomOfView
)
{
	// ruler thickness
	const double dRulerThicknessInches = 0.25;
	const int nRulerThickness = InchesToLogical(dRulerThicknessInches);

	const double dMajorTickInches = 1.0;
	const double dMinorTickInches = 0.1;

	const int nMajorTickLength = InchesToLogical(0.20);
	const int nMidTickLength = InchesToLogical(0.15);
	const int nMinorTickLength = InchesToLogical(0.10);

	CColorPlus* pCP = theApp.ColorPlus;

	CPen penMajor(PS_SOLID, InchesToLogical(0.02), pCP->RGBByName[L"Black"]);
	CPen penMinor(PS_SOLID, InchesToLogical(0.01), pCP->RGBByName[L"Gray"]);
	CPen* pOldPen = nullptr;

	///////////////////////////////////////////////////////////////////////////
	// Horizontal Ruler (top of view)
	///////////////////////////////////////////////////////////////////////////
	{
		// background
		CBrush brushBk(pCP->RGBByName[L"White"]);
		CBrush* pOldBrush = pDC->SelectObject(&brushBk);
		pDC->Rectangle(nLeftOfView, nTopOfView,
			nRightOfView, nTopOfView + nRulerThickness);

		// total width in inches
		double dWidthInches = LogicalToInches(nRightOfView - nLeftOfView);

		for (double d = 0.0; d <= dWidthInches + 0.0001; d += dMinorTickInches)
		{
			d = CHelper::RoundToNearest(d, 0.1);
			int nX = nLeftOfView + InchesToLogical(d);
			double dMajor = fmod(d, dMajorTickInches);
			double dMid = fmod(d, dMajorTickInches / 2);
			bool bMajor = CHelper::NearlyEqual(dMajor, 0.0, 0.001);
			bool bMid = CHelper::NearlyEqual(dMid, 0.0, 0.001);

			pOldPen = pDC->SelectObject(bMajor ? &penMajor : &penMinor);
			int nTickLen = 
				bMajor ? nMajorTickLength : 
				bMid ? nMidTickLength : nMinorTickLength;

			pDC->MoveTo(nX, nTopOfView + nRulerThickness);
			pDC->LineTo(nX, nTopOfView + nRulerThickness - nTickLen);

			if (bMajor)
			{
				CString s;
				s.Format(L"%.0f", d);
				pDC->TextOut
				(
					nX + InchesToLogical(0.05), 
					nTopOfView + InchesToLogical(0.05),
					s
				);
			}
		}

		pDC->SelectObject(pOldBrush);
	}

	///////////////////////////////////////////////////////////////////////////
	// Vertical Ruler (left of view)
	///////////////////////////////////////////////////////////////////////////
	{
		// background
		CBrush brushBk(pCP->RGBByName[L"White"]);
		CBrush* pOldBrush = pDC->SelectObject(&brushBk);
		pDC->Rectangle(nLeftOfView, nTopOfView,
			nLeftOfView + nRulerThickness, nBottomOfView);

		// total height in inches
		double dHeightInches = LogicalToInches(nBottomOfView - nTopOfView);

		for (double d = 0.0; d <= dHeightInches + 0.0001; d += dMinorTickInches)
		{
			d = CHelper::RoundToNearest(d, 0.1);
			int nY = nTopOfView + InchesToLogical(d);
			double dMajor = fmod(d, dMajorTickInches);
			double dMid = fmod(d, dMajorTickInches / 2);
			bool bMajor = CHelper::NearlyEqual(dMajor, 0.0, 0.001);
			bool bMid = CHelper::NearlyEqual(dMid, 0.0, 0.001);

			pOldPen = pDC->SelectObject(bMajor ? &penMajor : &penMinor);
			int nTickLen =
				bMajor ? nMajorTickLength :
				bMid ? nMidTickLength : nMinorTickLength;

			pDC->MoveTo(nLeftOfView + nRulerThickness, nY);
			pDC->LineTo(nLeftOfView + nRulerThickness - nTickLen, nY);

			if (bMajor)
			{
				CString s;
				s.Format(L"%.0f", d);
				pDC->TextOut
				(
					nLeftOfView + InchesToLogical(0.05),
					nY + InchesToLogical(0.05),
					s
				);
			}
		}

		pDC->SelectObject(pOldBrush);
	}

	if (pOldPen)
		pDC->SelectObject(pOldPen);
} // DrawRulers

/////////////////////////////////////////////////////////////////////////////
// RenderMargins
//
// Draws page margins and page boundary lines.
//
// Behavior:
//   • Draws outer margin rectangle on all pages.
//   • Draws bottom‑of‑page line when not printing/exporting.
//   • Uses logical inches for consistent layout across devices.
/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::RenderMargins
(
	CDC* pDC, double dLeftOfView, double dTopOfView,
	double dRightOfView, double dBottomOfView
)
{
	CBookDesignerDoc* pDoc = GetDocument();
	const int nPage = pDoc->Page;

	// save the entry state
	const int nDC = pDC->SaveDC();

	const int nLeftOfView = InchesToLogical(dLeftOfView);
	const int nTopOfView = InchesToLogical(dTopOfView);
	const int nRightOfView = InchesToLogical(dRightOfView);
	const int nBottomOfView = InchesToLogical(dBottomOfView);
	pDC->SetWindowOrg(nLeftOfView, nTopOfView);

	CColorPlus* pCP = theApp.ColorPlus;
	int nMode = pDC->SetBkMode(TRANSPARENT);
	const double dLineWidth = 0.02;
	const int nLineWidth = InchesToLogical(dLineWidth);
	CPen penBorder(PS_SOLID, nLineWidth, pCP->RGBByName[L"Black"]);
	CPen penRect(PS_DOT, 0, pCP->RGBByName[L"Red"]);
	CPen* pPen = pDC->SelectObject(&penBorder);
	CBrush* pOldBrush = (CBrush*)pDC->SelectStockObject(NULL_BRUSH);

	CRect rect = MarginRectangle;
	pDC->Rectangle(&rect);

	double dBottomOfPage = pDoc->HeightOfPage * nPage;
	int nBottomOfPage = InchesToLogical(dBottomOfPage);

	const bool bPrinting = Printing;
	const bool bExporting = Exporting;
	if (!bPrinting && !bExporting)
	{
		pDC->MoveTo(nLeftOfView, nBottomOfPage);
		pDC->LineTo(nRightOfView, nBottomOfPage);

		// vertical margin line
		const int nWidthOfPage = InchesToLogical(pDoc->WidthOfPage);
		pDC->MoveTo(nWidthOfPage, nTopOfView);
		pDC->LineTo(nWidthOfPage, nBottomOfPage);
		DrawViewRulers
		(
			pDC,
			nLeftOfView, nTopOfView,
			nRightOfView, nBottomOfView
		);
	}

	shared_ptr<CPage> page = pDoc->CurrentPage;
	if (page != nullptr)
	{
		page->MarginOffset = MarginOffset;
		page->RenderImageRectangles(pDC);
	}

	// restore the entry state
	pDC->RestoreDC(nDC);

} // RenderMargins

/////////////////////////////////////////////////////////////////////////////
// RenderHeader
//
// Draws page header containing:
//   • Book title
//   • Album/folder name
//
// Behavior:
//   • Alternates left/right alignment for even/odd pages.
//   • Skips overhead pages (title page + TOC pages).
/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::RenderHeader
(
	CDC* pDC, double dLeftOfView, double dTopOfView,
	double dRightOfView, double dBottomOfView
)
{
	CBookDesignerDoc* pDoc = GetDocument();
	const UINT nPage = pDoc->Page;
	const bool bEven = CHelper::GetEven(nPage);

	// no header on the overhead pages
	UINT nPagesTOC = pDoc->TableOfContentsPages;
	UINT nOverhead = nPagesTOC + 1;
	if (nPage <= nOverhead)
	{
		return;
	}

	// save the entry state
	const int nDC = pDC->SaveDC();

	const int nLeftOfView = InchesToLogical(dLeftOfView);
	const int nTopOfView = InchesToLogical(dTopOfView);
	pDC->SetWindowOrg(nLeftOfView, nTopOfView);
	const int nTopMargin = InchesToLogical(pDoc->TopMargin);

	shared_ptr<CPage> page = pDoc->CurrentPage;
	if (page == nullptr)
	{
		return;
	}

	// pages can have multiple titles from each of the content items
	// this is either the first title of the current page that is
	// enabled for TOC or the most recent item in the previous
	// pages that are enabled for TOC showing.
	CString csPageTitle = pDoc->PageTitle[nPage];

	const CString csTitle = pDoc->Title;

	const int nMap = pDoc->Map;
	const int nPoint12 = int(nMap * 12.0 / 72.0);

	CFont fontText;
	BuildFont(L"Arial", true, false, nPoint12, false, fontText);

	int nMode = pDC->SetBkMode(TRANSPARENT);
	CFont* pFont = pDC->SelectObject(&fontText);
	COLORREF rgbOld = pDC->SetTextColor(RGB(0, 0, 188));

	const UINT uiFormatLeft =
		DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_NOCLIP;
	const UINT uiFormatRight =
		DT_RIGHT | DT_WORDBREAK | DT_NOPREFIX | DT_NOCLIP;

	// the text rectangle located in the top margin
	CRect rect = MarginRectangle;
	CRect rectText = rect;
	rectText.bottom = rectText.top;
	rectText.top -= nPoint12;

	if (bEven)
	{
		pDC->DrawText(csTitle, &rectText, uiFormatLeft);
		pDC->DrawText(csPageTitle, &rectText, uiFormatRight);
	}
	else
	{
		pDC->DrawText(csTitle, &rectText, uiFormatRight);
		pDC->DrawText(csPageTitle, &rectText, uiFormatLeft);
	}

	// restore the entry state
	pDC->RestoreDC(nDC);
} // RenderHeader

/////////////////////////////////////////////////////////////////////////////
// RenderFooter
//
// Draws page footer containing:
//   • "Page X of Y"
//
// Behavior:
//   • Skips overhead pages.
//   • Uses logical inches for consistent placement.
/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::RenderFooter
(
	CDC* pDC, double dLeftOfView, double dTopOfView,
	double dRightOfView, double dBottomOfView
)
{
	CBookDesignerDoc* pDoc = GetDocument();
	const UINT nPage = pDoc->Page;
	const UINT nPages = pDoc->Pages;
	const bool bEven = CHelper::GetEven(nPage);

	// no footer on the overhead pages
	UINT nPagesTOC = pDoc->TableOfContentsPages;
	UINT nOverhead = nPagesTOC + 1;
	if (nPage <= nOverhead)
	{
		return;
	}

	// save the entry state
	const int nDC = pDC->SaveDC();

	const int nLeftOfView = InchesToLogical(dLeftOfView);
	const int nTopOfView = InchesToLogical(dTopOfView);
	pDC->SetWindowOrg(nLeftOfView, nTopOfView);
	const int nTopMargin = InchesToLogical(pDoc->TopMargin);

	shared_ptr<CPage> page = pDoc->CurrentPage;
	if (page == nullptr)
	{
		return;
	}
	CString csFooter;
	csFooter.Format(L"Page %d of %d", nPage, nPages);

	const int nMap = pDoc->Map;
	const int nPoint12 = int(nMap * 12.0 / 72.0);

	CFont fontText;
	BuildFont(L"Arial", true, false, nPoint12, false, fontText);

	int nMode = pDC->SetBkMode(TRANSPARENT);
	CFont* pFont = pDC->SelectObject(&fontText);
	COLORREF rgbOld = pDC->SetTextColor(RGB(0, 0, 188));

	const UINT uiFormat =
		DT_CENTER | DT_WORDBREAK | DT_NOPREFIX | DT_NOCLIP;

	// the text rectangle located in the top margin
	CRect rect = MarginRectangle;
	CRect rectText = rect;
	rectText.top = rectText.bottom;
	rectText.bottom += nPoint12;

	pDC->DrawText(csFooter, &rectText, uiFormat);

	// restore the entry state
	pDC->RestoreDC(nDC);
} // RenderFooter

/////////////////////////////////////////////////////////////////////////////
// RenderTitlePage
//
// Draws the book’s title page (page 1):
//   • Title
//   • Subtitle
//   • Publisher
//   • ISBN
//   • Copyright
//   • Description
//
// Uses large fonts and centered layout.
/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::RenderTitlePage
(
	CDC* pDC, double dLeftOfView, double dTopOfView,
	double dRightOfView, double dBottomOfView
)
{
	CBookDesignerDoc* pDoc = GetDocument();
	const int nPage = pDoc->Page;
	if (nPage != 1)
	{
		return;
	}

	// save the entry state
	const int nDC = pDC->SaveDC();

	const int nMap = pDoc->Map;

	const int nLeftOfView = InchesToLogical(dLeftOfView);
	const int nTopOfView = InchesToLogical(dTopOfView);
	pDC->SetWindowOrg(nLeftOfView, nTopOfView);
	const int nTopMargin = InchesToLogical(pDoc->TopMargin);

	const CString csTitle = pDoc->Title;
	const CString csSubtitle = pDoc->Subtitle;
	const CString csPublisher = pDoc->Publisher;
	const CString csISBN = pDoc->ISBN;
	const CString csCopyright = pDoc->Copyright;
	const CString csDescription = pDoc->Description;


	const int nPoint24 = int(nMap * 24.0 / 72.0);
	const int nPoint12 = nPoint24 / 2;

	CFont fontTitle, fontText;
	BuildFont(L"Arial", true, false, nPoint24, false, fontTitle);
	BuildFont(L"Arial", true, false, nPoint12, false, fontText);

	int nMode = pDC->SetBkMode(TRANSPARENT);
	CFont* pFont = pDC->SelectObject(&fontTitle);
	COLORREF rgbOld = pDC->SetTextColor(RGB(0, 0, 0));

	CRect rect = MarginRectangle;
	CPoint ptCenter = rect.CenterPoint();
	const UINT uiFormat =
		DT_CENTER | DT_WORDBREAK | DT_NOPREFIX | DT_NOCLIP;

	CRect rectTitle = rect;
	rectTitle.top += InchesToLogical(1.5);
	pDC->DrawText(csTitle, &rectTitle, uiFormat);

	pDC->SelectObject(&fontText);

	CRect rectSubtitle = rectTitle;
	rectSubtitle.top += InchesToLogical(0.5);
	pDC->DrawText(csSubtitle, &rectSubtitle, uiFormat);

	CRect rectPublish = rectSubtitle;
	rectPublish.top += InchesToLogical(1.0);
	CString csPublish;
	csPublish.Format
	(
		L"%s\n%s\n%s",
		(LPCTSTR)csPublisher, (LPCTSTR)csISBN, (LPCTSTR)csCopyright
	);
	pDC->DrawText(csPublish, &rectPublish, uiFormat);

	CRect rectDesc = rect;
	rectDesc.top = ptCenter.y;
	pDC->DrawText(csDescription, &rectDesc, uiFormat);

	// restore the entry state
	pDC->RestoreDC(nDC);
} // RenderTitlePage

/////////////////////////////////////////////////////////////////////////////
// RenderTableOfContentsPage
//
// Draws TOC pages (pages 2..N):
//   • Section labels
//   • Page numbers
//   • Dot leaders
//
// Supports multi‑page TOC with 55 lines per page.
/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::RenderTableOfContentsPage
(
	CDC* pDC, double dLeftOfView, double dTopOfView,
	double dRightOfView, double dBottomOfView
)
{
	CBookDesignerDoc* pDoc = GetDocument();
	UINT nPagesTOC = pDoc->TableOfContentsPages;
	UINT nOverhead = nPagesTOC + 1;
	const UINT nPage = pDoc->Page;
	if (nPage == 1 || nPage > nOverhead)
	{
		return;
	}

	// save the entry state
	const int nDC = pDC->SaveDC();

	const int nMap = pDoc->Map;

	const int nLeftOfView = InchesToLogical(dLeftOfView);
	const int nTopOfView = InchesToLogical(dTopOfView);

	pDC->SetWindowOrg(nLeftOfView, nTopOfView);
	const int nTopMargin = InchesToLogical(pDoc->TopMargin);

	const int nPoint24 = int(nMap * 24.0 / 72.0);
	const int nPoint12 = nPoint24 / 2;

	CFont fontTitle, fontText;
	BuildFont(L"Arial", true, false, nPoint24, false, fontTitle);
	BuildFont(L"Arial", true, false, nPoint12, false, fontText);

	CPen penRect(PS_DOT, 0, RGB(128, 0, 0));
	pDC->SelectObject(&penRect);

	int nMode = pDC->SetBkMode(OPAQUE);
	CFont* pFont = pDC->SelectObject(&fontTitle);
	COLORREF rgbOld = pDC->SetTextColor(RGB(0, 0, 0));

	CRect rect = MarginRectangle;

	const UINT uiLeft =
		DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_NOCLIP;
	const UINT uiRight =
		DT_RIGHT | DT_WORDBREAK | DT_NOPREFIX | DT_NOCLIP;

	CRect rectLine = rect;
	rectLine.DeflateRect(100, 0);
	rectLine.top += InchesToLogical(0.25);
	rectLine.bottom = rectLine.top + nPoint24;

	//pDC->Rectangle(&rectLine);
	pDC->DrawText(L"Table of Contents", &rectLine, uiLeft);

	rectLine.top += nPoint24;
	rectLine.bottom = rectLine.top + nPoint12;

	pDC->SelectObject(&fontText);

	vector<pair<CString, int>>& arrItems = pDoc->TitleTableOfContents;
	UINT nFirstLine = (nPage - 2) * 55;
	UINT nLastLine = nFirstLine + 55;

	const bool bPDF = PDF;

	UINT nLine = 0;
	for (auto& node : arrItems)
	{
		if (nLine >= nFirstLine && nLine < nLastLine)
		{
			const CString csLabel = node.first;
			const int nPage = node.second;
			CString csPage;
			csPage.Format(L"%d", nPage);

			int nHeight = rectLine.Height();
			CRect rectDots = rectLine;
			rectDots.DeflateRect(0, nHeight / 3);
			pDC->MoveTo(rectDots.left, rectDots.bottom);
			pDC->LineTo(rectDots.right, rectDots.bottom);
			pDC->DrawText(csLabel, &rectLine, uiLeft);
			pDC->DrawText(csPage, &rectLine, uiRight);

			rectLine.top += nPoint12;
			rectLine.bottom = rectLine.top + nPoint12;
		}
		nLine++;
	}

	// restore the entry state
	pDC->RestoreDC(nDC);

} // RenderTableOfContentsPage

/////////////////////////////////////////////////////////////////////////////
// title height in logical pixels
int CBookDesignerView::GetTitleHeight()
{
	CBookDesignerDoc* pDoc = GetDocument();
	int nLogicalDPI = pDoc->Map;
	int nPoints = pDoc->TitleFontSizePoints;
	int value = ::MulDiv(nPoints, nLogicalDPI, 72);
	return value;

} // GetTitleHeight

/////////////////////////////////////////////////////////////////////////////
CRect CBookDesignerView::ComputeImageRect
(
	shared_ptr<Image>& pImage,
	const CRect* pRect,
	IMAGE_ROTATION ir
)
{
	shared_ptr<Bitmap> pBitmap = static_pointer_cast<Bitmap>(pImage);
	if (!pBitmap || !pRect)
		return CRect(0, 0, 0, 0);

	int imgWidth = pBitmap->GetWidth();
	int imgHeight = pBitmap->GetHeight();

	// For rotated layouts, the drawn orientation is swapped
	if (ir == RotateCW || ir == RotateCCW)
	{
		std::swap(imgWidth, imgHeight);
	}

	CSize size = pRect->Size();
	float fImageAspect = CHelper::GetAspectRatio(imgWidth, imgHeight);

	int nLeft = pRect->left;
	int nTop = pRect->top;

	int drawWidth = size.cx;
	int drawHeight = static_cast<int>(drawWidth / fImageAspect);

	if (drawHeight > size.cy)
	{
		drawHeight = size.cy;
		drawWidth = static_cast<int>(drawHeight * fImageAspect);
		nLeft += (size.cx - drawWidth) / 2;
	}
	else
	{
		nTop += (size.cy - drawHeight) / 2;
	}

	return CRect(CPoint(nLeft, nTop), CSize(drawWidth, drawHeight));
} // ComputeImageRect

/////////////////////////////////////////////////////////////////////////////
// make room for the title when drawing images
void CBookDesignerView::AdjustRectForTitle
(
	CRect& rect, int titleHeight, IMAGE_ROTATION ir
)
{
	switch (ir)
	{
	case RotateNone:
		rect.top += titleHeight;
		break;

	case RotateCW:
		rect.right -= titleHeight;
		break;

	case RotateCCW:
		rect.left += titleHeight;
		break;
	}
} // AdjustRectForTitle

/////////////////////////////////////////////////////////////////////////////
// draw the title on images and account for rotation and available space
void CBookDesignerView::DrawTitle
(
	CDC* pDC,
	const CString& title,
	const CRect& rectBounding,
	int titleHeight,
	IMAGE_ROTATION ir
)
{
	if (title.IsEmpty() || !pDC)
		return;

	int nDC = pDC->SaveDC();

	CFont font;
	pDC->SetBkMode(TRANSPARENT);
	pDC->SetTextColor(RGB(0, 0, 0)); 

	int midY = rectBounding.top + rectBounding.Height() / 2;
	int midX = rectBounding.left + rectBounding.Width() / 2;

	CRect rect;
	pDC->DrawText
	(
		title, rect, 
		DT_CALCRECT | DT_LEFT | DT_TOP | DT_SINGLELINE
	);
	int nWidth = rect.Width();
	int nHeight = rect.Height();

	CRect rc = rectBounding;

	if (ir == RotateCW)
	{
		BuildFont(L"Arial", false, false, titleHeight, false, font, 90.0);
		pDC->SelectObject(&font);

		CRect rect;
		pDC->DrawText
		(
			title, rect, 
			DT_CALCRECT | DT_LEFT | DT_TOP | DT_SINGLELINE
		);
		int nWidth = rect.Width();
		int nHeight = rect.Height();

		rc.left = rectBounding.right;
		rc.top = midY - nWidth / 2;
		rc.right = rc.left + nWidth;
		rc.bottom = rc.top + nHeight;
	}
	else if (ir == RotateCCW)
	{
		BuildFont(L"Arial", false, false, titleHeight, false, font, -90.0);
		pDC->SelectObject(&font);

		CRect rect;
		pDC->DrawText
		(
			title, rect, 
			DT_CALCRECT | DT_LEFT | DT_TOP | DT_SINGLELINE
		);
		int nWidth = rect.Width();
		int nHeight = rect.Height();

		rc.left = rectBounding.left;
		rc.top = midY + nWidth / 2;
		rc.right = rc.left + nWidth;
		rc.bottom = rc.top + nHeight;
	}
	else if (ir == RotateNone)
	{
		BuildFont(L"Arial", false, false, titleHeight, false, font);
		pDC->SelectObject(&font);

		CRect rect;
		pDC->DrawText
		(
			title, rect, 
			DT_CALCRECT | DT_LEFT | DT_TOP | DT_SINGLELINE
		);
		int nWidth = rect.Width();
		int nHeight = rect.Height();

		rc.left = midX - nWidth / 2;
		rc.top = rectBounding.top;
		rc.right = rc.left + nWidth;
		rc.bottom = rc.top + nHeight;
	}
	
	pDC->DrawText
	(
		title, rc, 
		DT_NOCLIP | DT_LEFT | DT_VCENTER | DT_SINGLELINE
	);

	pDC->RestoreDC(nDC);
} // DrawTitle

/////////////////////////////////////////////////////////////////////////////
// DrawImage
//
// Draws an image inside a rectangle while preserving aspect ratio.
//
// Steps:
//   1. Clone image so rotation does NOT modify shared_ptr<Image>.
//   2. Compute aspect ratio.
//   3. Fit image inside rectangle.
//   4. Center image.
//   5. Use CImagePlus to draw using StretchDIBits.
/////////////////////////////////////////////////////////////////////////////
CRect CBookDesignerView::DrawImage
(
	CDC* pDC,
	shared_ptr<Image>& pImage,
	const CRect* pRect,
	bool bSelected,
	IMAGE_ROTATION ir
)
{
	CRect rect(0, 0, 0, 0);
	if (!pImage || !pDC || !pRect)
		return rect;

	// Clone the source image so rotation does NOT affect m_pImageContent
	Gdiplus::Image* pRawClone = pImage->Clone();
	if (!pRawClone)
		return rect;

	shared_ptr<Image>  pClone(pRawClone);
	shared_ptr<Bitmap> pBitmap = static_pointer_cast<Bitmap>(pClone);
	if (!pBitmap)
		return rect;

	// Apply rotation to the CLONE only
	if (ir == RotateCW)
		pBitmap->RotateFlip(Rotate90FlipNone);
	else if (ir == RotateCCW)
		pBitmap->RotateFlip(Rotate270FlipNone);

	// Get image dimensions after rotation
	int imgWidth = pBitmap->GetWidth();
	int imgHeight = pBitmap->GetHeight();
	CSize size = pRect->Size();
	const float fImageAspect = CHelper::GetAspectRatio(imgWidth, imgHeight);

	int nLeft = pRect->left;
	int nTop = pRect->top;

	int drawWidth = size.cx;
	int drawHeight = static_cast<int>(drawWidth / fImageAspect);

	if (drawHeight > size.cy)
	{
		drawHeight = size.cy;
		drawWidth = static_cast<int>(drawHeight * fImageAspect);
		nLeft += (size.cx - drawWidth) / 2;
	}
	else
	{
		nTop += (size.cy - drawHeight) / 2;
	}

	// GDI+ does not correctly honor the GDI mapping mode so the
	// CImagePlus class is my work around for that. By honoring
	// the GDI mapping mode, the same code can display images
	// on the screen, the print preview, and printed output without
	// being concerned about the resolution of these devices.
	CImagePlus GDI(pBitmap);
	CPoint ptDest(nLeft, nTop);
	CSize  sizeDest(drawWidth, drawHeight);
	CRect  rectDest(ptDest, sizeDest);
	GDI.Draw(pDC, rectDest);

	const bool bPrinting = Printing;
	const bool bExporting = Exporting;
	if (!bPrinting && !bExporting)
	{
		if (bSelected)
		{
			int nDC = pDC->SaveDC();
			CPen pen(PS_DOT, 100, RGB(255, 128, 0));
			pDC->SelectObject(&pen);
			pDC->SelectObject(GetStockObject(NULL_BRUSH));
			pDC->RoundRect(rectDest, CPoint(100, 100));
			pDC->RestoreDC(nDC);
		}
	}

	return rectDest;
} // DrawImage

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::DrawImageWithTitle
(
	CDC* pDC,
	shared_ptr<CPageContent> pContent,
	shared_ptr<Image>& pImage,
	const CRect* pRect,
	bool bSelected,
	IMAGE_ROTATION ir
)
{
	// the type of content
	CPageContent::CONTENT_TYPE eContent = pContent->ContentType;

	if (!pDC || !pImage || !pRect)
		return;

	int titleHeight = GetTitleHeight();

	//
	// 1. Title band = full bounding rectangle
	//
	CRect rectTitleBand = *pRect;

	//
	// 2. Image box = bounding rectangle minus title band
	//
	CRect rectImageBox = *pRect;

	//
	// 3. Draw the image inside rectImageBox
	//
	CRect rectDest = DrawImage(pDC, pImage, &rectImageBox, bSelected, ir);

} // DrawImageWithTitle

/////////////////////////////////////////////////////////////////////////////
// RenderImagePage
//
// Draws all images on the current page.
//
// Optimization:
//   • Skips rectangles entirely above or below the visible region.
//   • Uses FindImage() to retrieve cached GDI+ Image objects.
//   • Uses DrawImage() for device‑independent rendering.
/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::RenderImagePage
(
	CDC* pDC, double dLeftOfView, double dTopOfView,
	double dRightOfView, double dBottomOfView
)
{
	CBookDesignerDoc* pDoc = GetDocument();

	const UINT nPage = pDoc->Page;
	const UINT nPages = pDoc->Pages;
	const bool bEven = CHelper::GetEven(nPage);
	const double dPageHeight = pDoc->HeightOfPage;
	const int nPageHeight = InchesToLogical(dPageHeight);
	UINT nPagesTOC = pDoc->TableOfContentsPages;
	UINT nOverhead = nPagesTOC + 1;

	// no images on the overhead pages
	if (nPage <= nOverhead)
	{
		return;
	}

	// save the entry state
	const int nDC = pDC->SaveDC();

	const int nLeftOfView = InchesToLogical(dLeftOfView);
	const int nTopOfView = InchesToLogical(dTopOfView);
	pDC->SetWindowOrg(nLeftOfView, nTopOfView);

	// margin offset to account for printer margins if any
	CPoint ptOffset = MarginOffset;

	shared_ptr<CPage> page = pDoc->CurrentPage;
	if (page != nullptr)
	{
		UINT uiPage = page->Page;
		CString csTitle = page->Title;
		vector<CRect> arrRectangles = page->Rectangles;
		CKeyedCollection<CString, CPageContent>& mapContent = page->Content;

		int nImage = -1;
		for (auto& node : mapContent.Items)
		{
			nImage++;
			pair<int, int> pairImage(uiPage, nImage);
			bool bSelected = pDoc->Selected[pairImage];

			CRect imageRect = arrRectangles[nImage];

			double dTop = LogicalToInches(imageRect.top);
			double dBottom = LogicalToInches(imageRect.bottom);
			if (dBottomOfView < dTop) // entire view is above rectangle
			{
				break; // we are done
			}
			else if (dTopOfView > dBottom) // entire view is below rectangle
			{
				continue;
			}

			// -------------------------------------------------------------
			// Generate the content bitmap
			// -------------------------------------------------------------
			const CString csContent = node.first;
			bool bExists = mapContent.Exists[csContent];
			if (!bExists)
			{
				continue;
			}

			// find the content
			shared_ptr<CPageContent> pContent = mapContent.find( csContent );

			// page layout (Full, Half, or Quarter page)
			pContent->PageLayout = page->Layout;

			// type of content affect the rotation rules
			CPageContent::CONTENT_TYPE eType = pContent->ContentType;

			// request the content's image
			shared_ptr<Gdiplus::Image> pImage = pContent->ImageContent;

			// rotation depend on the aspect ratio
			bool bPortrait = CHelper::GetPortrait(pImage);

			// rotate depending on the layout
			CString csLayout = page->Layout;
			IMAGE_ROTATION ir = RotateNone;

			if (bPortrait)
			{
				// half layouts are landscape
				if (csLayout == L"Half")
				{
					bool bOdd = CHelper::GetOdd(pDoc->Page);
					if (bOdd)
					{
						ir = RotateCCW;
					}
					else
					{
						ir = RotateCW;
					}
				}
			}
			else // landscape
			{
				// full and quarter layouts are portrait
				if (csLayout != L"Half")
				{
					bool bOdd = CHelper::GetOdd(pDoc->Page);
					if (bOdd)
					{
						ir = RotateCCW;
					}
					else
					{
						ir = RotateCW;
					}
				}
			}

			// draw the image returned from the content
			imageRect.OffsetRect(ptOffset);
			DrawImageWithTitle
			(
				pDC, pContent, pImage, &imageRect, bSelected, ir
			);

			// render the margins around the images on the page
			RenderMargins
			(
				pDC, dLeftOfView, dTopOfView, dRightOfView, dBottomOfView
			);
		}
	}

	// restore the entry state
	pDC->RestoreDC(nDC);

} // RenderImagePage

/////////////////////////////////////////////////////////////////////////////
// render
//
// Master rendering loop.
//
// Behavior:
//   • Iterates through all pages.
//   • Draws only pages intersecting the visible region.
//   • Calls all page‑component renderers.
//   • Updates Properties pane.
//
// This is the core of BookDesigner’s multi‑page rendering engine.
/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::render
(
	CDC* pDC,
	double dLeftOfView,
	double dTopOfView,
	double dRightOfView,
	double dBottomOfView
)
{
	CBaseView::render(pDC, dLeftOfView, dTopOfView, dRightOfView, dBottomOfView);
	CBookDesignerDoc* pDoc = GetDocument();

	CString csPlacement = pDoc->Placement;
	const bool bSelected = pDoc->Selection;
	const UINT nPages = pDoc->Pages;
	UINT nSavedPage = pDoc->Page;

	pair < pair<int, int>, pair<int, int> > pairSel = pDoc->SelectedPairs;
	pair<int, int> pairFirst = pairSel.first;
	if (bSelected && csPlacement == L"Replace")
	{
		nSavedPage = pairFirst.first;
	}
	else if (bSelected && csPlacement == L"Insert")
	{
		nSavedPage = pairFirst.first;
	}
	const double dPageHeight = pDoc->HeightOfPage;
	double dTopOfPage = 0;


	// loop through all pages in the document and draw those which 
	// overlap our view
	for (UINT nPage = 0; nPage < nPages; nPage++)
	{
		// physical pages begin with page one
		pDoc->Page = nPage + 1;

		dTopOfPage = dPageHeight * nPage;
		const double dBottomOfPage = dTopOfPage + dPageHeight;
		if (dBottomOfView < dTopOfPage) // entire view is above page
		{
			break; // we are done
		}
		else if (dTopOfView > dBottomOfPage) // entire view is below page
		{
			continue;
		}

		RenderMargins
		(
			pDC, dLeftOfView, dTopOfView, dRightOfView, dBottomOfView
		);
		RenderHeader
		(
			pDC, dLeftOfView, dTopOfView, dRightOfView, dBottomOfView
		);
		RenderFooter
		(
			pDC, dLeftOfView, dTopOfView, dRightOfView, dBottomOfView
		);
		RenderTitlePage
		(
			pDC, dLeftOfView, dTopOfView, dRightOfView, dBottomOfView
		);
		RenderTableOfContentsPage
		(
			pDC, dLeftOfView, dTopOfView, dRightOfView, dBottomOfView
		);
		RenderImagePage
		(
			pDC, dLeftOfView, dTopOfView, dRightOfView, dBottomOfView
		);
	}

	pDoc->Page = nSavedPage;
} // render

/////////////////////////////////////////////////////////////////////////////
// ExportDocument
//
// High‑DPI export engine for JPEG and PDF.
//
// Steps:
//   1. Determine export folder.
//   2. Create progress dialog.
//   3. Loop through selected pages.
//   4. Create high‑DPI GDI+ Bitmap.
//   5. Render page using logical inches.
//   6. Encode JPEG (memory or file).
//   7. Add page to PDF (if exporting PDF).
//   8. Add bookmarks.
//   9. Write metadata.
//  10. Close PDF.
//
// Notes:
//   • Uses SetImageDC() to configure mapping mode for export DPI.
//   • Uses EncodeBitmapToJpegMemory() for PDF embedding.
//   • Uses CImagePlus for consistent rendering across devices.
/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::ExportDocument()
{
	CBookDesignerDoc* pDoc = GetDocument();
	double dLeftOfView = 0;
	double dTopOfView = 0;
	double dRightOfView = pDoc->WidthOfPage;
	double dBottomOfView = pDoc->HeightOfPage;

	CString csFolder = pDoc->CorrectForWorkingFolder(pDoc->ExportFolder);
	if (csFolder.IsEmpty())
	{
		return;
	}

	csFolder += pDoc->Title;
	csFolder += L"\\";
	if (!::PathFileExists(csFolder))
	{
		if (!CHelper::CreatePath(csFolder))
		{
			return;
		}
	}

	UINT nSavedPage = pDoc->Page;
	const double dPageHeight = pDoc->HeightOfPage;
	double dTopOfPage = 0;

	const int dpi = (int)pDoc->ExportDPI;
	const int width = static_cast<int>(dRightOfView * dpi);
	const int height = static_cast<int>(dBottomOfView * dpi);

	// the quality of the images in percent
	ULONG ulQuality = pDoc->ExportQuality;

	// the view's PDF property is set if the method was called as 
	// a result of the user clicking on the PDF toolbar button.
	const bool bExportPDF = PDF;
	CPdfWriter pdf;
	if (bExportPDF)
	{
		CString csTitle = pDoc->Title;
		CString csPDF = csFolder + csTitle + L".pdf";
		if (!pdf.Begin(csPDF, dpi))
		{
			CString csMessage;
			csMessage.Format(L"Failed to create PDF:\n%s", (LPCTSTR)csPDF);
			AfxMessageBox(csMessage);
			return;
		}

		CString csKeywords;
		//CString csQuery = pDoc->Query;
		//int nStart = 0;
		//CString csToken = csQuery.Tokenize(L" |", nStart);
		CString csToken;
		//while (!csToken.IsEmpty())
		//{
		//	csKeywords += csToken + L"; ";
		//	csToken = csQuery.Tokenize(L" |", nStart);
		//}

		csToken.Format(L"DPI:%03d; ", dpi);
		csKeywords += csToken;
		csToken.Format(L"Quality:%03d%%; ", ulQuality);
		csKeywords += csToken;

		pdf.SetMetadata
		(
			pDoc->Title, // Title
			pDoc->Publisher, // Author
			pDoc->Description, // Subject
			csKeywords // Keywords
		);

	}

	// tell the renderer what is going on
	Exporting = true;

	// prepare the progress dialog
	theApp.OnIdle(0);
	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();

	// launch the progress dialog
	CThumbnailDialog dlg;
	dlg.Parent = pFrame;
	dlg.CreateDlg();
	dlg.ShowWindow(SW_SHOW);
	CString csDialogTitle(L"Rendering Book Page Images");
	if (bExportPDF)
	{
		csDialogTitle = L"Rendering PDF Pages";
	}
	dlg.SetWindowText(csDialogTitle);
	dlg.Objects = L"Pages";

	// collection of page numbers to be exported
	CKeyedCollection<UINT, UINT> keyPages = pDoc->ExportPageNumbers;
	const UINT nPages = (UINT)keyPages.Count;

	dlg.TotalImages = nPages;

	bool bAbort = false;
	int nPdfPage = 0;

	// collection of one based page numbers
	for (auto& node : keyPages.Items)
	{
		// convert to zero based page number
		UINT nPage = node.first - 1;

		// let the user cancel out
		if (dlg.Cancel)
		{
			bAbort = true;
			break;
		}

		// update the progress dialog's status
		dlg.CurrentImage = nPage;

		// physical pages begin with page one
		pDoc->Page = nPage + 1;

		dTopOfPage = dPageHeight * nPage;
		const double dBottomOfPage = dTopOfPage + dPageHeight;

		// Create high-DPI bitmap
		Gdiplus::Bitmap bitmap(width, height, PixelFormat32bppARGB);
		bitmap.SetResolution(REAL(dpi), REAL(dpi));

		Graphics graphics(&bitmap);
		graphics.Clear(Color::White);

		// Create GDI-compatible CDC from HDC
		HDC hDC = graphics.GetHDC();
		CDC dc;
		dc.Attach(hDC);
		CDC* pDC = &dc;

		int nLogicalWidth = 0, nLogicalHeight = 0;
		SetImageDC(pDC, dpi, width, height, nLogicalWidth, nLogicalHeight);

		// Call your rendering method with inch-based bounds
		render(pDC, dLeftOfView, dTopOfPage, dRightOfView, dBottomOfPage);

		dc.Detach();
		graphics.ReleaseHDC(hDC);

		// Save to JPEG
		CLSID clsidEncoder;
		CImagePlus::GetEncoderClsid(L"image/jpeg", &clsidEncoder);

		if (bExportPDF)
		{
			std::vector<BYTE> jpegBuffer;
			CHelper::EncodeBitmapToMemory
			(
				&bitmap, L"image/jpeg", jpegBuffer, ulQuality
			);

			pdf.AddPageFromJpegMemory
			(
				jpegBuffer.data(),
				jpegBuffer.size(),
				width,
				height
			);

			CString csPage;
			csPage.Format(L"Page %03d", nPage + 1);

			pdf.AddBookmark(csPage, nPdfPage);

			nPdfPage++;
		}
		else
		{
			CString fileName;
			fileName.Format(L"page_%03d.jpg", nPage + 1);

			CString csJPEG = csFolder + fileName;

			// JPEG quality parameter
			Gdiplus::EncoderParameters params;
			params.Count = 1;
			params.Parameter[0].Guid = Gdiplus::EncoderQuality;
			params.Parameter[0].Type = Gdiplus::EncoderParameterValueTypeLong;
			params.Parameter[0].NumberOfValues = 1;
			params.Parameter[0].Value = &ulQuality;

			bitmap.Save(csJPEG, &clsidEncoder, &params);
		}

		// wait ten milliseconds while letting normal 
		// window messaging to run
		pFrame->Wait(10);
	}

	// done with the progress dialog
	dlg.DestroyWindow();

	pDoc->Page = nSavedPage;

	Exporting = false;
	if (bExportPDF)
	{
		pdf.End();
	}

} // ExportDocument

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnDraw(CDC* pDC)
{
	CBookDesignerDoc* pDoc = GetDocument();
	ASSERT_VALID(pDoc);
	if (!pDoc)
		return;

	CBaseView::OnDraw(pDC);
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnInitialUpdate()
{
	CBaseView::OnInitialUpdate();

	// Force classic scrollbar style
	ModifyStyleEx(WS_EX_CLIENTEDGE, 0, SWP_FRAMECHANGED);

	// calculate the total size of this view
	CBookDesignerDoc* pDoc = GetDocument();
	const double dHeight = pDoc->Height;
	const double dWidth = pDoc->WidthOfPage;
	const int nHeight = InchesToLogical(dHeight);
	const int nWidth = InchesToLogical(dWidth);

	// update the table of contents in the property panel
	CMainFrame* pMainFrame = static_cast<CMainFrame*>(AfxGetMainWnd());
	CPropertiesWnd* pProps = pMainFrame->PropertiesPane;
	//pProps->UpdateTableOfContents();

	CSize sizeTotal(nWidth, nHeight);
	SetScrollSizes(MM_HIENGLISH, sizeTotal);

} // OnInitialUpdate

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnFilePrintPreview()
{
	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	CPropertiesWnd* pProperties = pFrame->PropertiesPane;
	pProperties->EnableWindow(FALSE);

	AFXPrintPreview(this);
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnEndPrintPreview
(
	CDC* pDC, CPrintInfo* pInfo, POINT pt, CPreviewView* pView
)
{
	CBaseView::OnEndPrintPreview(pDC, pInfo, pt, pView);

	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	CPropertiesWnd* pProperties = pFrame->PropertiesPane;
	pProperties->EnableWindow();

	CBookDesignerDoc* pDoc = GetDocument();
	if (pDoc != nullptr)
	{
		pProperties->UpdatePropertiesFromDocument(pDoc);
		pProperties->UpdateTableOfContents(pDoc);
	}
} // OnEndPrintPreview

/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerView::OnPreparePrinting(CPrintInfo* pInfo)
{
	// default preparation
	return DoPreparePrinting(pInfo);
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnBeginPrinting(CDC* pDC, CPrintInfo* pInfo)
{
	//CBaseView::OnBeginPrinting(pDC, pInfo);
	// setup the device context for our printer
	SetPrintDC
	(
		pDC,
		m_nPhysicalPageWidth,
		m_nPhysicalPageHeight,
		m_nLogicalPageWidth,
		m_nLogicalPageHeight
	);

	Printing = true;

	// height of the document in inches
	const double dDocumentHeight = DocumentHeight;

	// height of a page in inches
	const double dPrinterPageHeight = LogicalToInches(m_nLogicalPageHeight);
	
	// width of a page in inches
	const double dPrinterPageWidth = LogicalToInches(m_nLogicalPageWidth);
	
	// document page dimensions
	const double dPageHeight = HeightOfPage;
	const double dPageWidth = WidthOfPage;

	// calculate the top and bottom printer margin
	VerticalPrinterMargin =
		(dPageHeight - dPrinterPageHeight) / 2;

	// calculate the top and bottom printer margin
	HorizontalPrinterMargin =
		(dPageWidth - dPrinterPageWidth) / 2;

	// number of printer pages
	double dPages = dDocumentHeight / dPageHeight;

	// add a page if there is a fraction of a page
	m_nNumPages = (int)dPages;
	if (!CHelper::NearlyEqual(double(m_nNumPages), dPages, 0.05))
	{
		m_nNumPages++; // account for fractional page
	}

	// let the print dialog know
	pInfo->SetMinPage(1);
	pInfo->SetMaxPage(m_nNumPages);
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnPrint(CDC* pDC, CPrintInfo* pInfo)
{
	// unlike the base class where the number of pages have to be
	// calculated, Book Designer is building pages and the number
	// is already determined.
	const double dPageHeight = HeightOfPage;
	const double dPageWidth = WidthOfPage;

	// when using the printer page height to calculate the number
	// of pages, the margins of the printer cause the calculation
	// to be out of sync with reality. This means the printer margins
	// have to be taken into account when rendering the page.
	const int nPage = (int)pInfo->m_nCurPage;
	const double dTopOfPage = ((float)(nPage - 1)) * dPageHeight;
	const double dBottomOfPage = dTopOfPage + dPageHeight;

	// the same render method used to draw on the screen
	render
	(
		pDC, 0.0, dTopOfPage, dPageWidth, dBottomOfPage
	);

} // OnPrint

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnEndPrinting(CDC* pDC, CPrintInfo* pInfo)
{
	VerticalPrinterMargin = 0;
	HorizontalPrinterMargin = 0;

	CBaseView::OnEndPrinting(pDC, pInfo);
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnLButtonDown(UINT nFlags, CPoint point)
{
	CClientDC dc(this);
	SetDrawDC(&dc);
	dc.DPtoLP(&point);
	int nX = point.x;
	int nY = point.y;
	double dX = LogicalToInches(nX);
	double dY = LogicalToInches(nY);
	double dTop = TopOfView;
	double dLeft = LeftOfView;
	dX += dLeft;
	dY += dTop;
	CBookDesignerDoc* pDoc = GetDocument();
	pDoc->LeftMouseClick = PointF(dX, dY);

	// ⭐ Convert back to document-relative logical pixels
	int docLogicalX = InchesToLogical(dX);
	int docLogicalY = InchesToLogical(dY);
	CPoint ptDocLogical(docLogicalX, docLogicalY);

	// redraw the view
	Invalidate();

	CBaseView::OnLButtonDown(nFlags, point);
} // OnLButtonDown

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnRButtonUp(UINT /* nFlags */, CPoint point)
{
	ClientToScreen(&point);
	OnContextMenu(this, point);
}

/////////////////////////////////////////////////////////////////////////////
// Scrollbar context menu
//
// Provides quick navigation commands:
//   • Top
//   • Bottom
//   • Page Up
//   • Page Down
//   • Line Up
//   • Line Down
//
// Integrates with CBaseView’s HeightScroll() and WidthScroll().
/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnContextMenu(CWnd* pWnd, CPoint point)
{
	// Convert screen coordinates to client coordinates
	ScreenToClient(&point);

	// Get the dimensions of the scrollbars
	//SCROLLBARINFO sbiHorz = { sizeof(SCROLLBARINFO) };
	SCROLLBARINFO sbiVert = { sizeof(SCROLLBARINFO) };

	//GetScrollBarInfo(OBJID_HSCROLL, &sbiHorz);
	GetScrollBarInfo(OBJID_VSCROLL, &sbiVert);

	//CRect rectHorzScroll = sbiHorz.rcScrollBar;
	CRect rectVertScroll = sbiVert.rcScrollBar;
	ScreenToClient(&rectVertScroll);

	// Check if the click is inside a scrollbar
	if
	(
		/*rectHorzScroll.PtInRect(point) ||*/
		rectVertScroll.PtInRect(point)
	)
	{
		CMenu menu;
		menu.LoadMenu(IDR_SCROLLBAR_MENU);
		CMenu* pSubMenu = menu.GetSubMenu(0);
		if (pSubMenu)
		{
			ClientToScreen(&point);
			pSubMenu->TrackPopupMenu
			(
				TPM_LEFTALIGN | TPM_RIGHTBUTTON,
				point.x, point.y, this
			);
		}
	}
	else
	{
		ClientToScreen(&point);
		theApp.GetContextMenuManager()->ShowPopupMenu(IDR_POPUP_EDIT, point.x, point.y, this, TRUE);
	}
}

/////////////////////////////////////////////////////////////////////////////
#ifdef _DEBUG

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::AssertValid() const
{
	CBaseView::AssertValid();
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::Dump(CDumpContext& dc) const
{
	CBaseView::Dump(dc);
}

/////////////////////////////////////////////////////////////////////////////
CBookDesignerDoc* CBookDesignerView::GetDocument() const // non-debug version is inline
{
	if (m_pDocument == nullptr)
	{
		return nullptr;
	}
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CBookDesignerDoc)));
	return (CBookDesignerDoc*)m_pDocument;
}

/////////////////////////////////////////////////////////////////////////////
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// the scrollbar context menu handler for ID_SCROLL_TOP
void CBookDesignerView::OnScrollTop()
{
	CScrollBar* pVert = GetScrollBarCtrl(SB_VERT);

	CBaseView::HeightScroll(SB_TOP, 0, pVert);
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnScrollBottom()
{
	CScrollBar* pVert = GetScrollBarCtrl(SB_VERT);

	CBaseView::HeightScroll(SB_BOTTOM, 0, pVert);
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnScrollPageup()
{
	CScrollBar* pVert = GetScrollBarCtrl(SB_VERT);

	CBaseView::HeightScroll(SB_PAGEUP, 0, pVert);
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnScrollPagedown()
{
	CScrollBar* pVert = GetScrollBarCtrl(SB_VERT);

	CBaseView::HeightScroll(SB_PAGEDOWN, 0, pVert);
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnScrollLineup()
{
	CScrollBar* pVert = GetScrollBarCtrl(SB_VERT);

	CBaseView::HeightScroll(SB_LINEUP, 0, pVert);
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnScrollLinedown()
{
	CScrollBar* pVert = GetScrollBarCtrl(SB_VERT);

	CBaseView::HeightScroll(SB_LINEDOWN, 0, pVert);
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnFileExportPages()
{
	PDF = false;
	ExportDocument();

} // OnFileExportPages

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnUpdateFileExportPages(CCmdUI* pCmdUI)
{
	CBookDesignerDoc* pDoc = GetDocument();
	CString csExport = pDoc->CorrectForWorkingFolder(pDoc->ExportFolder);

	pCmdUI->Enable(FALSE);

	if (!::PathFileExists(csExport))
	{
		return;
	}

	pCmdUI->Enable();
} // OnUpdateFileExportPages

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnFilePdf()
{
	PDF = true;
	ExportDocument();

} // OnFilePdf

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnUpdateFilePdf(CCmdUI* pCmdUI)
{
	OnUpdateFileExportPages(pCmdUI);

} // OnUpdateFilePdf

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnFileExportimages()
{
	CBookDesignerDoc* pDoc = GetDocument();
	pair<int, int> pairStart = pDoc->SelectedPairs.first;
	
	// the quality of the images in percent
	ULONG ulQuality = pDoc->ExportQuality;

	shared_ptr<CPageContent> pContent = pDoc->SelectedContent[pairStart];
	if (pContent != nullptr)
	{
		CString csTitle = pContent->ContentTitle;
		shared_ptr<Image> pImage = pContent->ImageContent;
		if (pImage != nullptr)
		{
			CLSID clsidEncoder;
			CImagePlus::GetEncoderClsid(L"image/png", &clsidEncoder);

			CString csImage;
			csImage.Format(L".\\Images\\%s.png", csTitle);

			// JPEG quality parameter
			Gdiplus::EncoderParameters params;
			params.Count = 1;
			params.Parameter[0].Guid = Gdiplus::EncoderQuality;
			params.Parameter[0].Type = Gdiplus::EncoderParameterValueTypeLong;
			params.Parameter[0].NumberOfValues = 1;
			params.Parameter[0].Value = &ulQuality;
			pImage->Save(csImage, &clsidEncoder, &params);
		}
	}
} // OnFileExportimages

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnUpdateFileExportimages(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(FALSE);
	if (::PathFileExists(L".\\Images\\"))
	{
		CBookDesignerDoc* pDoc = GetDocument();
		if (pDoc->SingleSelection)
		{
			pCmdUI->Enable();
		}
	}

} // OnUpdateFileExportimages

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint)
{
	CBaseView::OnUpdate(pSender, lHint, pHint);

} // OnUpdate

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerView::OnActivateView
(
	BOOL bActivate, CView* pActivateView, CView* pDeactiveView
)
{
	CBaseView::OnActivateView(bActivate, pActivateView, pDeactiveView);
	if (bActivate)
	{
		CBookDesignerDoc* pDoc = GetDocument();
		if (pDoc != nullptr)
		{
			CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
			CPropertiesWnd* pProperties = pFrame->PropertiesPane;
			pProperties->UpdatePropertiesFromDocument(pDoc);
			pProperties->UpdateTableOfContents(pDoc);
		}
	}
} // OnActivateView

/////////////////////////////////////////////////////////////////////////////
