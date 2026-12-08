/////////////////////////////////////////////////////////////////////////////
// Copyright © 2026, by W. T. Block, all rights reserved
/////////////////////////////////////////////////////////////////////////////
#pragma once
#include "BaseDoc.h"
#include "BookDesigner.h"
#include "BookDesignerView.h"
#include "ClimateDatabase.h"
#include "ClimateTemperature.h"
#include "NaturalLanguage.h"
#include "Page.h"
#include "SmartArray.h"
#include "ZipReader.h"
#include "ZipWriter.h"
#include <xmllite.h>

/////////////////////////////////////////////////////////////////////////////
class CBookDesignerDoc : public CBaseDoc
{
// public definitions
public:
	// Temporary storage for BD PNGs before ZIP packaging
	struct CEPNG
	{
		CString filename;
		std::vector<BYTE> bytes;
	};

	std::vector<CEPNG> m_arrCEPNGs;

// protected data
protected:
	DECLARE_DYNCREATE(CBookDesignerDoc)

	// mouse click in document inches
	PointF m_LeftMouseClick;

	// collection of pages containing image names and rectangles
	CSmartArray<CPage> m_arrPages;

	// a collection of images linked to in markdown files
	CKeyedCollection<CString, CImagePlus> m_keyMarkdownImages;

	// selected images where the first pair is the start page
	// and image number (0..3) and the second pair is the end 
	// page and image number. If start and end are the same, 
	// a single image is selected. No selection is a start 
	// page of -1.
	pair < pair<int, int>, pair<int, int> > m_pairSelection;

	// table of contents lines for the entire document where
	// the string is the title and the int is the page
	// number where the title begins. Return value is the
	// number of lines.
	vector<pair<CString, int>> m_arrTOC;

	// table of links populates the property panel links
	vector<pair<CString, int>> m_arrTOL;

	// collection of page numbers to be exported
	CKeyedCollection<UINT, UINT> m_keyExportPages;

	// logical pixels per inch
	int m_nMap;

	// top margin in inches
	double m_dTopMargin;

	// bottom margin in inches
	double m_dBottomMargin;

	// inside margin in inches
	double m_dInsideMargin;

	// outside margin in inches
	double m_dOutsideMargin;

	// gutter in inches
	double m_dGutter;

	// number of pages in the document
	UINT m_nPages;

	// current page
	UINT m_nPage;

	// number of images in the document
	UINT m_nImages;

	// height of document in inches
	double m_dHeight;

	// height of page in inches
	double m_dHeightOfPage;

	// width of page in inches
	double m_dWidthOfPage;

	// document export folder
	CString m_csExportFolder;

	// document export pages: blank for all, 
	// example: 5-9, 11, 15 mean pages 5 through 9 and pages 11 and 15
	CString m_csExportPages;

	// Dots Per Inch when exporting the document
	UINT m_nExportDPI;

	// Image quality in percent between 1 and 100
	// document title
	UINT m_nExportQuality;

	// document title
	CString m_csTitle;

	// document subtitle
	CString m_csSubtitle;

	// document publisher
	CString m_csPublisher;

	// document ISBN
	CString m_csISBN;

	// document copyright
	CString m_csCopyright;

	// document description
	CString m_csDescription;

	// working folder
	CString m_csWorkingFolder;

	/////////////////////////////////////////////////////////////////////////////
	// render properties
	/////////////////////////////////////////////////////////////////////////////
	// 5B. Output (Plot, Image, Map, MD)
	CString m_csOutput;

	// is the title of this content included in the table of contents page
	bool m_bTOC;

	// font size in points for drawing the title
	long m_nTitleFontSizePoints;

	// title of the content
	CString m_csContentTitle;

	// 5C. Layout (Full, Half, Quarter)
	CString m_csLayout;

	// 5D. Placement (append, insert, or replace)
	CString m_csPlacement;

	// pathname of the image content
	CString m_csImagePath;

	// pathname of the markdown content
	CString m_csMdPath;

	// get a pointer to the zip reader
	shared_ptr<CZipReader> m_pZipReader;

	// get a pointer to the zip writer
	shared_ptr<CZipWriter> m_pZipWriter;

// public properties
public:
	// image referenced in a markdown file 
	shared_ptr<CImagePlus> GetMarkdownImage(CString key)
	{
		shared_ptr<CImagePlus> value;
		if (m_keyMarkdownImages.Exists[key])
		{
			value = m_keyMarkdownImages.find(key);
		}
		return value;
	}
	// image referenced in a markdown file 
	void SetMarkdownImage(CString key, shared_ptr<CImagePlus> value)
	{
		if (!m_keyMarkdownImages.Exists[key])
		{
			m_keyMarkdownImages.add(key, value);
		}
	}
	// image referenced in a markdown file 
	__declspec(property(get = GetMarkdownImage, put = SetMarkdownImage))
		shared_ptr<CImagePlus> MarkdownImage[];

