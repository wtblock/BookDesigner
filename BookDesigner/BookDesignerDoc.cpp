/////////////////////////////////////////////////////////////////////////////
// Copyright © 2026, by W. T. Block, all rights reserved
/////////////////////////////////////////////////////////////////////////////
#include "pch.h"
#include "BookDesigner.h"
#include "BookDesignerDoc.h"
#include "BookDesignerView.h"
#include "ClimateStation.h"
#include "ImagePlus.h"
#include "ThumbnailDialog.h"
#include "MainFrm.h"
#include <propkey.h>
#include <set>
#include "PageImage.h"

/////////////////////////////////////////////////////////////////////////////
#pragma comment(lib, "xmllite.lib")

/////////////////////////////////////////////////////////////////////////////
#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
IMPLEMENT_DYNCREATE(CBookDesignerDoc, CBaseDoc)

/////////////////////////////////////////////////////////////////////////////
BEGIN_MESSAGE_MAP(CBookDesignerDoc, CBaseDoc)
	ON_COMMAND(ID_FILE_SAVE, &CBookDesignerDoc::OnFileSave)
	ON_COMMAND(ID_FILE_SAVE_AS, &CBookDesignerDoc::OnFileSaveAs)
	ON_COMMAND(ID_EXECUTE_QUERY, &CBookDesignerDoc::OnExecuteQuery)
	ON_UPDATE_COMMAND_UI(ID_EXECUTE_QUERY, &CBookDesignerDoc::OnUpdateExecuteQuery)
	ON_COMMAND(ID_EDIT_DELETE, &CBookDesignerDoc::OnEditDelete)
	ON_UPDATE_COMMAND_UI(ID_EDIT_DELETE, &CBookDesignerDoc::OnUpdateEditDelete)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
CBookDesignerDoc::CBookDesignerDoc()
{
	InitializeProperties();

} // CBookDesignerDoc

