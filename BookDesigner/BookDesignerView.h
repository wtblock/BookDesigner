/////////////////////////////////////////////////////////////////////////////
// Copyright (c) 2025 by W. T. Block, All Rights Reserved
/////////////////////////////////////////////////////////////////////////////
#pragma once
#include "BaseView.h"
#include "PageContent.h"
#include "ImagePlus.h"

/////////////////////////////////////////////////////////////////////////////
class CBookDesignerDoc;

/////////////////////////////////////////////////////////////////////////////
// CBookDesignerView
//
// Specialized view class for BookDesigner, derived from CBaseView.
//
// Purpose:
//   • Render complete multi‑page photo books using device‑independent
//     logical coordinates (inches).
//   • Provide unified rendering for:
//         - Screen display
//         - Print preview
//         - Printer output
//         - High‑DPI image export
//         - PDF export
//   • Draw page components in layers:
//         1. Margins
//         2. Header
//         3. Footer
//         4. Title page
//         5. Table of contents
//         6. Image rectangles
//
//   • Support classic scrollbars, context menus, and keyboard navigation.
//   • Provide high‑quality image rendering using CImagePlus to honor
//     GDI mapping mode across all devices.
//
// Why this class exists:
//   BookDesigner builds entire books — not single pages. Rendering must
//   be consistent across screen, printer, and export. CBaseView provides
//   the logical coordinate system; CBookDesignerView provides the book‑
//   specific drawing logic.
//
// Responsibilities:
//   • Override render() to draw multi‑page content.
//   • Draw margins, headers, footers, title page, TOC, and images.
//   • Export pages as JPEG or PDF using high‑DPI rendering.
//   • Manage scrollbars and context menus.
//   • Update the Properties pane with page metadata.
//
// All document‑specific drawing is performed here; CBaseView handles
// device context setup, scrolling, zooming, and mapping modes.
/////////////////////////////////////////////////////////////////////////////
class CBookDesignerView : public CBaseView
{
// public types
public:
	enum IMAGE_ROTATION
	{
		RotateNone,
		RotateCW,
		RotateCCW
	};

// protected data
protected:
	// vertical printer margin (top and bottom)
	double m_dVerticalPrinterMargin;

	// horizontal printer margin (left and right)
	double m_dHorizontalPrinterMargin;

// public properties
public:
	// title height in logical pixels
	int GetTitleHeight();
	// title height in logical pixels
	__declspec(property(get = GetTitleHeight))
		int TitleHeight;

	// vertical printer margin (top and bottom)
	double GetVerticalPrinterMargin()
	{
		return m_dVerticalPrinterMargin;
	}
	// vertical printer margin (top and bottom)
	void SetVerticalPrinterMargin(double value)
	{
		m_dVerticalPrinterMargin = value;
	}
	// vertical printer margin (top and bottom)
	__declspec
	(
		property
		(
			get = GetVerticalPrinterMargin, 
			put = SetVerticalPrinterMargin
		)
	)
	double VerticalPrinterMargin;

	// vertical printer margin (top and bottom)
	double GetHorizontalPrinterMargin()
	{
		return m_dHorizontalPrinterMargin;
	}
	// vertical printer margin (top and bottom)
	void SetHorizontalPrinterMargin(double value)
	{
		m_dHorizontalPrinterMargin = value;
	}
	// vertical printer margin (top and bottom)
	__declspec
	(
		property
		(
			get = GetHorizontalPrinterMargin, 
			put = SetHorizontalPrinterMargin
		)
	)
	double HorizontalPrinterMargin;

	// The margin rectangle in inches
	Gdiplus::RectF GetRealMargin();
	// The margin rectangle in inches
	__declspec(property(get = GetRealMargin))
		Gdiplus::RectF RealMargin;