	// get a pointer to the zip reader
	shared_ptr<CZipReader> GetZipReader()
	{
		if (m_pZipReader == nullptr)
		{
			m_pZipReader = make_shared<CZipReader>();
		}
		return m_pZipReader;
	}
	// get a pointer to the zip reader
	__declspec(property(get = GetZipReader))
		shared_ptr<CZipReader> ZipReader;

	// get a pointer to the zip writer
	shared_ptr<CZipWriter> GetZipWriter()
	{
		if (m_pZipWriter == nullptr)
		{
			m_pZipWriter = make_shared<CZipWriter>();
		}
		return m_pZipWriter;
	}
	// get a pointer to the zip writer
	__declspec(property(get = GetZipWriter))
		shared_ptr<CZipWriter> ZipWriter;

	// number of pages in the table of contents
	UINT GetTableOfContentsPages()
	{
		UINT nLines = (UINT)TitleTableOfContents.size();
		UINT value = nLines / 55;
		if (nLines % 55 != 0)
		{
			value++;
		}
		return value;
	}
	// number of pages in the table of contents
	__declspec(property(get = GetTableOfContentsPages))
		UINT TableOfContentsPages;

	// existing number of pages for the table of contents
	UINT GetExistingPagesForTOC()
	{
		UINT value = 0;
		bool bDone = false;
		for (auto& node : m_arrPages.Items)
		{
			CPage::PAGE_TYPE eType = node->PageType;
			switch (eType)
			{
			case CPage::pageCover:
				break;
			case CPage::pageContent:
				bDone = true;
				break;
			case CPage::pageTOC:
				value++;
			}

			// if we are past the TOC pages, we are done
			if (bDone)
			{
				break;
			}
		}
		return value;
	}
	// existing number of pages for the table of contents
	__declspec(property(get = GetExistingPagesForTOC))
		UINT ExistingPagesForTOC;

	// number of pages in the document
	virtual UINT GetPages()
	{
		return m_nPages;
	}
	// number of pages in the document
	void SetPages(UINT value)
	{
		m_nPages = value;
	}
	// number of pages in the document
	__declspec(property(get = GetPages, put = SetPages))
		UINT Pages;

	// logical pixels per inch
	virtual int GetMap()
	{
		return m_nMap;
	}
	// logical pixels per inch
	void SetMap(int value)
	{
		m_nMap = value;
	}
	// logical pixels per inch
	__declspec(property(get = GetMap, put = SetMap))
		int Map;

	// current page number of the entire document
	// including the overhead pages of title and
	// table of contents.
	virtual UINT GetPage()
	{
		return m_nPage;
	}
	// current page number of the entire document
	// including the overhead pages of title and
	// table of contents.
	void SetPage(UINT value)
	{
		m_nPage = value;
	}
	// current page number of the entire document
	// including the overhead pages of title and
	// table of contents.
	__declspec(property(get = GetPage, put = SetPage))
		UINT Page;

	// current page object where page objects contain
	// the rendered images and the indexing is zero
	// based compared to document pages that are one based 
	// and include overhead pages for the title page and 
	// the table of contents page.
	shared_ptr<CPage> GetCurrentPage()
	{
		shared_ptr<CPage> value;

		// this is a one based page number: 1..n
		UINT nPage = Page;

		// look up with zero based page number
		value = m_arrPages.get((long)nPage - 1);
		return value;
	}
	// current page object where page objects contain
	// the rendered images and the indexing is zero
	// based compared to document pages that are one based 
	// and include overhead pages for the title page and 
	// the table of contents page.
	__declspec(property(get = GetCurrentPage))
		shared_ptr<CPage> CurrentPage;

	// mouse click in document inches
	PointF GetLeftMouseClick()
	{
		return m_LeftMouseClick;
	}
	// mouse click in document inches
	void SetLeftMouseClick(PointF pt)
	{
		m_LeftMouseClick = pt;
		double dY = pt.Y;
		double dX = pt.X;
		int nX = InchesToLogical(dX);
		int nY = InchesToLogical(dY);
		CPoint ptLogical(nX, nY);

		long lPage = (UINT)(dY / HeightOfPage);
		shared_ptr<CPage> pPage = m_arrPages.get(lPage);
		if (pPage != nullptr)
		{	
			vector<CRect> arrRects = pPage->Rectangles;
			int nPage = pPage->Page;
			int nImage = -1;
			for (auto& rectImage : arrRects)
			{
				nImage++;
				if (rectImage.PtInRect(ptLogical))
				{
					SelectLimit[nPage] = nImage;
					return;
				}
			}
		}
		SelectLimit[-1] = -1;
	}
	// mouse click in document inches
	__declspec(property(get = GetLeftMouseClick, put = SetLeftMouseClick))
		PointF LeftMouseClick;