/////////////////////////////////////////////////////////////////////////////
CBookDesignerDoc::~CBookDesignerDoc()
{
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerDoc::InitializeProperties()
{
	Map = 1000;
	TopMargin = 0.5;
	BottomMargin = 0.5;
	InsideMargin = 0.6;
	OutsideMargin = 0.4;
	Gutter = 0.2;

	HeightOfPage = 11.0;
	WidthOfPage = 8.5;

	Pages = 2;
	Page = 1;
	Images = 0;
	ExportFolder = L".\\Books\\";
	ExportDPI = 400;
	ExportQuality = 50;

	Title = L"Book Designer";
	ISBN = L"ISBN: ";

	CBookDesignerApp* pApp = (CBookDesignerApp*)AfxGetApp();
	if (pApp)
	{
		CString csSubtitle = Subtitle;
		CString csPublisher = Publisher;
		CString csCopyright = Copyright;
		CString csDescription = Description;
		if (csSubtitle.IsEmpty())
		{
			Subtitle = L"Subtitle of the book goes here.";
		}
		if (csPublisher.IsEmpty())
		{
			Publisher = pApp->Publisher;
		}
		if (csCopyright.IsEmpty())
		{
			Copyright = pApp->Copyright;
		}
		if (csDescription.IsEmpty())
		{
			Description = L"Description of the book goes here.";
		}
	}

	Output = L"Image";
	TOC = false;
	ContentTitle = L"Title";
	Layout = L"Full";
	Placement = L"Append";
	// -------------------------------------------------------------
	// Text sizes (points)
	// -------------------------------------------------------------
	TitleFontSizePoints = 14.0; // prominent title

	Clear();

} // InitializeProperties

/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerDoc::WriteXml(CComPtr<IStream> pStream)
{
	BOOL value = FALSE;

	// Create XML writer
	CComPtr<IXmlWriter> pWriter;
	HRESULT hr = CreateXmlWriter
	(
		__uuidof(IXmlWriter), (void**)&pWriter, nullptr
	);

	if (FAILED(hr)) return FALSE;

	hr = pWriter->SetOutput(pStream);
	if (FAILED(hr)) return FALSE;

	pWriter->SetProperty(XmlWriterProperty_Indent, TRUE);
	pWriter->WriteStartDocument(XmlStandalone_Omit);

	// <BookDesigner>
	pWriter->WriteStartElement(nullptr, L"BookDesigner", nullptr);

	pWriter->WriteStartElement(nullptr, L"Document", nullptr);

	WriteHeaderElement(pWriter, L"PageCount", (int)Pages);
	WriteHeaderElement(pWriter, L"Title", Title);
	WriteHeaderElement(pWriter, L"Subtitle", Subtitle);
	WriteHeaderElement(pWriter, L"Publisher", Publisher);
	WriteHeaderElement(pWriter, L"ISBN", ISBN);
	WriteHeaderElement(pWriter, L"Copyright", Copyright);
	WriteHeaderElement(pWriter, L"Description", Description);
	WriteHeaderElement(pWriter, L"ExportFolder", ExportFolder);
	WriteHeaderElement(pWriter, L"ExportPages", ExportPages);
	WriteHeaderElement(pWriter, L"ExportDPI", (int)ExportDPI);
	WriteHeaderElement(pWriter, L"ExportQuality", (int)ExportQuality);
	WriteHeaderElement(pWriter, L"WidthOfPage", WidthOfPage);
	WriteHeaderElement(pWriter, L"HeightOfPage", HeightOfPage);
	WriteHeaderElement(pWriter, L"LogicalDPI", (int)Map);
	WriteHeaderElement(pWriter, L"TopMargin", TopMargin);
	WriteHeaderElement(pWriter, L"BottomMargin", BottomMargin);
	WriteHeaderElement(pWriter, L"InsideMargin", InsideMargin);
	WriteHeaderElement(pWriter, L"OutsideMargin", OutsideMargin);
	WriteHeaderElement(pWriter, L"Gutter", Gutter);

	pWriter->WriteEndElement(); // </Document>

	pWriter->WriteStartElement(nullptr, L"PageEx", nullptr);

	// launch the progress dialog
	CThumbnailDialog dlg;

	// prepare the progress dialog
	theApp.OnIdle(0);
	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();

	int nPages = Pages;
	int nPage = 0;
	bool bAbort = false;
	dlg.Parent = pFrame;
	dlg.CreateDlg();
	dlg.ShowWindow(SW_SHOW);
	CString csDialogTitle;
	csDialogTitle.Format(L"Writing %d pages", nPages);

	dlg.SetWindowText(csDialogTitle);
	dlg.Objects = L"Pages";

	dlg.TotalImages = (int)nPages;

	for (auto& pPage : m_arrPages.Items)
	{
		nPage = pPage->Page;
		pPage->WriteXml(pWriter);

		// let the user cancel out
		if (dlg.Cancel)
		{
			bAbort = true;
			break;
		}

		// update the progress dialog's status
		dlg.CurrentImage = nPage;

		// wait one millisecond while letting normal 
		// window messaging run
		pFrame->Wait(1);
	}

	// close the progress dialog
	if (dlg.m_hWnd != nullptr)
	{
		// done with the progress dialog
		dlg.DestroyWindow();
	}

	pWriter->WriteEndElement(); // </PageEx>
	pWriter->WriteEndElement(); // </BookDesigner>
	pWriter->WriteEndDocument();

	value = TRUE;
	return value;
} // WriteXml

/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerDoc::SaveBDx(CString& csPath)
{
	BOOL value = FALSE;

	// -------------------------------------------------------------
	// 1. Create the output stream
	// -------------------------------------------------------------
	CComPtr<IStream> pStream;
	HRESULT hr = SHCreateStreamOnFileEx
	(
		csPath,
		STGM_CREATE | STGM_WRITE | STGM_SHARE_EXCLUSIVE,
		FILE_ATTRIBUTE_NORMAL,
		TRUE,      // fCreate
		nullptr,
		&pStream
	);

	if (FAILED(hr))
	{
		AfxMessageBox(L"Failed to create BDx file stream.");
		return FALSE;
	}

	value = WriteXml(pStream);

	// SHCreateStreamOnFileEx flushes on release
	return value;
} // SaveBDx

/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerDoc::SaveBD(const CString& csPath)
{
	BOOL value = FALSE;

	// clear the collection of markdown image references
	ClearMarkdownImages();

	// -------------------------------------------------------------
	// Make sure we are not holding the zip file open
	// -------------------------------------------------------------
	shared_ptr<CZipReader> pZipReader = ZipReader;
	if (pZipReader && pZipReader->IsOpen)
	{
		pZipReader->Close();
	}

	// -------------------------------------------------------------
	// Create BD ZIP file using CZipWriter
	// -------------------------------------------------------------
	shared_ptr<CZipWriter> pZip = ZipWriter;
	if (!pZip->Create(csPath))
	{
		AfxMessageBox(L"Failed to create BD file.");
		return value;
	}

	// -------------------------------------------------------------
	// Create the output stream
	// -------------------------------------------------------------
	IStream* pStream = nullptr;
	HRESULT hr = CreateStreamOnHGlobal(NULL, TRUE, &pStream);

	if (FAILED(hr))
	{
		AfxMessageBox(L"Failed to create BD file stream.");
		return value;
	}

	value = WriteXml(pStream);

	if (value)
	{
		// -------------------------------------------------------------
		// Extract XML bytes from the memory stream
		// -------------------------------------------------------------
		STATSTG stat;
		pStream->Stat(&stat, STATFLAG_NONAME);

		ULONG xmlSize = (ULONG)stat.cbSize.QuadPart;
		std::vector<BYTE> xmlBytes(xmlSize);

		LARGE_INTEGER liZero = {};
		pStream->Seek(liZero, STREAM_SEEK_SET, NULL);

		ULONG bytesRead = 0;
		pStream->Read(xmlBytes.data(), xmlSize, &bytesRead);

		// -------------------------------------------------------------
		// Add XML file to ZIP
		// -------------------------------------------------------------
		pZip->AddFile(L"BookDesigner.xml", xmlBytes.data(), xmlBytes.size());

		// images referenced in markdown files
		for (auto& image : m_keyMarkdownImages.Items)
		{
			CString csPath = image.first;
			csPath.TrimLeft(L".\\");
			shared_ptr<CImagePlus> pImage = image.second;

			std::vector<BYTE> pngBytes;
			bool bOK = CHelper::EncodeBitmapToMemory
			(
				pImage->BitmapPlus.get(),
				L"image/png",
				pngBytes
			);

			if (bOK)
			{
				pZip->AddFile(csPath, pngBytes.data(), pngBytes.size());
			}
		}
	}

	// Cleanup
	pZip->Close();
	pStream->Release();

	return value;
} // SaveBD

/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerDoc::OnSaveDocument(CString& csPath)
{
	BOOL value = FALSE;

	CString csExt = CHelper::GetExtension(csPath);
	csExt.MakeLower();

	if (csExt == L".bdx")
	{
		value = SaveBDx(csPath);
	}
	else if (csExt == L".bd")
	{
		value = SaveBD(csPath);
	}
	else
	{
		AfxMessageBox(L"Unknown file type.");
	}

	SetModifiedFlag(FALSE);

	return value;
} // OnSaveDocument

/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerDoc::PromptForFileName(CString& strFilePath)
{
	const CString csFilter =
		_T("All Possible|*.BDx;*.BD|")
		_T("Book Designer XML (*.BDx)|*.BDx|")
		_T("Book Designer (*.BD)|*.BD|")
		_T("All Files (*.*)|*.*||");

	CFileDialog fileDlg
	(
		FALSE, L"BD", NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
		csFilter
	);

	if (fileDlg.DoModal() == IDOK)
	{
		strFilePath = fileDlg.GetPathName();
		return TRUE; // User selected a valid file name
	}

	return FALSE; // User canceled
} // PromptForFileName

/////////////////////////////////////////////////////////////////////////////
// Save the document data to a file
// lpszPathName = path name where to save document file
// if lpszPathName is NULL then the user will be prompted (SaveAs)
// note: lpszPathName can be different than 'm_strPathName'
// if 'bReplace' is TRUE will change file name if successful (SaveAs)
// if 'bReplace' is FALSE will not change path name (SaveCopyAs)
BOOL CBookDesignerDoc::DoSave(CString& csPath, BOOL bReplace)
{
	CWaitCursor wait;
	if (csPath.IsEmpty())
	{
		// Prompt user for file name
		CString strNewPath;
		if (!PromptForFileName(strNewPath))
			return FALSE; // User canceled

		csPath = strNewPath;
	}

	// Perform the actual save operation
	if (!OnSaveDocument(csPath))
		return FALSE; // Save failed

	// If bReplace is TRUE, update the document's path
	if (bReplace)
		SetPathName(csPath);

	return TRUE;

} // DoSave

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerDoc::OnFileSave()
{
	// Get the current file path
	CString strFilePath = GetPathName();

	if (strFilePath.IsEmpty())
	{
		// If no file is set, prompt for "Save As"
		OnFileSaveAs();
		return;
	}

	// Save document data
	if (!DoSave(strFilePath))
	{
		AfxMessageBox(L"Error saving file.");
	}

} // OnFileSave

/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerDoc::SaveModified()
{
	if (!IsModified())
		return TRUE;    // nothing to do, go ahead and close

	int res = AfxMessageBox(_T("Save changes?"), MB_YESNOCANCEL);

	if (res == IDCANCEL)
		return FALSE;   // ❌ cancel: do NOT close the document

	if (res == IDNO)
		return TRUE;    // ❌ no: close WITHOUT saving

	// ✅ yes: try to save
	OnFileSave();

	return TRUE;        // saved successfully → close
}

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerDoc::OnFileSaveAs()
{
	// Get the current file path
	CString strFilePath;

	// Save document data
	if (!DoSave(strFilePath, TRUE))
	{
		AfxMessageBox(L"Error saving file.");
	}

} // OnFileSaveAs

/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerDoc::OnNewDocument()
{
	if (!CBaseDoc::OnNewDocument())
		return FALSE;

	InitializeProperties();

	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	if (pFrame != nullptr)
	{
		CPropertiesWnd* pProps = pFrame->PropertiesPane;
		pProps->UpdatePropertiesFromDocument(this);
		//pProps->PopulateStatesForScope(Scope);
		AdjustForTOC();
	}
	return TRUE;
}

/////////////////////////////////////////////////////////////////////////////
// the view associated with this document
CBookDesignerView* CBookDesignerDoc::GetBookDesignerView()
{
	CBookDesignerView* value = nullptr;
	CView* pView = nullptr;
	POSITION pos = GetFirstViewPosition();
	while (pos)
	{
		pView = GetNextView(pos);
		if (pView->IsKindOf(RUNTIME_CLASS(CBookDesignerView)))
		{
			value = static_cast<CBookDesignerView*>(pView);
			break;
		}
	}

	return value;

} // GetBookDesignerView

/////////////////////////////////////////////////////////////////////////////
// get a vector corresponding to the document's table of contents
vector<pair<CString, int>>& CBookDesignerDoc::GetTitleTableOfContents()
{
	m_arrTOC.clear();
	pair<CString, int> item;

	bool bTOC = false;
	for (auto& node : m_arrPages.Items)
	{
		CPage::PAGE_TYPE eType = node->PageType;
		if (bTOC && eType == CPage::pageTOC)
		{
			continue;
		}
		if (eType == CPage::pageTOC)
		{
			bTOC = true;
		}

		int nPage = node->Page;
		CString csTemp = node->Title;
		int nStart = 0;
		CString csToken = csTemp.Tokenize(L"\n", nStart);
		while (!csToken.IsEmpty())
		{
			item.first = csToken;
			item.second = nPage;
			m_arrTOC.push_back(item);
			csToken = csTemp.Tokenize(L"\n", nStart);
		}
	}

	return m_arrTOC;
} // GetTitleTableOfContents

/////////////////////////////////////////////////////////////////////////////
// table of links populates the property panel links
vector<pair<CString, int>>& CBookDesignerDoc::GetTableOfLinks()
{
	m_arrTOL.clear();
	pair<CString, int> item;

	bool bTOC = false;
	for (auto& node : m_arrPages.Items)
	{
		CPage::PAGE_TYPE eType = node->PageType;
		if (bTOC && eType == CPage::pageTOC)
		{
			continue;
		}
		if (eType == CPage::pageTOC)
		{
			bTOC = true;
		}

		int nPage = node->Page;
		vector<CString> arrTitles = node->ContentTitles;
		for ( auto& node : arrTitles)
		{
			item.first = node;
			item.second = nPage;
			m_arrTOL.push_back(item);
		}
	}

	return m_arrTOL;
} // GetTableOfLinks

// CBookDesignerDoc diagnostics

#ifdef _DEBUG
void CBookDesignerDoc::AssertValid() const
{
	CDocument::AssertValid();
}

void CBookDesignerDoc::Dump(CDumpContext& dc) const
{
	CDocument::Dump(dc);
}
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// collection of page numbers to be exported
CKeyedCollection<UINT, UINT>& CBookDesignerDoc::GetExportPageNumbers()
{
	m_keyExportPages.clear();

	CString csPages = ExportPages;
	csPages.Trim();
	CString csToken;
	int nStart = 0;
	bool bDone = false;
	do
	{
		csToken = csPages.Tokenize(L",", nStart);
		csToken.Trim();
		bDone = csToken.IsEmpty();
		if (!bDone)
		{
			int nBegin = 0;
			CString csBegin = csToken.Tokenize(L"-", nBegin);
			csBegin.Trim();
			UINT nPage1 = (int)_tstol(csBegin);
			UINT nPage2 = 0;
			if (csBegin == csToken)
			{
				if (!m_keyExportPages.Exists[nPage1])
				{
					shared_ptr<UINT> pRight = shared_ptr<UINT>(new UINT(0));
					m_keyExportPages.add(nPage1, pRight);
				}
			}
			else
			{
				CString csEnd = csToken.Tokenize(L"-", nBegin);
				csEnd.Trim();
				nPage2 = (int)_tstol(csEnd);
				if (nPage1 < nPage2)
				{
					for (UINT nPage = nPage1; nPage <= nPage2; nPage++)
					{
						if (!m_keyExportPages.Exists[nPage])
						{
							shared_ptr<UINT> pRight = shared_ptr<UINT>(new UINT(0));
							m_keyExportPages.add(nPage, pRight);
						}
					}
				}
			}
		}

	} while (!bDone);

	// if empty, all pages are implied
	if (m_keyExportPages.Count == 0)
	{
		UINT nPages = Pages;
		for (UINT nPage = 1; nPage <= nPages; nPage++)
		{
			if (!m_keyExportPages.Exists[nPage])
			{
				shared_ptr<UINT> pRight = shared_ptr<UINT>(new UINT(0));
				m_keyExportPages.add(nPage, pRight);
			}
		}
	}

	return m_keyExportPages;
} // GetExportPageNumbers

/////////////////////////////////////////////////////////////////////////////
// set the image number of the given page at the 
// beginning or ending of the selection
void CBookDesignerDoc::SetSelectLimit(int nPage, int nImage)
{
	CBookDesignerView* pView = BookDesignerView;
	if (pView == nullptr)
	{
		return;
	}

	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	CPropertiesWnd* pProps = pFrame->PropertiesPane;

	pair<int, int>& pairStart = m_pairSelection.first;
	pair<int, int>& pairEnd = m_pairSelection.second;

	// deselection?
	if (nPage == -1)
	{
		pairStart.first = nPage;
		pairStart.second = nImage;
		pairEnd.first = nPage;
		pairEnd.second = nImage;
		ContentTitle = L"Title";

		// signal the properties panel of the change
		pProps->UpdatePropertiesFromDocument(this);
		pProps->ChangeOutput(Output);
		return;
	}

	bool bShiftDown = CHelper::ShiftKeyDown();
	bool bExtend = false;

	// can only extend the selection if there is a valid
	// image already selected and the new selection follows
	// the first selection
	if (bShiftDown && pairStart.first != -1)
	{
		bExtend =
			(nPage == pairStart.first && nImage > pairStart.second) ||
			nPage > pairStart.first;
	}
	if (bExtend)
	{
		pairEnd.first = nPage;
		pairEnd.second = nImage;
	}
	else
	{
		pairStart.first = nPage;
		pairStart.second = nImage;
		pairEnd.first = nPage;
		pairEnd.second = nImage;
		shared_ptr<CPageContent> pContent = SelectedContent[pairStart];
		if (pContent != nullptr)
		{
			TOC = pContent->TOC;
			CPageContent::CONTENT_TYPE eType = pContent->ContentType;
			switch (eType)
			{
			case CPageContent::ContentImage:
				Output = L"Image";
				ImagePath = pContent->ContentPath;
				ContentTitle = pContent->ContentTitle;
				break;
			case CPageContent::ContentMD:
				Output = L"MD";
				MdPath = pContent->ContentPath;
				ContentTitle = pContent->ContentTitle;
				break;
			}

			// signal the properties panel of the change
			pProps->UpdatePropertiesFromDocument(this);
			pProps->ChangeOutput(Output);
		}
	}
} // SetSelectLimit

/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerDoc::ReadXml(CComPtr<IStream> pStream)
{
	BOOL value = FALSE;
	// -------------------------------------------------------------
	// Create XmlLite reader
	// -------------------------------------------------------------
	CComPtr<IXmlReader> pReader;
	HRESULT hr = CreateXmlReader
	(
		__uuidof(IXmlReader), (void**)&pReader, nullptr
	);

	if (FAILED(hr))
	{
		return value;
	}

	hr = pReader->SetInput(pStream);
	if (FAILED(hr))
	{
		return value;
	}

	XmlNodeType nodeType = XmlNodeType_None;
	const WCHAR* name = nullptr;

	// launch the progress dialog
	CThumbnailDialog dlg;

	// prepare the progress dialog
	theApp.OnIdle(0);
	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();

	int nPages = 0;
	int nPage = 0;
	bool bAbort = false;
	dlg.Parent = pFrame;
	dlg.CreateDlg();
	dlg.ShowWindow(SW_SHOW);
	CString csDialogTitle;
	csDialogTitle.Format(L"Reading %d pages", nPages);

	dlg.SetWindowText(csDialogTitle);
	dlg.Objects = L"Pages";

	dlg.TotalImages = (int)nPages;

	// -------------------------------------------------------------
	// XML reading loop
	// -------------------------------------------------------------
	while (pReader->Read(&nodeType) == S_OK)
	{
		if (nodeType == XmlNodeType_Element)
		{
			pReader->GetLocalName(&name, nullptr);
			if (!name) continue;

			// <Document>
			if (wcscmp(name, L"Document") == 0)
			{
				while (pReader->Read(&nodeType) == S_OK)
				{
					if (nodeType == XmlNodeType_EndElement)
					{
						const WCHAR* endName = nullptr;
						pReader->GetLocalName(&endName, nullptr);
						if (endName && wcscmp(endName, L"Document") == 0)
							break;     // finished reading header
					}

					if (nodeType != XmlNodeType_Element)
						continue;

					const WCHAR* propName = nullptr;
					pReader->GetLocalName(&propName, nullptr);
					if (!propName)
						continue;

					// Read attributes: value + type
					const WCHAR* attrName = nullptr;
					const WCHAR* attrValue = nullptr;
					CString csValue;
					CString csType;

					while (pReader->MoveToNextAttribute() == S_OK)
					{
						pReader->GetLocalName(&attrName, nullptr);
						pReader->GetValue(&attrValue, nullptr);

						if (wcscmp(attrName, L"value") == 0)
							csValue = attrValue;
						else if (wcscmp(attrName, L"type") == 0)
							csType = attrValue;
					}

					// Assign based on element name
					if (wcscmp(propName, L"PageCount") == 0)
					{
						Pages = _wtoi(csValue);
						nPages = Pages;
						csDialogTitle.Format(L"Reading %d pages", nPages);

						dlg.SetWindowText(csDialogTitle);
						dlg.Objects = L"Pages";

						dlg.TotalImages = (int)nPages;
					}

					else if (wcscmp(propName, L"Title") == 0)
						Title = csValue;

					else if (wcscmp(propName, L"Subtitle") == 0)
						Subtitle = csValue;

					else if (wcscmp(propName, L"Publisher") == 0)
						Publisher = csValue;

					else if (wcscmp(propName, L"ISBN") == 0)
						ISBN = csValue;

					else if (wcscmp(propName, L"Copyright") == 0)
						Copyright = csValue;

					else if (wcscmp(propName, L"Description") == 0)
						Description = csValue;

					else if (wcscmp(propName, L"ExportFolder") == 0)
						ExportFolder = csValue;

					else if (wcscmp(propName, L"ExportPages") == 0)
						ExportPages = csValue;

					else if (wcscmp(propName, L"ExportDPI") == 0)
						ExportDPI = _wtoi(csValue);

					else if (wcscmp(propName, L"ExportQuality") == 0)
						ExportQuality = _wtoi(csValue);

					else if (wcscmp(propName, L"WidthOfPage") == 0)
						WidthOfPage = _wtof(csValue);

					else if (wcscmp(propName, L"HeightOfPage") == 0)
						HeightOfPage = _wtof(csValue);

					else if (wcscmp(propName, L"LogicalDPI") == 0)
						Map = _wtoi(csValue);

					else if (wcscmp(propName, L"TopMargin") == 0)
						TopMargin = _wtof(csValue);

					else if (wcscmp(propName, L"BottomMargin") == 0)
						BottomMargin = _wtof(csValue);

					else if (wcscmp(propName, L"InsideMargin") == 0)
						InsideMargin = _wtof(csValue);

					else if (wcscmp(propName, L"OutsideMargin") == 0)
						OutsideMargin = _wtof(csValue);

					else if (wcscmp(propName, L"Gutter") == 0)
						Gutter = _wtof(csValue);
				}

				continue;   // finished <Document>, return to main loop
			}

			// <PageEx>
			if (wcscmp(name, L"PageEx") == 0)
			{
				continue;   // descend into PageEx and keep reading
			}

			// <Page>
			if (wcscmp(name, L"Page") == 0)
			{
				// let the user cancel out
				if (dlg.Cancel)
				{
					bAbort = true;
					break;
				}

				// update the progress dialog's status
				dlg.CurrentImage = nPage++;

				CString csLayout;
				CString csType;
				CPage::PAGE_TYPE eType = CPage::pageContent;
				int nPage = 0;

				const WCHAR* attrName = nullptr;
				const WCHAR* attrValue = nullptr;

				while (pReader->MoveToNextAttribute() == S_OK)
				{
					pReader->GetLocalName(&attrName, nullptr);
					pReader->GetValue(&attrValue, nullptr);

					if (wcscmp(attrName, L"Number") == 0)
					{
						nPage = _wtoi(attrValue);
					}
					else if (wcscmp(attrName, L"Type") == 0)
					{
						if (wcscmp(attrValue, L"Cover") == 0)
						{
							csType = attrValue;
						}
						else if (wcscmp(attrValue, L"TOC") == 0)
						{
							csType = attrValue;
						}
						else
						{
							eType = CPage::pageContent;
							csType = attrValue;
						}
					}
					else if (wcscmp(attrName, L"Layout") == 0)
					{
						csLayout = attrValue;
					}
				}

				// ⭐ Critical fix — move reader back to <Page>
				pReader->MoveToElement();

				// Ignore Cover and TOC pages (constructor already created them)
				if (csType == L"Cover" || csType == L"TOC")
				{
					continue;
				}

				// Create the page
				auto pPage = std::make_shared<CPage>(nPage, csLayout, this, eType);

				// ⭐ Unified architecture — let the page read its subtree
				pPage->ReadXml(pReader);

				// Store the page
				m_arrPages.append(pPage);

				// wait one millisecond while letting normal 
				// window messaging to run
				pFrame->Wait(1);
				continue;
			}

			if (bAbort)
			{
				break;
			}
		}

		// End of <Page>
		if (nodeType == XmlNodeType_EndElement)
		{
			pReader->GetLocalName(&name, nullptr);
			CString csName(name);
		}
	}


	// close the progress dialog
	if (dlg.m_hWnd != nullptr)
	{
		// done with the progress dialog
		dlg.DestroyWindow();
	}

	return TRUE;
} // ReadXml

/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerDoc::LoadBD(const CString& csPath)
{
	BOOL value = FALSE;

	// clear the collection of markdown image references
	ClearMarkdownImages();

	// -------------------------------------------------------------
	// Open BD ZIP file
	// -------------------------------------------------------------

	// using a pointer to the document's zip reader
	shared_ptr<CZipReader> pZip = ZipReader;

	if (!pZip->Open(csPath))
	{
		AfxMessageBox(L"Failed to open BD file.");
		return value;
	}

	// -------------------------------------------------------------
	// Extract BookDesigner.xml from the zip file
	// -------------------------------------------------------------
	std::vector<uint8_t> xmlBytes;
	if (!pZip->ExtractFile(L"BookDesigner.xml", xmlBytes))
	{
		AfxMessageBox(L"BD file missing BookDesigner.xml.");
		return value;
	}

	// Create stream from XML bytes
	CComPtr<IStream> pStream;
	HRESULT hr = CreateStreamOnHGlobal(NULL, TRUE, &pStream);
	if (FAILED(hr))
	{
		return value;
	}

	ULONG written = 0;
	pStream->Write(xmlBytes.data(), (ULONG)xmlBytes.size(), &written);

	LARGE_INTEGER liZero = {};
	pStream->Seek(liZero, STREAM_SEEK_SET, NULL);

	// read the BookDesigner.xml from the zip file
	value = ReadXml(pStream);

	// images referenced in markdown files
	for (auto& image : m_keyMarkdownImages.Items)
	{
		CString csPath = image.first;
		shared_ptr<CImagePlus> pImage = image.second;
		if (!::PathFileExists(csPath))
		{
			pImage->Save(csPath);
		}
	}

	return value;
} // LoadBD

/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerDoc::LoadBDx(const CString& csPath)
{
	BOOL value = FALSE;

	// -------------------------------------------------------------
	// Open BDx XML file
	// -------------------------------------------------------------

	CComPtr<IStream> pStream;
	HRESULT hr = SHCreateStreamOnFileEx
	(
		csPath,
		STGM_READ | STGM_SHARE_DENY_WRITE,
		FILE_ATTRIBUTE_NORMAL,
		FALSE,
		nullptr,
		&pStream
	);

	if (FAILED(hr))
	{
		AfxMessageBox(L"Failed to open BDx file.");
		return FALSE;
	}

	// read the XML file we just opened
	value = ReadXml(pStream);

	return value;
} // LoadBDx

/////////////////////////////////////////////////////////////////////////////
BOOL CBookDesignerDoc::OnOpenDocument(LPCTSTR lpszPathName)
{
	if (!CBaseDoc::OnOpenDocument(lpszPathName))
		return FALSE;

	CString csExt = CHelper::GetExtension(lpszPathName);
	csExt.MakeLower();

	BOOL value = FALSE;

	if (csExt == L".bdx")
	{
		value = LoadBDx(lpszPathName); 
	}
	else if (csExt == L".bd")
	{
		value = LoadBD(lpszPathName);
	}
	else
	{
		AfxMessageBox(L"Unknown file type.");
		return FALSE;
	}

	if (value)
	{
		CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
		CPropertiesWnd* pProperties = pFrame->PropertiesPane;
		pProperties->UpdatePropertiesFromDocument(this);
		pProperties->PropList->ResetOriginalValues();

		SetPathName(lpszPathName, FALSE);

		CBookDesignerView* pView = BookDesignerView;
		pView->Invalidate();
	}

	// -------------------------------------------------------------
	// Adjust TOC
	// -------------------------------------------------------------
	AdjustForTOC();

	// -------------------------------------------------------------
	// Mark document clean
	// -------------------------------------------------------------
	SetModifiedFlag(FALSE);

	// -------------------------------------------------------------
	// Notify views (required for full main menu)
	// -------------------------------------------------------------
	UpdateAllViews(nullptr);

	return value;
} // OnOpenDocument

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerDoc::OnCloseDocument()
{
	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	CPropertiesWnd* pProperties = pFrame->PropertiesPane;
	Title = L"";
	Subtitle = L"";
	Publisher = L"";
	ISBN = L"";
	Description = L"";
	Copyright = L"";
	ExportFolder = L"";
	pProperties->UpdatePropertiesFromDocument(this);
	Clear();
	pProperties->UpdateTableOfContents();

	// Prevent MFC from doing a second save with empty contents
	SetModifiedFlag(FALSE);

	CBaseDoc::OnCloseDocument();
} // OnCloseDocument

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerDoc::ExecuteImage()
{
	CString csOutput = Output;

	CString csPath;
	if (csOutput == L"MD")
	{
		csPath = MdPath;
	}
	else if (csOutput == L"Image")
	{
		csPath = ImagePath;
	}

	if (csOutput != L"Map")
	{
		if (!::PathFileExists(csPath))
		{
			CString csMessage;
			csMessage.Format(L"Pathname does not exist:\n\t%s", csPath);
			AfxMessageBox(csMessage);
			return;
		}
	}

	CBookDesignerView* pView = BookDesignerView;
	if (pView == nullptr)
	{
		return;
	}

	// selection if any
	pair < pair<int, int>, pair<int, int> > pairSel = SelectedPairs;
	pair<int, int> pairFirst = pairSel.first;

	CString csPlacement = Placement;
	const bool bSingleSelection = SingleSelection;

	int nPages = Pages;
		
	// page index is zero based
	int nPage = nPages - 1;
	int nContent = pairFirst.second;

	// replace a matching selection if it exists
	bool bReplace = false;
	if (csPlacement == L"Replace" && bSingleSelection == true)
	{
		nPage = pairFirst.first - 1;
		bReplace = true;
	}
	else if (csPlacement == L"Insert" && bSingleSelection == true)
	{
		nPage = pairFirst.first - 1;
		ShiftPlotsDown();
	}

	shared_ptr<CPage> pPage = m_arrPages.get(nPage);

	// critical: reorganzes rectangle and margins
	pPage->Page = nPage + 1;

	CString csTitle = ContentTitle;

	// we are replacing the selected item?
	if (bReplace)
	{
		CString csReplace;
		int nReplace = 0;
		for (auto& node : pPage->Content.Items)
		{
			csReplace = node.first;
			if (nReplace++ == nContent)
			{
				break;
			}
		}
		if (pPage->Content.Exists[csReplace])
		{
			pPage->Content.remove(csReplace);
		}
	}

	// a title cannot be duplicated on a page, so if it exists
	// on the page, replace it by first removing the existing
	// plot on the page
	if (pPage->Content.Exists[csTitle])
	{
		pPage->Content.remove(csTitle);
	}

	if (pPage->PageIsFull)
	{
		pPage = shared_ptr<CPage>
			(new CPage(nPages + 1, Layout, this, CPage::pageContent));
		m_arrPages.append(pPage);
		Pages = (UINT)m_arrPages.Count;
		nPages = Pages;
		nPage = nPages - 1;
	}

	double dPageHeight = HeightOfPage;
	Page = pPage->Page;
	double dTop = dPageHeight * nPage;
	pView->TopOfView = dTop;
	pView->SetupScrollBars();
	pView->Invalidate();

	CRect rect = MarginRectangle;
	pPage->Rect = rect;

	if (csOutput == L"MD")
	{
		pPage->AddMdPath(csPath);
	}
	else
	{
		pPage->AddImagePath(csPath);
	}

	// 5. Mark document modified (optional)
	SetModifiedFlag(TRUE);

} // ExecuteImage

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerDoc::OnExecuteQuery()
{
	CString csOutput = Output;
	if (csOutput == L"Image" || csOutput == L"MD")
	{
		ExecuteImage();
	}

	AdjustForTOC();

	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	CPropertiesWnd* pProps = pFrame->PropertiesPane;
	pProps->UpdatePropertiesFromDocument(this);
	pProps->ChangeOutput(Output);

} // OnExecuteQuery

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerDoc::OnUpdateExecuteQuery(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(FALSE);
	const bool bSingleSelection = SingleSelection;
	CString csPlacement = Placement;
	if (csPlacement == L"Append")
	{
		pCmdUI->Enable();
	}
	else // inserting or replacing require a single selection
	{
		if (bSingleSelection)
		{
			pCmdUI->Enable();
		}
	}

} // OnUpdateExecuteQuery

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerDoc::AdjustForTOC()
{
	// if the table of contents grew, we need to add a page or pages
	// and update the page numbers of the graphs that follow
	UINT uiPagesTOC1 = ExistingPagesForTOC;
	UINT uiPagesTOC2 = TableOfContentsPages;
	UINT uiDeltaTOC = uiPagesTOC2 - uiPagesTOC1;
	if (uiDeltaTOC != 0)
	{
		CSmartArray<CPage> arrPages = m_arrPages;
		m_arrPages.clear();
		bool bTOC = false;
		for (auto& page : arrPages.Items)
		{
			CPage::PAGE_TYPE eType = page->PageType;
			switch (eType)
			{
			case CPage::pageCover:
				m_arrPages.append(page);
				continue;
			case CPage::pageContent:
			{
				UINT uiPage = page->Page;
				if (bTOC)
				{
					for (UINT uiTOC = 0; uiTOC < uiDeltaTOC; uiTOC++)
					{
						shared_ptr<CPage> pTOC =
							make_shared<CPage>(uiPage++, L"Full", this, CPage::pageTOC);
						m_arrPages.append(pTOC);
					}
					page->Page = uiPage;
					m_arrPages.append(page);
					bTOC = false;
				}
				else
				{
					uiPage += uiDeltaTOC;
					page->Page = uiPage;
					m_arrPages.append(page);
				}
				break;
			}
			case CPage::pageTOC:
				bTOC = true;
				m_arrPages.append(page);
			}
		}
	}

	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	CPropertiesWnd* pProperties = pFrame->PropertiesPane;
	pProperties->UpdateTableOfContents(this);

	// adjust the count
	UINT uiPages = m_arrPages.Count;
	Pages = uiPages;

	// adjust the current page and the view
	UINT nPage = uiPages;
	CString csPlacement = Placement;
	pair < pair<int, int>, pair<int, int> > pairSel = SelectedPairs;
	pair<int, int> pairFirst = pairSel.first;
	if (Selection && csPlacement == L"Replace")
	{
		nPage = (UINT)pairFirst.first;
	}
	else if (Selection && csPlacement == L"Insert")
	{
		nPage = (UINT)pairFirst.first;
	}

	Page = uiPages;
	double dPageHeight = HeightOfPage;
	double dTop = dPageHeight * (nPage - 1);

	CBookDesignerView* pView = BookDesignerView;
	if (pView == nullptr)
	{
		return;
	}
	pView->TopOfView = dTop;
	pView->SetupScrollBars();
	pView->Invalidate();

}// AdjustForTOC

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerDoc::OnEditDelete()
{
	CBookDesignerView* pView = BookDesignerView;

	// if there is no selection, then delete the current page
	if (!Selection)
	{
		UINT uiPage = Page - 1;
		m_arrPages.remove(uiPage);
		UINT uiPages = (UINT)m_arrPages.Count;
		Pages = uiPages;

		int nDelta = 1;
		for (; uiPage < uiPages; uiPage++)
		{
			shared_ptr<CPage> pPage = m_arrPages.get(uiPage);
			UINT uiPage = pPage->Page;
			pPage->Page = uiPage - nDelta;
		}

		pView->Invalidate();

		CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
		CPropertiesWnd* pProperties = pFrame->PropertiesPane;
		pProperties->UpdateTableOfContents();
		return;
	}

	pair < pair<int, int>, pair<int, int> >& pairSel = SelectedPairs;
	pair<int, int> pairStart = pairSel.first;
	pair<int, int> pairEnd = pairSel.second;

	// the first page number of the selection where page numbers are 
	// one based as they appear in the document (1..n)
	int nPageStart = pairStart.first;

	// page array index is zero based (0..n-1)
	int nStartIndex = nPageStart - 1;

	// the last page number of the selection which can be the same as the first
	int nPageEnd = pairEnd.first;
	int nEndIndex = nPageEnd - 1;

	// the first plot on the first page is zero based and depending on the layout,
	// there can be up to four plots on a page (0..3). If zero, the whole page
	// is selected.
	int nContentStart = pairStart.second;

	// the last plot on the last page which can be the same as the first. If the 
	// plot is the last plot on a different page number than the first plot, 
	// the whole page is selected. If the Start and End pages are the same, the 
	// entire page is only selected if all of the plots are selected. 
	// 
	// For example: 
	//   1.	If there are four plots (0..3), but the first plot is 1 and the last plot 
	//		is 2, then the whole page is not selected.
	//   2.	Different start and end and the plot on the end is not the last plot, the
	//		whole page is not selected.
	//   3.	Different start and end and the plot on the start is not the first, the
	//		whole first page is not selected.
	int nContentEnd = pairEnd.second;

	// number of selected pages
	int nPages = SelectedPages;

	bool bDeleteFirstPage = false;
	bool bDeleteLastPage = false;

	// the following can be duplications if start and end are the same page
	shared_ptr<CPage> pageStart = m_arrPages.get(nStartIndex);
	shared_ptr<CPage> pageEnd = m_arrPages.get(nEndIndex);
	int nStartCount = pageStart->ImageCount;
	int nEndCount = pageEnd->ImageCount;

	int nFirstDeletedPage = nStartIndex;
	int nLastDeletedPage = nEndIndex;
	bool bDeletePages = false;
	bool bDeleteStartCount = false;
	bool bDeleteEndCount = false;
	if (nPages > 1)
	{
		bDeleteFirstPage = nContentStart == 0;
		bDeleteLastPage = nContentEnd == nEndCount - 1;
		if (!bDeleteLastPage)
		{
			nLastDeletedPage--;
			bDeleteEndCount = true;
			CKeyedCollection<CString, CPageContent> pContent;
			int nContent = 0;
			for (auto& node : pageEnd->Content.Items)
			{
				if (nContent++ > nContentEnd)
				{
					pContent.add(node.first, node.second);
				}
			}
			pageEnd->Content = pContent;
		}
		if (!bDeleteFirstPage)
		{
			nFirstDeletedPage++;
			bDeleteStartCount = true;
			CKeyedCollection<CString, CPageContent> pContent;
			int nContent = 0;
			for (auto& node : pageStart->Content.Items)
			{
				if (nContent++ < nContentStart)
				{
					pContent.add(node.first, node.second);
				}
			}
			pageStart->Content = pContent;
		}
		if (nFirstDeletedPage <= nLastDeletedPage)
		{
			bDeletePages = true;
		}
	}
	else // single page
	{
		bDeleteFirstPage = nContentStart == 0 && nContentEnd == nEndCount - 1;
		if (bDeleteFirstPage)
		{
			bDeletePages = true;
		}
		else
		{
			bDeleteStartCount = true;
			CKeyedCollection<CString, CPageContent> pContent;
			int nContent = 0;
			for (auto& node : pageStart->Content.Items)
			{
				if (nContent < nContentStart || nContent > nContentEnd)
				{
					pContent.add(node.first, node.second);
				}
				nContent++;
			}
			pageStart->Content = pContent;
		}
	}

	if (bDeletePages)
	{
		const double dPageHeight = HeightOfPage;
		const double dTopOfPage = pView->TopOfView;

		long lPage = long(nStartIndex);
		Page = lPage + 1;
		long lPages = m_arrPages.Count;
		for (int nPage = nLastDeletedPage; nPage >= nFirstDeletedPage; nPage--)
		{
			m_arrPages.remove(nPage);
			lPages--;
			Pages = lPages;
		}

		if (lPage == lPages - 1)
		{
			Page = lPage + 1;
			const double dTop = dPageHeight * lPage;
			pView->TopOfView = dTop;
			pView->SetupScrollBars();
			pView->Invalidate();
		} 
		else
		{
			int nDelta = nLastDeletedPage - nFirstDeletedPage + 1;
			for (; lPage < lPages; lPage++)
			{
				shared_ptr<CPage> pPage = m_arrPages.get(lPage);
				UINT uiPage = pPage->Page;
				pPage->Page = uiPage - nDelta;
			}
		}
	}

	// shift images if necessary
	long lPages = Pages;
	ASSERT(lPages == m_arrPages.Count);
	long lPage = 0;
	for (auto& pPage : m_arrPages.Items)
	{
		if (lPage == lPages - 1)
		{
			break;
		}
		if (pPage->PageIsFull)
		{
			lPage++;
			continue;
		}
		
		UINT uiImages = pPage->ImageCount;
		UINT uiMax = pPage->MaximumImages;
		UINT uiDelta = uiMax - uiImages;

		long lNext = lPage + 1;
		shared_ptr<CPage> pNext = m_arrPages.get(lNext);
		vector<CString> arrKeys;
		UINT uiNext = pNext->ImageCount;

		for (auto& Content : pNext->Content.Items)
		{
			CString csKey = Content.first;
			shared_ptr<CPageContent> pGraph = Content.second;
			pPage->Content.add(csKey, pGraph);
			//pNext->Plots.remove(csKey);
			arrKeys.push_back(csKey);

			uiDelta--;
			if (uiDelta == 0)
			{
				break;
			}
			if (--uiNext == 0)
			{
				break;
			}
		}

		// remove the plots we shifted up to the previous page
		for (auto& csKey : arrKeys)
		{
			pNext->Content.remove(csKey);
		}
		lPage++;
	}

	// if there are no images on the last page and that
	// page is a content page, then delete it
	shared_ptr<CPage> pPage = m_arrPages.get(lPages - 1);
	long lImages = pPage->ImageCount;
	if (lImages == 0 && pPage->PageType == CPage::pageContent)
	{
		m_arrPages.remove(lPages - 1);
		Pages = m_arrPages.Count;
	}

	UINT uiPage = Page;
	UINT uiPages = Pages;
	if (uiPage > uiPages)
	{
		uiPage = uiPages;

		// critical: reorganzes rectangle and margins
		Page = uiPage;
	}

	if (nPageStart <= (int)uiPages)
	{
		Page = nPageStart;
	}
	else
	{
		Page = uiPage;
	}

	uiPage = Page;

	// deselect
	SelectLimit[-1] = -1;

	double dPageHeight = HeightOfPage;
	double dTop = dPageHeight * (uiPage - 1);
	pView->TopOfView = dTop;
	pView->SetupScrollBars();
	pView->Invalidate();

	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	CPropertiesWnd* pProperties = pFrame->PropertiesPane;
	pProperties->UpdateTableOfContents();

} // OnEditDelete

/////////////////////////////////////////////////////////////////////////////
void CBookDesignerDoc::OnUpdateEditDelete(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(FALSE);

	// if there is a selection, then enable delete
	if (Selection)
	{
		pCmdUI->Enable();
	}
	else
	{
		CBookDesignerView* pView = BookDesignerView;
		const double dPageHeight = HeightOfPage;
		const double dTopOfPage = pView->TopOfView;
		double dPage = dTopOfPage / dPageHeight;
		UINT uiPage = UINT(dPage) + 1;
		Page = uiPage;
		UINT uiPagesTOC = TableOfContentsPages;
		if (uiPage > uiPagesTOC + 1)
		{
			pCmdUI->Enable();
		}
	}

} // OnUpdateEditDelete

/////////////////////////////////////////////////////////////////////////////
// plots are shifted toward the end of the document on position
// starting at the selection
void CBookDesignerDoc::ShiftPlotsDown()
{
	if (!Selection)
	{
		return;
	}

	pair < pair<int, int>, pair<int, int> > pairSel = SelectedPairs;
	pair<int, int> pairFirst = pairSel.first;

	// zero based index of the page
	int nFirstPage = pairFirst.first - 1;
	int nFirstPlot = pairFirst.second;

	int nPages = m_arrPages.Count;
	int nLastPage = nPages - 1;
	shared_ptr<CPage> pFirstPage = m_arrPages.get(nFirstPage);
	shared_ptr<CPage> pLastPage = m_arrPages.get(nLastPage);

	// whole pages are shifted down using the document layout for the new page
	CString csLayout = Layout;
	CPage::PAGE_TYPE eType = pFirstPage->PageType;
	shared_ptr<CPage> pNewPage =
		shared_ptr<CPage>(new CPage(nFirstPage, csLayout, this, eType));

	for (int nPage = nFirstPage; nPage <= nLastPage; nPage++)
	{
		shared_ptr<CPage> pPage = m_arrPages.get(nPage);
		int nPageNumber = pPage->Page;
		nPageNumber++;
		pPage->Page = nPageNumber;
	}

	m_arrPages.insert(nFirstPage, pNewPage);


	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	CPropertiesWnd* pProperties = pFrame->PropertiesPane;
	pProperties->UpdateTableOfContents();

} // ShiftPlotsDown

/////////////////////////////////////////////////////////////////////////////
