/////////////////////////////////////////////////////////////////////////////
// Copyright (c) 2025 by W. T. Block, All Rights Reserved
/////////////////////////////////////////////////////////////////////////////
#include "pch.h"
#include "Page.h"
#include "PageImage.h"
#include "PageMD.h"
#include "BookDesignerDoc.h"
#include "BookDesignerView.h"

/////////////////////////////////////////////////////////////////////////////
CPage::CPage
(
	UINT nPage, CString csLayout, 
	CBookDesignerDoc* pDoc, 
	CPage::PAGE_TYPE eType
)
{
	Page = nPage;
	Layout = csLayout;
	PageType = eType;

	m_pDoc = pDoc;

	HeightOfPage = pDoc->HeightOfPage;
	WidthOfPage = pDoc->WidthOfPage;
	Map = pDoc->Map;
	TopMargin = pDoc->TopMargin;
	BottomMargin = pDoc->BottomMargin;
	InsideMargin = pDoc->InsideMargin;
	OutsideMargin = pDoc->OutsideMargin;
	Gutter = pDoc->Gutter;

	Rect = MarginRectangle;
	MarginOffset = CPoint(0, 0);
}

/////////////////////////////////////////////////////////////////////////////
// add an image to the page
bool CPage::AddImagePath(CString csPath)
{
	CString csImage = m_pDoc->ContentTitle;
	bool value = false;
	if (PageIsFull)
	{
		return value;
	}

	shared_ptr<CPageImage> pImage = make_shared<CPageImage>(m_pDoc);
	pImage->ContentTitle = csImage;
	pImage->ContentPath = csPath;

	// replaces an image if it exists
	value = m_arrContent.add(csImage, pImage, true);

	return value;
} // AddImagePath

/////////////////////////////////////////////////////////////////////////////
// add a markdwon to the page
bool CPage::AddMdPath(CString csPath)
{
	CString csTitle = m_pDoc->ContentTitle;
	bool value = false;
	if (PageIsFull)
	{
		return value;
	}

	shared_ptr<CPageMD> pMD = make_shared<CPageMD>(m_pDoc);
	pMD->ContentTitle = csTitle;
	pMD->ContentPath = csPath;
	pMD->TOC = m_pDoc->TOC;

	// replaces a markdown if it exists
	value = m_arrContent.add(csTitle, pMD, true);

	return value;
} // AddMdPath

/////////////////////////////////////////////////////////////////////////////
// after getting a new page number, rectangles
// may need adjusting
vector<CRect> CPage::GetRectangles()
{
	vector<CRect> value;

	Rect = MarginRectangle;
	CRect rect = Rect;
	int nHeight = rect.Height();
	int nWidth = rect.Width();
	CString csLayout = Layout;

	int nRect = 0;
	for (auto& node : m_arrContent.Items)
	{
		// initialize the image rectangle to the margin rectangle which 
		// also applies to full page layout
		CRect rectPlot = rect;

		// based on the position in the collection and the layout
		// of the page, calculate the image rectangle's size
		if (csLayout == L"Half")
		{
			if (nRect == 0)
			{
				rectPlot.bottom = rectPlot.top + nHeight / 2;
			}
			else
			{
				rectPlot.top = rectPlot.bottom - nHeight / 2;
			}
		}
		else if (csLayout == L"Quarter")
		{
			switch (nRect)
			{
			case 0: // upper left quadrant
				rectPlot.right = rectPlot.left + nWidth / 2;
				rectPlot.bottom = rectPlot.top + nHeight / 2;
				break;
			case 1: // upper right quadrant
				rectPlot.left = rectPlot.right - nWidth / 2;
				rectPlot.bottom = rectPlot.top + nHeight / 2;
				break;
			case 2: // lower left quadrant
				rectPlot.right = rectPlot.left + nWidth / 2;
				rectPlot.top = rectPlot.bottom - nHeight / 2;
				break;
			case 3: // lower right quadrant
				rectPlot.left = rectPlot.right - nWidth / 2;
				rectPlot.top = rectPlot.bottom - nHeight / 2;
				break;
			}
		}

		// store the plot rectangle in the output vector
		value.push_back(rectPlot);

		// update the position in the collection
		nRect++;
	}

	return value;

} // ComputeRectangles