	// The margin rectangle varies depending on the page
	// number being an even or odd number. Even pages are
	// on the left side of the printed book and odd pages
	// are on the right side of the printed book
	CRect GetMarginRectangle()
	{
		Gdiplus::RectF fRect = RealMargin;

		CRect value
		(
			InchesToLogical(fRect.X),
			InchesToLogical(fRect.Y),
			InchesToLogical(fRect.X + fRect.Width),
			InchesToLogical(fRect.Y + fRect.Height)
		);

		return value;
	}
	// The margin rectangle varies depending on the page
	// number being an even or odd number. Even pages are
	// on the left side of the printed book and odd pages
	// are on the right side of the printed book
	__declspec(property(get = GetMarginRectangle))
		CRect MarginRectangle;

	// logical margin offset that compensates for printer margins
	CPoint GetMarginOffset()
	{
		int nX = InchesToLogical(HorizontalPrinterMargin);
		int nY = InchesToLogical(VerticalPrinterMargin);
		CPoint value(-nX, -nY);
		return value;
	}
	// logical margin offset that compensates for printer margins
	__declspec(property(get = GetMarginOffset))
		CPoint MarginOffset;

// protected methods
protected:
	// make room for the title when drawing images
	void AdjustRectForTitle
	(
		CRect& rect, int titleHeight, IMAGE_ROTATION ir
	);

	// draw the title on images and account for rotation and available space
	void DrawTitle
	(
		CDC* pDC, const CString& title,
		const CRect& rectImage, int titleHeight,
		IMAGE_ROTATION ir
	);

// public methods
public:
	CBookDesignerDoc* GetDocument() const;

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
	void DrawViewRulers
	(
		CDC* pDC,
		int nLeftOfView, int nTopOfView,
		int nRightOfView, int nBottomOfView
	);

	/////////////////////////////////////////////////////////////////////////////
	// RenderMargins
	//
	// Draws page margins and page boundary lines.
	//
	// Behavior:
	//   • Draws outer margin rectangle on page 1.
	//   • Draws bottom‑of‑page line when not printing/exporting.
	//   • Uses logical inches for consistent layout across devices.
	/////////////////////////////////////////////////////////////////////////////
	void RenderMargins
	(
		CDC* pDC, double dLeftOfView, double dTopOfView,
		double dRightOfView, double dBottomOfView
	);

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
	void RenderHeader
	(
		CDC* pDC, double dLeftOfView, double dTopOfView,
		double dRightOfView, double dBottomOfView
	);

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
	void RenderFooter
	(
		CDC* pDC, double dLeftOfView, double dTopOfView,
		double dRightOfView, double dBottomOfView
	);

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
	void RenderTitlePage
	(
		CDC* pDC, double dLeftOfView, double dTopOfView,
		double dRightOfView, double dBottomOfView
	);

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
	void RenderTableOfContentsPage
	(
		CDC* pDC, double dLeftOfView, double dTopOfView,
		double dRightOfView, double dBottomOfView
	);

	/////////////////////////////////////////////////////////////////////////////
	// change the image rectangle to make room for the title if necessary
	CRect CBookDesignerView::ComputeImageRect
	(
		shared_ptr<Image>& pImage,
		const CRect* pRect,
		IMAGE_ROTATION ir
	);

	/////////////////////////////////////////////////////////////////////////////
	// DrawImage
	//
	// Draws a single image inside its assigned rectangle.
	//
	// Behavior:
	//   • Preserves aspect ratio.
	//   • Centers image within rectangle.
	//   • Uses CImagePlus to honor GDI mapping mode across devices.
	/////////////////////////////////////////////////////////////////////////////
	CRect DrawImage
	(
		CDC* pDC, 
		shared_ptr<Image>& pImage, 
		const CRect* pRect, 
		bool bSelected,
		IMAGE_ROTATION ir = RotateNone
	);

	/////////////////////////////////////////////////////////////////////////////
	void CBookDesignerView::DrawImageWithTitle
	(
		CDC* pDC,
		shared_ptr<CPageContent> pContent,
		shared_ptr<Image>& pImage,
		const CRect* pRect,
		bool bSelected,
		IMAGE_ROTATION ir = RotateNone
	);

