/////////////////////////////////////////////////////////////////////////////
// Copyright (c) 2026 by W. T. Block, All Rights Reserved
/////////////////////////////////////////////////////////////////////////////
#include "pch.h"
#include "PageMD.h"
#include "BookDesignerDoc.h"
#include "MarkdownBitmapRenderer.h"
#include "MarkdownParser.h"

/////////////////////////////////////////////////////////////////////////////
CPageMD::CPageMD(CBookDesignerDoc* pDoc)
{
	ContentType = ContentMD;
	m_pDoc = pDoc;
} // CPageImage

/////////////////////////////////////////////////////////////////////////////
// CPageMD::WriteXml  (Unified BD + BDx)
// Writes <Markdown> with Text + TextPath.
// If ZipWriter->IsOpen == true → writes PNG + MD file to ZIP.
/////////////////////////////////////////////////////////////////////////////
void CPageMD::WriteXml(IXmlWriter* pWriter, int nPage, int nItem)
{
	HRESULT hr = S_OK;

	// <Markdown>
	hr = pWriter->WriteStartElement(nullptr, L"Markdown", nullptr);
	if (FAILED(hr)) return;

	// -------------------------------------------------------------
	// <Text>  (always written)
	// -------------------------------------------------------------
	hr = pWriter->WriteStartElement(nullptr, L"Text", nullptr);
	if (FAILED(hr)) return;

	hr = pWriter->WriteString(Markdown);
	if (FAILED(hr)) return;

	hr = pWriter->WriteEndElement(); // </Text>
	if (FAILED(hr)) return;

	// -------------------------------------------------------------
	// <TextPath>  (always written — needed for BDx → BD Save As)
	// -------------------------------------------------------------
	if (!ContentPath.IsEmpty())
	{
		hr = pWriter->WriteStartElement(nullptr, L"TextPath", nullptr);
		if (FAILED(hr)) return;

		hr = pWriter->WriteString(ContentPath);
		if (FAILED(hr)) return;

		hr = pWriter->WriteEndElement(); // </TextPath>
		if (FAILED(hr)) return;
	}

	// -------------------------------------------------------------
	// Always write TOC (BDx + BD)
	// -------------------------------------------------------------
	hr = pWriter->WriteStartElement(nullptr, L"TOC", nullptr);
	if (FAILED(hr)) return;

	hr = pWriter->WriteString(TOC ? L"true" : L"false");
	if (FAILED(hr)) return;

	hr = pWriter->WriteEndElement(); // </TOC>

	// -------------------------------------------------------------
	// Always write title (BDx + BD)
	// -------------------------------------------------------------
	hr = pWriter->WriteStartElement(nullptr, L"Title", nullptr);
	if (FAILED(hr)) return;

	hr = pWriter->WriteString(ContentTitle);
	if (FAILED(hr)) return;

	hr = pWriter->WriteEndElement(); // </Title>

	// -------------------------------------------------------------
	//// BD-only behavior: write PNG + MD file to ZIP
	// -------------------------------------------------------------
	auto pZip = m_pDoc->ZipWriter;
	if (pZip && pZip->IsOpen)
	{
		vector<CString> arrImages = ImageReferences;
		for (auto& path : arrImages)
		{
			if (::PathFileExists(path))
			{
				shared_ptr<CImagePlus> pIP = make_shared<CImagePlus>(CImagePlus());
				if (pIP->Open(path))
				{
					m_pDoc->MarkdownImage[path] = pIP;
				}
			}
		}

		CString csTextFilename;
		csTextFilename.Format
		(
			L"Markdown/Page_%04u_Markdown_%02u.md",
			nPage,
			nItem
		);

		// <MdPath>
		hr = pWriter->WriteStartElement(nullptr, L"MdPath", nullptr);
		if (FAILED(hr)) return;
		hr = pWriter->WriteString(csTextFilename);
		if (FAILED(hr)) return;
		hr = pWriter->WriteEndElement();

		// -------------------------------------------------------------
		// Write .md text file to ZIP (UTF‑8)
		// -------------------------------------------------------------
		{
			std::string utf8 = CHelper::Utf16ToUtf8(Markdown);
			pZip->AddFile
			(
				csTextFilename,
				reinterpret_cast<const BYTE*>(utf8.data()),
				utf8.size()
			);
		}
	}

	// </Markdown>
	hr = pWriter->WriteEndElement();
} // WriteXml