/////////////////////////////////////////////////////////////////////////////
// CPage::WriteXml
/////////////////////////////////////////////////////////////////////////////
void CPage::WriteXml
(	
	IXmlWriter* pWriter
)
{
	HRESULT hr = S_OK;

	// <Page>
	hr = pWriter->WriteStartElement(nullptr, L"Page", nullptr);
	if (FAILED(hr))
		return;

	// Type="Content" / "Cover" / "TOC"
	CString csType;
	switch (PageType)
	{
	case CPage::pageCover:   csType = L"Cover";     break;
	case CPage::pageTOC:     csType = L"TOC";       break;
	case CPage::pageContent: csType = L"Content";   break;
	default: csType = L"Unknown"; break;
	}

	// Number="1"
	CString csNumber;
	csNumber.Format(L"%u", Page);

	hr = pWriter->WriteAttributeString(nullptr, L"Number", nullptr, csNumber);
	if (FAILED(hr))
		return;

	// page type
	hr = pWriter->WriteAttributeString(nullptr, L"Type", nullptr, csType);
	if (FAILED(hr))
		return;

	// layout
	pWriter->WriteAttributeString(nullptr, L"Layout", nullptr, Layout);

	/////////////////////////////////////////////////////////////////////////////
	// Write content items
	/////////////////////////////////////////////////////////////////////////////
	int nItem = 1;
	for (auto& Content : m_arrContent.Items)
	{
		CString csTitle = Content.first;
		shared_ptr<CPageContent> pContent = Content.second;
		if (pContent != nullptr)
		{
			pContent->WriteXml(pWriter, Page, nItem++);
		}
	}

	// </Page>
	hr = pWriter->WriteEndElement();

} // WriteXml

/////////////////////////////////////////////////////////////////////////////
// CPage::ReadXml
/////////////////////////////////////////////////////////////////////////////
void CPage::ReadXml(IXmlReader* pReader)
{
	HRESULT hr = S_OK;
	const WCHAR* pwszLocalName = nullptr;
	std::shared_ptr<CPageContent> pContent;

	// We expect <Page ...>
	hr = pReader->GetLocalName(&pwszLocalName, nullptr);
	if (FAILED(hr) || pwszLocalName == nullptr)
		return;

	if (wcscmp(pwszLocalName, L"Page") != 0)
		return;

	// Read attributes: Type, Number
	UINT cAttributes = 0;
	hr = pReader->GetAttributeCount(&cAttributes);
	if (FAILED(hr))
		return;

	hr = pReader->MoveToFirstAttribute();
	if (FAILED(hr))
		return;

	for (UINT i = 0; i < cAttributes; i++)
	{
		const WCHAR* pwszAttrName = nullptr;
		const WCHAR* pwszAttrValue = nullptr;

		hr = pReader->GetLocalName(&pwszAttrName, nullptr);
		if (FAILED(hr))
			return;

		hr = pReader->GetValue(&pwszAttrValue, nullptr);
		if (FAILED(hr))
			return;

		if (wcscmp(pwszAttrName, L"Type") == 0)
		{
			if (wcscmp(pwszAttrValue, L"Cover") == 0)
				PageType = pageCover;

			else if (wcscmp(pwszAttrValue, L"TOC") == 0)
				PageType = pageTOC;

			else
				PageType = pageContent; // safe fallback
		}
		else if (wcscmp(pwszAttrName, L"Number") == 0)
		{
			Page = _wtoi(pwszAttrValue);
		}

		hr = pReader->MoveToNextAttribute();
		if (hr == S_FALSE)
			break;
		if (FAILED(hr))
			return;
	}

	// Move back to element
	hr = pReader->MoveToElement();
	if (FAILED(hr))
		return;

	/////////////////////////////////////////////////////////////////////////////
	// Read content items
	/////////////////////////////////////////////////////////////////////////////
	XmlNodeType nodeType = XmlNodeType_None;

	while (true)
	{
		hr = pReader->Read(&nodeType);
		if (FAILED(hr))
			return;

		if (nodeType == XmlNodeType_EndElement)
		{
			const WCHAR* pwszLocalName = nullptr;
			hr = pReader->GetLocalName(&pwszLocalName, nullptr);
			if (FAILED(hr) || pwszLocalName == nullptr)
				return;

			if (wcscmp(pwszLocalName, L"Page") == 0)
				break; // finished reading this page
		}

		if (nodeType != XmlNodeType_Element)
			continue;

		const WCHAR* pwszLocalName = nullptr;
		hr = pReader->GetLocalName(&pwszLocalName, nullptr);
		if (FAILED(hr) || pwszLocalName == nullptr)
			return;

		std::shared_ptr<CPageContent> pContent;

		if (wcscmp(pwszLocalName, L"Picture") == 0)
		{
			// Correct constructor
			pContent = std::make_shared<CPageImage>(m_pDoc);

			// Read picker + appearance + SQL
			pContent->ReadXml(pReader);

			// Add to new content system
			CString csTitle = pContent->ContentTitle;
			m_arrContent.add(csTitle, pContent, true);

			continue;
		}
		else if (wcscmp(pwszLocalName, L"Markdown") == 0)
		{
			pContent = std::make_shared<CPageMD>(m_pDoc);
		}
		else
		{
			// Unknown element — skip it safely
			continue;
		}

		if (pContent != nullptr)
		{
			int nPage = Page;
			int nItem = m_arrContent.Count + 1;
			pContent->ReadXml(pReader, nPage, nItem);
			CString csTitle = pContent->ContentTitle;
			m_arrContent.add(csTitle, pContent, true);
		}
	}

} // ReadXML

/////////////////////////////////////////////////////////////////////////////