	// is there a selection?
	bool GetSelection()
	{
		bool value = false;
		pair<int, int> pairStart = m_pairSelection.first;
		int nPage = pairStart.first;
		value = nPage >= 1;
		return value;
	}
	// is there a selection?
	__declspec(property(get = GetSelection))
		bool Selection;

	// is there a single item selected
	bool GetSingleSelection()
	{
		bool value = false;
		pair<int, int> pairStart = SelectedPairs.first;
		pair<int, int> pairEnd = SelectedPairs.second;
		bool bSelection = Selection;
		value = bSelection && pairStart == pairEnd;
		return value;
	}
	// is there a single item selected
	__declspec(property(get = GetSingleSelection))
		bool SingleSelection;

	// the selection definition
	pair < pair<int, int>, pair<int, int> >& GetSelectedPairs()
	{
		return m_pairSelection;
	}
	// the selection definition
	__declspec(property(get = GetSelectedPairs))
		pair < pair<int, int>, pair<int, int> > SelectedPairs;

	// number of selected pages
	int GetSelectedPages()
	{
		int value = 0;
		if (Selection)
		{
			pair<int, int> pairStart = SelectedPairs.first;
			pair<int, int> pairEnd = SelectedPairs.second;
			value = pairEnd.first - pairStart.first;
			value++;
		}
		return value;
	}
	// number of selected pages
	__declspec(property(get = GetSelectedPages))
		int SelectedPages;

	// selected plot
	shared_ptr<CPageContent> GetSelectedContent(pair<int, int> pairSelection)
	{
		shared_ptr<CPageContent> value;
		UINT uiPage = pairSelection.first - 1;
		int nImageSelection = pairSelection.second;
		size_t nPages = m_arrPages.Count;
		if (0 < uiPage && uiPage < nPages)
		{
			shared_ptr<CPage> pPage = m_arrPages.get(uiPage);
			int nImage = 0;
			for (auto& plot : pPage->Content.Items)
			{
				if (nImage == nImageSelection)
				{
					value = plot.second;
					return value;
				}
				nImage++;
			}
		}
		return value;
	}
	// selected plot
	__declspec(property(get = GetSelectedContent))
		shared_ptr<CPageContent> SelectedContent[];

	// page content number by title and one based page number
	int GetPageContentIndex(int nPage, CString csTitle)
	{
		int value = -1;
		nPage--; // zero base index
		int nPages = (int)m_arrPages.Count;
		if (0 <= nPage && nPage < nPages)
		{
			shared_ptr<CPage> pPage = m_arrPages.get(nPage);
			int nImage = 0;
			for (auto& node : pPage->Content.Items)
			{
				CString csContent = node.second->ContentTitle;
				if (csContent == csTitle)
				{
					value = nImage;
					break;
				}
				nImage++;
			}
		}
		return value;
	}
	// page content number by title and one based page number
	__declspec(property(get = GetPageContentIndex))
		int PageContentIndex[][];

	// is the given page image pair selected? Returns true is the pair
	// is the current selection or if it falls within the multiple 
	// selection range
	bool GetSelected(pair<int, int> pairImage)
	{
		int nPage = pairImage.first;
		int nImage = pairImage.second;

		bool value = false;
		if (Selection)
		{
			pair<int, int> pairStart = m_pairSelection.first;
			pair<int, int> pairEnd = m_pairSelection.second;
			bool bMultiple = pairStart != pairEnd;
			if (bMultiple)
			{
				if (pairStart.first <= nPage && nPage <= pairEnd.first)
				{
					if (pairStart.first == nPage && nPage == pairEnd.first)
					{
						value = 
							nImage >= pairStart.second && 
							nImage <= pairEnd.second;
					}
					else if (nPage == pairStart.first)
					{
						value = nImage >= pairStart.second;
					}
					else if (nPage == pairEnd.first)
					{
						value = nImage <= pairEnd.second;
					}
					else
					{
						value = pairStart.first < nPage && nPage < pairEnd.first;
					}
				}
			}
			else
			{
				value = pairStart == pairImage;
			}
		}
		return value;
	}
	// is the given page image pair selected? Returns true is the pair
	// is the current selection or if it falls within the multiple 
	// selection range
	__declspec(property(get = GetSelected))
		bool Selected[];

	// given a page number return its image if the page matches 
	// the beginning or ending page limit
	int GetSelectLimit(int nPage)
	{
		int value = -1;
		if (Selection)
		{
			pair<int, int> pairStart = m_pairSelection.first;
			pair<int, int> pairEnd = m_pairSelection.second;
			if (nPage == pairStart.first)
			{
				value = pairStart.second;
			}
			else if (nPage == pairEnd.first)
			{
				value = pairEnd.second;
			}
		}
		return value;
	}
	// set the image number of the given page at the 
	// beginning or ending of the selection
	void SetSelectLimit(int nPage, int nImage);
	// select an image on a given page number
	__declspec(property(get = GetSelectLimit, put = SetSelectLimit))
		int SelectLimit[];