	/////////////////////////////////////////////////////////////////////////////
	// RenderImagePage
	//
	// Draws all images on the current page.
	//
	// Behavior:
	//   • Skips overhead pages.
	//   • Only draws images whose rectangles intersect the visible region.
	//   • Uses FindImage() to retrieve cached GDI+ Image objects.
	/////////////////////////////////////////////////////////////////////////////
	void RenderImagePage
	(
		CDC* pDC, double dLeftOfView, double dTopOfView,
		double dRightOfView, double dBottomOfView
	);

	/////////////////////////////////////////////////////////////////////////////
	// ExportDocument
	//
	// Exports selected pages as:
	//   • High‑DPI JPEG images
	//   • Multi‑page PDF (with bookmarks + metadata)
	//
	// Behavior:
	//   • Creates high‑resolution GDI+ Bitmap per page.
	//   • Renders page using logical inches.
	//   • Encodes JPEG in memory for PDF embedding.
	//   • Shows progress dialog with cancel support.
	//   • Writes PDF metadata (title, author, subject, keywords).
	/////////////////////////////////////////////////////////////////////////////
	void ExportDocument();

// protected overrides
protected:
	virtual void OnInitialUpdate(); // called first time after construct
	virtual BOOL OnPreparePrinting(CPrintInfo* pInfo);
	virtual void OnBeginPrinting(CDC* pDC, CPrintInfo* pInfo);
	virtual void OnPrint(CDC* pDC, CPrintInfo* pInfo);
	virtual void OnEndPrinting(CDC* pDC, CPrintInfo* pInfo);
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

// public overrides
public:
	/////////////////////////////////////////////////////////////////////////////
	// render
	//
	// Master rendering function for BookDesigner.
	//
	// Behavior:
	//   • Loops through all pages in the document.
	//   • Draws only pages that intersect the visible region.
	//   • Calls all page‑component renderers in order:
	//         RenderMargins
	//         RenderHeader
	//         RenderFooter
	//         RenderTitlePage
	//         RenderTableOfContentsPage
	//         RenderImagePage
	//
	//   • Updates Properties pane with current page metadata.
	/////////////////////////////////////////////////////////////////////////////
	virtual void render
	(
		CDC* pDC,
		double dLeftOfView,
		double dTopOfView,
		double dRightOfView,
		double dBottomOfView
	);
	virtual void OnDraw(CDC* pDC);  // overridden to draw this view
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
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	virtual void OnUpdate(CView* /*pSender*/, LPARAM /*lHint*/, CObject* /*pHint*/);
	virtual void OnActivateView(BOOL bActivate, CView* pActivateView, CView* pDeactiveView);
	virtual void OnEndPrintPreview(CDC* pDC, CPrintInfo* pInfo, POINT point, CPreviewView* pView);

// public constructor/destructor
public:
	CBookDesignerView() noexcept;
	virtual ~CBookDesignerView();
	DECLARE_DYNCREATE(CBookDesignerView)

	// Generated message map functions
protected:
	afx_msg void OnFilePrintPreview();
	afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnScrollTop();
	afx_msg void OnScrollBottom();
	afx_msg void OnScrollPageup();
	afx_msg void OnScrollPagedown();
	afx_msg void OnScrollLineup();
	afx_msg void OnScrollLinedown();
	afx_msg void OnFileExportPages();
	afx_msg void OnUpdateFileExportPages(CCmdUI* pCmdUI);
	afx_msg void OnFilePdf();
	afx_msg void OnUpdateFilePdf(CCmdUI* pCmdUI);
	afx_msg void OnFileExportimages();
	afx_msg void OnUpdateFileExportimages(CCmdUI* pCmdUI);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
};

/////////////////////////////////////////////////////////////////////////////
#ifndef _DEBUG
// debug version in BookDesignerView.cpp
inline CBookDesignerDoc* CBookDesignerView::GetDocument() const
{
	return reinterpret_cast<CBookDesignerDoc*>(m_pDocument);
}
#endif

/////////////////////////////////////////////////////////////////////////////