/////////////////////////////////////////////////////////////////////////////
// CPageMD::ReadXml
/////////////////////////////////////////////////////////////////////////////
void CPageMD::ReadXml(IXmlReader* pReader, int nPage/* = 0*/, int nItem/* = 0*/)
{
	HRESULT hr = S_OK;
	XmlNodeType nodeType = XmlNodeType_None;

	CString csText;        // raw markdown text
	CString csTextPath;    // external or BD internal .md path
	CString csImagePath;   // BD internal .png path
	CString csTitle;       // title of the page section
	CString csTOC;         // include in table of contents boolean

	while (pReader->Read(&nodeType) == S_OK)
	{
		// End of <Markdown>
		if (nodeType == XmlNodeType_EndElement)
		{
			const WCHAR* name = nullptr;
			pReader->GetLocalName(&name, nullptr);
			if (name && wcscmp(name, L"Markdown") == 0)
				break;

			continue;
		}

		if (nodeType != XmlNodeType_Element)
			continue;

		const WCHAR* name = nullptr;
		pReader->GetLocalName(&name, nullptr);
		if (!name)
			continue;

		// ---------------------------------------------------------
		// <Text>raw markdown</Text>
		// ---------------------------------------------------------
		if (wcscmp(name, L"Text") == 0)
		{
			XmlNodeType ntText;
			hr = pReader->Read(&ntText);

			if (SUCCEEDED(hr) && ntText == XmlNodeType_Text)
			{
				const WCHAR* pwszText = nullptr;
				pReader->GetValue(&pwszText, nullptr);

				if (pwszText)
					csText = pwszText;
			}

			continue;
		}

		// ---------------------------------------------------------
		// <TextPath>external or BD internal .md path</TextPath>
		// ---------------------------------------------------------
		if (wcscmp(name, L"TextPath") == 0)
		{
			XmlNodeType ntText;
			hr = pReader->Read(&ntText);

			if (SUCCEEDED(hr) && ntText == XmlNodeType_Text)
			{
				const WCHAR* pwszText = nullptr;
				pReader->GetValue(&pwszText, nullptr);

				if (pwszText)
					csTextPath = pwszText;
			}

			continue;
		}

		// ---------------------------------------------------------
		// <Title>text</Title>
		// ---------------------------------------------------------
		if (wcscmp(name, L"Title") == 0)
		{
			XmlNodeType ntText;
			hr = pReader->Read(&ntText);

			if (SUCCEEDED(hr) && ntText == XmlNodeType_Text)
			{
				const WCHAR* pwszText = nullptr;
				pReader->GetValue(&pwszText, nullptr);

				if (pwszText)
					csTitle = pwszText;
			}

			continue;
		}

		// ---------------------------------------------------------
		// <TOC>text</TOC>
		// ---------------------------------------------------------
		if (wcscmp(name, L"TOC") == 0)
		{
			XmlNodeType ntText;
			hr = pReader->Read(&ntText);

			if (SUCCEEDED(hr) && ntText == XmlNodeType_Text)
			{
				const WCHAR* pwszText = nullptr;
				pReader->GetValue(&pwszText, nullptr);

				if (pwszText)
				{
					csTOC = pwszText;
				}
			}

			continue;
		}
	}

	// ---------------------------------------------------------
	// Store title, text, path, TOC
	// ---------------------------------------------------------
	ContentTitle = csTitle;
	Markdown = csText;
	ContentPath = csTextPath;
	TOC = csTOC == L"true";

	// ---------------------------------------------------------
	// Load Markdown text from BD ZIP if present
	// ---------------------------------------------------------
	if (!csTextPath.IsEmpty() && m_pDoc && m_pDoc->ZipReader)
	{
		auto pZip = m_pDoc->ZipReader;

		if (pZip->IsOpen)
		{
			CString csTextFilename;
			csTextFilename.Format
			(
				L"Markdown/Page_%04u_Markdown_%02u.md",
				nPage,
				nItem
			);

			std::vector<uint8_t> bytes;
			if (pZip->ExtractFile(csTextFilename, bytes))
			{
				// Convert UTF‑8 → UTF‑16 using your helper
				std::string utf8(bytes.begin(), bytes.end());
				CString csUtf16 = CHelper::Utf8ToUtf16(utf8.data(), utf8.size());

				Markdown = csUtf16;
				vector<CString> arrImages = ImageReferences;
				for (auto& path : arrImages)
				{
					// zip path does not user relative notation
					CString csZip = path;
					csZip.TrimLeft(L".\\");

					std::vector<uint8_t> bytes;

					if (pZip->ExtractFile(csZip, bytes))
					{
						IStream* pStream = SHCreateMemStream(bytes.data(),
							(UINT)bytes.size());
						if (pStream)
						{
							shared_ptr<CImagePlus> pIP = make_shared<CImagePlus>(CImagePlus());
							if (pIP->Open(pStream))
							{
								m_pDoc->MarkdownImage[path] = pIP;
							}
						}
					}
				}
			}
		}
	}
	else
	{
		// ---------------------------------------------------------
		// Load Markdown text from external filesystem (BDx)
		// ---------------------------------------------------------
		if (!csTextPath.IsEmpty())
		{
			if (::PathFileExists(csTextPath))
			{
				vector<CString> lines = CHelper::ReadTextAuto(csTextPath);

				CString csTextFile;
				for (const CString& line : lines)
				{
					csTextFile += line;
					csTextFile += L"\r\n";
				}

				Markdown = csTextFile;
			}
		}
	}

	// ---------------------------------------------------------
	// Load rendered PNG from BD ZIP if present
	// ---------------------------------------------------------
	if (!csImagePath.IsEmpty() && m_pDoc && m_pDoc->ZipReader)
	{
		auto pZip = m_pDoc->ZipReader;

		if (pZip->IsOpen)
		{
			std::vector<uint8_t> bytes;

			if (pZip->ExtractFile(csImagePath, bytes))
			{
				IStream* pStream = SHCreateMemStream(bytes.data(),
					(UINT)bytes.size());
				if (pStream)
				{
					Gdiplus::Image* pImg = Gdiplus::Image::FromStream(pStream);
					pStream->Release();

					if (pImg)
					{
						ImageContent = shared_ptr<Gdiplus::Image>(pImg);
						return;
					}
				}
			}
		}
	}

	// ---------------------------------------------------------
	// If BD image not present, Markdown will render lazily on demand
	//
	// (ImageContent stays null; GetImageContent() will render)
	// ---------------------------------------------------------

} // ReadXml