	// get a page image 
	
	// height of page in inches
	virtual double GetHeightOfPage()
	{
		return m_dHeightOfPage;
	}
	// height of page in inches
	void SetHeightOfPage(double value)
	{
		m_dHeightOfPage = value;
	}
	// height of page in inches
	__declspec(property(get = GetHeightOfPage, put = SetHeightOfPage))
		double HeightOfPage;

	// width of page in inches
	virtual double GetWidthOfPage()
	{
		return m_dWidthOfPage;
	}
	// width of page in inches
	void SetWidthOfPage(double value)
	{
		m_dWidthOfPage = value;
	}
	// width of page in inches
	__declspec(property(get = GetWidthOfPage, put = SetWidthOfPage))
		double WidthOfPage;

	// top of page in inches
	double GetTopOfPage()
	{
		double value = 0;
		const UINT nPage = Page;
		const double dHeight = HeightOfPage;
		value = dHeight * (nPage - 1);
		return value;
	}
	// top of page in inches
	__declspec(property(get = GetTopOfPage))
		double TopOfPage;

	// bottom of page in inches
	double GetBottomOfPage()
	{
		double value = TopOfPage;
		const double dHeight = HeightOfPage;
		value += dHeight;
		return value;
	}
	// bottom of page in inches
	__declspec(property(get = GetBottomOfPage))
		double BottomOfPage;

	// height of document in inches
	virtual double GetHeight()
	{
		m_dHeight = HeightOfPage * Pages;
		return m_dHeight;
	}
	// height of document in inches
	void SetHeight(double value)
	{
		m_dHeight = value;
	}
	// height of document in inches
	__declspec(property(get = GetHeight, put = SetHeight))
		double Height;

	// width of document in inches
	virtual double GetWidth()
	{
		return WidthOfPage;
	}
	// width of document in inches
	void SetWidth(double value)
	{
		WidthOfPage = value;
	}
	// width of document in inches
	__declspec(property(get = GetWidth, put = SetWidth))
		double Width;

	// top margin in inches
	double GetTopMargin()
	{
		return m_dTopMargin;
	}
	// top margin in inches
	void SetTopMargin(double value)
	{
		m_dTopMargin = value;
	}
	// top margin in inches
	__declspec(property(get = GetTopMargin, put = SetTopMargin))
		double TopMargin;

	// bottom margin in inches
	double GetBottomMargin()
	{
		return m_dBottomMargin;
	}
	// bottom margin in inches
	void SetBottomMargin(double value)
	{
		m_dBottomMargin = value;
	}
	// bottom margin in inches
	__declspec(property(get = GetBottomMargin, put = SetBottomMargin))
		double BottomMargin;

	// inside margin in inches
	double GetInsideMargin()
	{
		return m_dInsideMargin;
	}
	// inside margin in inches
	void SetInsideMargin(double value)
	{
		m_dInsideMargin = value;
	}
	// inside margin in inches
	__declspec(property(get = GetInsideMargin, put = SetInsideMargin))
		double InsideMargin;

	// outside margin in inches
	double GetOutsideMargin()
	{
		return m_dOutsideMargin;
	}
	// outside margin in inches
	void SetOutsideMargin(double value)
	{
		m_dOutsideMargin = value;
	}
	// outside margin in inches
	__declspec(property(get = GetOutsideMargin, put = SetOutsideMargin))
		double OutsideMargin;

	// gutter in inches
	double GetGutter()
	{
		return m_dGutter;
	}
	// gutter in inches
	void SetGutter(double value)
	{
		m_dGutter = value;
	}
	// gutter in inches
	__declspec(property(get = GetGutter, put = SetGutter))
		double Gutter;

	// left margin of the current page
	double GetLeftMargin()
	{
		double value = InsideMargin + Gutter;
		const UINT nPage = Page;
		const bool bEven = CHelper::GetEven(nPage);
		if (bEven)
		{
			value = OutsideMargin;
		}
		return value;
	}
	// left margin of the current page
	__declspec(property(get = GetLeftMargin))
		double LeftMargin;

	// right margin of the current page
	double GetRightMargin()
	{
		double value = InsideMargin + Gutter;
		const UINT nPage = Page;
		const bool bOdd = CHelper::GetOdd(nPage);
		if (bOdd)
		{
			value = OutsideMargin;
		}
		return value;
	}
	// right margin of the current page
	__declspec(property(get = GetRightMargin))
		double RightMargin;

	// The margin rectangle varies depending on the page
	// number being an even or odd number. Even pages are
	// on the left side of the printed book and odd pages
	// are on the right side of the printed book
	CRect GetMarginRectangle()
	{
		const double dTopOfPage = TopOfPage;
		const double dBottomOfPage = BottomOfPage;
		const double dRightOfPage = Width;

		const double dTopMargin = TopMargin;
		const double dBottomMargin = BottomMargin;
		const double dLeftMargin = LeftMargin;
		const double dRightMargin = RightMargin;

		const int nTop = InchesToLogical(dTopOfPage + dTopMargin);
		const int nBottom = InchesToLogical(dBottomOfPage - dBottomMargin);
		const int nLeft = InchesToLogical(dLeftMargin);
		const int nRight = InchesToLogical(dRightOfPage - dRightMargin);

		CRect value(nLeft, nTop, nRight, nBottom);

		return value;
	}
	// The margin rectangle varies depending on the page
	// number being an even or odd number. Even pages are
	// on the left side of the printed book and odd pages
	// are on the right side of the printed book
	__declspec(property(get = GetMarginRectangle))
		CRect MarginRectangle;

	// The margin rectangle in inches
	Gdiplus::RectF GetRealMargin()
	{
		const double dTopOfPage = TopOfPage;
		const double dBottomOfPage = BottomOfPage;
		const double dRightOfPage = Width;

		const double dTopMargin = TopMargin;
		const double dBottomMargin = BottomMargin;
		const double dLeftMargin = LeftMargin;
		const double dRightMargin = RightMargin;

		const REAL fTop = float(dTopOfPage + dTopMargin);
		const REAL fBottom = float(dBottomOfPage - dBottomMargin);
		const REAL fLeft = float(dLeftMargin);
		const REAL fRight = float(dRightOfPage - dRightMargin);

		Gdiplus::RectF value(fLeft, fTop, fRight - fLeft, fBottom - fTop);

		return value;
	}
	// The margin rectangle in inches
	__declspec(property(get = GetRealMargin))
		Gdiplus::RectF RealMargin;

	// the image is based on the margin rectangle expressed
	// as a landscape version (rotated 90 degrees) in pixels
	CRect GetImageRectangle()
	{
		Gdiplus::RectF fRect = RealMargin;
		float fWidth = fRect.Width;
		float fHeight = fRect.Height;
		int nWidth = int(fWidth * ExportDPI);
		int nHeight = int(fHeight * ExportDPI);
		CRect value(0, 0, nHeight, nWidth);
		return value;
	}
	// the image is based on the margin rectangle expressed
	// as a landscape version (rotated 90 degrees) in pixels
	__declspec(property(get = GetImageRectangle))
		CRect ImageRectangle;

	// table of contents lines for the entire document where
	// the string is the album title and the int is the page
	// number where the album begins. Return value is the
	// number of lines.
	vector<pair<CString, int>>& GetTitleTableOfContents();
	// table of contents lines for the entire document where
	// the string is the album title and the int is the page
	// number where the album begins. Return value is the
	// number of lines.
	__declspec(property(get = GetTitleTableOfContents))
		vector<pair<CString, int>>& TitleTableOfContents;

	// table of links populates the property panel links
	vector<pair<CString, int>>& GetTableOfLinks();
	// table of links populates the property panel links
	__declspec(property(get = GetTableOfLinks))
		vector<pair<CString, int>>& TableOfLinks;

	// document export folder
	CString GetExportFolder()
	{
		return m_csExportFolder;
	}
	// document export folder
	void SetExportFolder(CString value)
	{
		if (!value.IsEmpty())
		{
			if (value.Right(1) != L"\\")
			{
				value += L"\\";
			}
		}
		m_csExportFolder = value;
	}
	// document export folder
	__declspec(property(get = GetExportFolder, put = SetExportFolder))
		CString ExportFolder;

	// document export pages: blank for all, 
	// example: 5-9, 11, 15 mean pages 5 through 9 and pages 11 and 15
	CString GetExportPages()
	{
		return m_csExportPages;
	}
	// document export pages: blank for all, 
	// example: 5-9, 11, 15 mean pages 5 through 9 and pages 11 and 15
	void SetExportPages(CString value)
	{
		m_csExportPages = value;
	}
	// document export pages: blank for all, 
	// example: 5-9, 11, 15 mean pages 5 through 9 and pages 11 and 15
	__declspec(property(get = GetExportPages, put = SetExportPages))
		CString ExportPages;

	// collection of page numbers to be exported
	CKeyedCollection<UINT, UINT>& GetExportPageNumbers();
	// collection of page numbers to be exported
	__declspec(property(get = GetExportPageNumbers))
		CKeyedCollection<UINT, UINT>& ExportPageNumbers;