/////////////////////////////////////////////////////////////////////////////
// image of the content
shared_ptr<Gdiplus::Image> CPageMD::GetImageContent()
{
	shared_ptr<Gdiplus::Image> value = m_pImageContent;

	// already rendered → return cached image
	if (value != nullptr)
	{
		return value;
	}

	// ---------------------------------------------------------
	// Load markdown text if not already loaded
	// ---------------------------------------------------------
	if (Markdown.IsEmpty())
	{
		CString csPath = ContentPath;

		if (::PathFileExists(csPath))
		{
			vector<CString> lines = CHelper::ReadTextAuto(csPath);

			CString csText;
			for (const CString& line : lines)
			{
				csText += line;
				csText += L"\r\n";
			}

			Markdown = csText;
		}
	}

	// still empty → nothing to render
	if (Markdown.IsEmpty())
	{
		return nullptr;
	}

	// ---------------------------------------------------------
	// Render markdown into a bitmap
	// ---------------------------------------------------------
	shared_ptr<CMarkdownBitmapRenderer> pRenderer =
		make_shared<CMarkdownBitmapRenderer>();

	CString csLayout = PageLayout;

	Gdiplus::RectF rcMargin = m_pDoc->RealMargin;
	if (csLayout == L"Quarter")
	{
		rcMargin.Width /= 2;
		rcMargin.Height /= 2;
	}
	else if (csLayout == L"Half")
	{
		rcMargin.Height /= 2;
	}

	rcMargin.Y -= m_pDoc->TopOfPage;
	rcMargin.Y -= m_pDoc->TopMargin;
	rcMargin.X -= m_pDoc->LeftMargin;

	pRenderer->MarginInches = rcMargin;
	pRenderer->XInches = rcMargin.X;
	pRenderer->YInches = rcMargin.Y;
	pRenderer->X = pRenderer->ToPixelsX(pRenderer->XInches);
	pRenderer->Y = pRenderer->ToPixelsY(pRenderer->YInches);

	// convert inches → pixels using renderer.Dpi
	int nWidth = (int)(rcMargin.Width * pRenderer->Dpi);
	int nHeight = (int)(rcMargin.Height * pRenderer->Dpi);

	if (!pRenderer->CreateBitmap(nWidth, nHeight))
	{
		return nullptr;
	}

	CMarkdownParser parser;
	parser.Renderer = pRenderer;
	parser.Markdown = Markdown;

	parser.Parse();

	// ---------------------------------------------------------
	// Wrap bitmap in CImagePlus
	// ---------------------------------------------------------
	shared_ptr<CImagePlus> pImagePlus = pRenderer->Finalize();
	if (!pImagePlus)
	{
		return nullptr;
	}

	// ---------------------------------------------------------
	// Cache and return
	// ---------------------------------------------------------
	ImageContent = pImagePlus->ImagePlus;

	return ImageContent;
} // GetImageContent

/////////////////////////////////////////////////////////////////////////////