	// Dots Per Inch when exporting the document
	UINT GetExportDPI()
	{
		return m_nExportDPI;
	}
	// Dots Per Inch when exporting the document
	void SetExportDPI(UINT value)
	{
		m_nExportDPI = value;
	}
	// Dots Per Inch when exporting the document
	__declspec(property(get = GetExportDPI, put = SetExportDPI))
		UINT ExportDPI;

	// Image quality in percent between 1 and 100
	UINT GetExportQuality()
	{
		return m_nExportQuality;
	}
	// Image quality in percent between 1 and 100
	void SetExportQuality(UINT value)
	{
		if (value < 1)
		{
			value = 75;
		}
		else if (value > 100)
		{
			value = 100;
		}
		m_nExportQuality = value;
	}
	// Image quality in percent between 1 and 100
	__declspec(property(get = GetExportQuality, put = SetExportQuality))
		UINT ExportQuality;

	// document title
	CString GetTitle()
	{
		return m_csTitle;
	}
	// document title
	void SetTitle(CString value)
	{
		m_csTitle = value;
	}
	// document title
	__declspec(property(get = GetTitle, put = SetTitle))
		CString Title;

	// document subtitle
	CString GetSubtitle()
	{
		return m_csSubtitle;
	}
	// document subtitle
	void SetSubtitle(CString value)
	{
		m_csSubtitle = value;
	}
	// document subtitle
	__declspec(property(get = GetSubtitle, put = SetSubtitle))
		CString Subtitle;

	// document publisher
	CString GetPublisher()
	{
		return m_csPublisher;
	}
	// document publisher
	void SetPublisher(CString value)
	{
		m_csPublisher = value;
	}
	// document publisher
	__declspec(property(get = GetPublisher, put = SetPublisher))
		CString Publisher;

	// document ISBN
	CString GetISBN()
	{
		return m_csISBN;
	}
	// document ISBN
	void SetISBN(CString value)
	{
		m_csISBN = value;
	}
	// document ISBN
	__declspec(property(get = GetISBN, put = SetISBN))
		CString ISBN;

	// document copyright
	CString GetCopyright()
	{
		return m_csCopyright;
	}
	// document copyright
	void SetCopyright(CString value)
	{
		m_csCopyright = value;
	}
	// document copyright
	__declspec(property(get = GetCopyright, put = SetCopyright))
		CString Copyright;

	// document description
	CString GetDescription()
	{
		return m_csDescription;
	}
	// document description
	void SetDescription(CString value)
	{
		m_csDescription = value;
	}
	// document description
	__declspec(property(get = GetDescription, put = SetDescription))
		CString Description;

	// the view associated with this document
	CBookDesignerView* GetBookDesignerView();
	// the view associated with this document
	__declspec(property(get = GetBookDesignerView))
		CBookDesignerView* BookDesignerView;

	// number of images in the document
	virtual UINT GetImages()
	{
		return m_nImages;
	}
	// number of images in the document
	void SetImages(UINT value)
	{
		m_nImages = value;
	}
	// number of images in the document
	__declspec(property(get = GetImages, put = SetImages))
		UINT Images;

	// optional working folder 
	inline CString GetWorkingFolder()
	{
		CBookDesignerApp* pApp = (CBookDesignerApp*)AfxGetApp();
		m_csWorkingFolder = pApp->WorkingFolder;
		return m_csWorkingFolder;
	}
	// optional working folder 
	__declspec(property(get = GetWorkingFolder))
		CString WorkingFolder;

	// ===============================================
	// Render Properties 
	// ===============================================

	// Output (Plot, Image, Map, ML)
	CString GetOutput()
	{
		return m_csOutput;
	}
	// Output (Plot, Image, Map, ML)
	void SetOutput(CString value)
	{
		m_csOutput = value;
	}
	// Output (Plot, Image, Map, ML)
	__declspec(property(get = GetOutput, put = SetOutput))
		CString Output;

	// include in the table of contents
	bool GetTOC()
	{
		return m_bTOC;
	}
	// include in the table of contents
	void SetTOC(bool value)
	{
		m_bTOC = value;
		if (Selection)
		{
			if (SingleSelection)
			{
				pair<int, int> pairStart = m_pairSelection.first;
				shared_ptr<CPageContent> pSel = 
					SelectedContent[pairStart];
				if (pSel != nullptr)
				{
					pSel->TOC = m_bTOC;
				}
			}
		}
	}
	// include in the table of contents
	__declspec(property(get = GetTOC, put = SetTOC))
		bool TOC;

	// the title of the one based page number (documents to not have 
	// a page zero, but arrays are zero based indexing). Page titles
	// are based on their content titles where the first content title
	// that is enabled for the table of contents is used. If the title 
	// for the page is blank, the search continues with the previous 
	// page or pages.
	CString GetPageTitle(int nPage)
	{
		int nPagesInTOC = (int)TableOfContentsPages;
		CString value;
		int nPages = (int)Pages;
		if (nPage > nPages)
		{
			nPage = nPages;
		}

		// zero based index 
		int nIndex = nPage - 1;

		// we are on the current page
		bool bCurrent = true;

		while (value.IsEmpty() && nIndex > nPagesInTOC)
		{
			shared_ptr<CPage> page = m_arrPages.get(nIndex);
			if (page == nullptr)
			{
				break;
			}
			CKeyedCollection<CString, CPageContent> Content = page->Content;
			for (auto& node : Content.Items)
			{
				bool bTOC = node.second->TOC;
				if (bTOC)
				{
					value = node.second->ContentTitle;
					if (bCurrent)
					{
						break;
					}
				}
			}

			// if not current, then we want the last content title
			// instead of the first one (closest to current page)
			bCurrent = false;
			nIndex--;
		}
		return value;
	}
	// the title of the one based page number (documents to not have 
	// a page zero, but arrays are zero based indexing). Page titles
	// are based on their content titles where the first content title
	// that is enabled for the table of contents is used. If the title 
	// for the page is blank, the search continues with the previous 
	// page or pages.
	__declspec(property(get = GetPageTitle))
		CString PageTitle[];

	// The title of the graph
	CString GetContentTitle()
	{
		return m_csContentTitle;
	}
	// The title of the graph
	void SetContentTitle(CString value)
	{
		if (value == m_csContentTitle)
		{
			return;
		}
		m_csContentTitle = value;
	}
	// The title of the graph
	__declspec(property(get = GetContentTitle, put = SetContentTitle))
		CString ContentTitle;

	// font size in points for drawing the title
	long GetTitleFontSizePoints()
	{
		return m_nTitleFontSizePoints;
	}

	// font size in points for drawing the title
	void SetTitleFontSizePoints(long value)
	{
		m_nTitleFontSizePoints = value;
	}

	// font size in points for drawing the title
	__declspec(property(get = GetTitleFontSizePoints, put = SetTitleFontSizePoints))
		long TitleFontSizePoints;

	// Layout (Full, Half, Quarter)
	CString GetLayout()
	{
		return m_csLayout;
	}
	// Layout (Full, Half, Quarter)
	void SetLayout(CString value)
	{
		m_csLayout = value;
	}
	// Layout (Full, Half, Quarter)
	__declspec(property(get = GetLayout, put = SetLayout))
		CString Layout;

	// Placement (append, insert, or replace)
	CString GetPlacement()
	{
		return m_csPlacement;
	}
	// Placement (append, insert, or replace)
	void SetPlacement(CString value)
	{
		m_csPlacement = value;
	}
	// Placement (append, insert, or replace)
	__declspec(property(get = GetPlacement, put = SetPlacement))
		CString Placement;

	// pathname of the image content
	CString GetImagePath()
	{
		return m_csImagePath;
	}
	// pathname of the image content
	void SetImagePath(CString value)
	{
		m_csImagePath = value;
	}
	// pathname of the image content
	__declspec(property(get = GetImagePath, put = SetImagePath))
		CString ImagePath;

	// pathname of the markdown content
	CString GetMdPath()
	{
		return m_csMdPath;
	}
	// pathname of the markdown content
	void SetMdPath(CString value)
	{
		m_csMdPath = value;
	}
	// pathname of the markdown content
	__declspec(property(get = GetMdPath, put = SetMdPath))
		CString MdPath;

// protected methods
protected:
	// clear the document data
	void Clear()
	{
		m_arrPages.clear();

		shared_ptr<CPage> pCover =
			shared_ptr<CPage>(new CPage(1, L"Full", this, CPage::pageCover));
		m_arrPages.append(pCover);

		shared_ptr<CPage> pTOC =
			shared_ptr<CPage>(new CPage(2, L"Full", this, CPage::pageTOC));
		m_arrPages.append(pTOC);

		Pages = (UINT)m_arrPages.Count;;
		Height = HeightOfPage * Pages;
	}

	void InitializeProperties();

	BOOL PromptForFileName(CString& strFilePath);

	void AdjustForTOC();

	// -------------------------------------------------------------
	// Formatting helpers
	// -------------------------------------------------------------
	CString FormatInt(int value)
	{
		CString cs;
		cs.Format(L"%d", value);
		return cs;
	}

	CString FormatDouble(double value)
	{
		CString cs;
		cs.Format(L"%.6f", value);
		return cs;
	}

	CString FormatColor(COLORREF rgb)
	{
		CString cs;
		cs.Format(L"%02x%02x%02x",
			GetRValue(rgb),
			GetGValue(rgb),
			GetBValue(rgb));
		return cs;
	}

	CString DashStyleToString(Gdiplus::DashStyle style)
	{
		switch (style)
		{
		case Gdiplus::DashStyleSolid:      return L"Solid";
		case Gdiplus::DashStyleDash:       return L"Dash";
		case Gdiplus::DashStyleDot:        return L"Dot";
		case Gdiplus::DashStyleDashDot:    return L"DashDot";
		case Gdiplus::DashStyleDashDotDot: return L"DashDotDot";
		default:                           return L"Solid";
		}
	}

	Gdiplus::DashStyle StringToDashStyle(const CString& s)
	{
		if (s == L"Solid") return Gdiplus::DashStyleSolid;
		if (s == L"Dash") return Gdiplus::DashStyleDash;
		if (s == L"Dot") return Gdiplus::DashStyleDot;
		if (s == L"DashDot") return Gdiplus::DashStyleDashDot;
		if (s == L"DashDotDot") return Gdiplus::DashStyleDashDotDot;
		return Gdiplus::DashStyleSolid;
	}

	CString FormatPageKey(UINT page)
	{
		CString cs;
		cs.Format(L"Page_%u", page);
		return cs;
	}

	void ExecuteImage();

	void WriteHeaderElement(IXmlWriter* pWriter, LPCWSTR name, const CString& value)
	{
		pWriter->WriteStartElement(nullptr, name, nullptr);
		pWriter->WriteAttributeString(nullptr, L"value", nullptr, value);
		pWriter->WriteAttributeString(nullptr, L"type", nullptr, L"string");
		pWriter->WriteEndElement();
	}

	void WriteHeaderElement(IXmlWriter* pWriter, LPCWSTR name, int value)
	{
		CString cs; cs.Format(L"%d", value);
		pWriter->WriteStartElement(nullptr, name, nullptr);
		pWriter->WriteAttributeString(nullptr, L"value", nullptr, cs);
		pWriter->WriteAttributeString(nullptr, L"type", nullptr, L"int");
		pWriter->WriteEndElement();
	}

	void WriteHeaderElement(IXmlWriter* pWriter, LPCWSTR name, double value)
	{
		CString cs; cs.Format(L"%f", value);
		pWriter->WriteStartElement(nullptr, name, nullptr);
		pWriter->WriteAttributeString(nullptr, L"value", nullptr, cs);
		pWriter->WriteAttributeString(nullptr, L"type", nullptr, L"double");
		pWriter->WriteEndElement();
	}

	BOOL WriteXml(CComPtr<IStream> pStream);
	BOOL SaveBD(const CString& csPath);
	BOOL SaveBDx(CString& csPath);

	BOOL ReadXml(CComPtr<IStream> pStream);
	BOOL LoadBD(const CString& csPath);
	BOOL LoadBDx(const CString& csPath);

	// plots are shifted toward the end of the document on position
	// starting at the selection
	void ShiftPlotsDown();

// public methods
public:
	// clear the collection of markdown image references
	void ClearMarkdownImages()
	{
		m_keyMarkdownImages.clear();
	}

	// initialize the document
	void InitDocument()
	{
		Clear();
	}

	// correct for working folder
	inline CString CorrectForWorkingFolder(CString csInput)
	{
		CString value;
		if (csInput.Left(1) == L".")
		{
			csInput.TrimLeft(L".");
			CString csWork = WorkingFolder;
			value.Format(L"%s%s", csWork, csInput);
		}
		else
		{
			value = csInput;
		}
		return value;
	}

#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

// protected overrides
protected:

// public overrides
public:
	virtual BOOL OnNewDocument();
	virtual BOOL SaveModified();
	virtual BOOL OnSaveDocument(CString& csPath);
	// Save the document data to a file
	// lpszPathName = path name where to save document file
	// if lpszPathName is NULL then the user will be prompted (SaveAs)
	// note: lpszPathName can be different than 'm_strPathName'
	// if 'bReplace' is TRUE will change file name if successful (SaveAs)
	// if 'bReplace' is FALSE will not change path name (SaveCopyAs)
	virtual BOOL DoSave(CString& csPath, BOOL bReplace = TRUE);
	virtual BOOL OnOpenDocument(LPCTSTR lpszPathName);
	virtual void OnCloseDocument();

// public constructor/destructor
public:
	CBookDesignerDoc();
	virtual ~CBookDesignerDoc();

// Generated message map functions
protected:
	DECLARE_MESSAGE_MAP()
	afx_msg void OnFileSave();
	afx_msg void OnFileSaveAs();

public:
	afx_msg void OnExecuteQuery();
	afx_msg void OnUpdateExecuteQuery(CCmdUI* pCmdUI);
	afx_msg void OnEditDelete();
	afx_msg void OnUpdateEditDelete(CCmdUI* pCmdUI);
}; // CBookDesignerDoc

/////////////////////////////////////////////////////////////////////////////
