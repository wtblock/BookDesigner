/////////////////////////////////////////////////////////////////////////////
// Copyright © by W. T. Block, all rights reserved
/////////////////////////////////////////////////////////////////////////////
#include "pch.h"
#include "framework.h"
#include "CHelper.h"
#include "PropertiesWnd.h"
#include "Resource.h"
#include "MainFrm.h"
#include "BookDesignerDoc.h"
#include "BookDesignerView.h"
#include "BookDesigner.h"
#include "PropertyGridMultilineText.h"
#include "ColorNameProperty.h"
#include "ClimateDatabase.h"
#include "ImagePlus.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// CResourceViewBar
CPropertiesWnd::CPropertiesWnd() noexcept
{
	m_nComboHeight = 0;
	m_pTableOfContents = nullptr;
	CString csStyles = L"Solid,Dash,Dot,DashDot,DashDotDot";
	
	int nStart = 0;
	CString csToken = csStyles.Tokenize(L",", nStart);
	while (!csToken.IsEmpty())
	{
		m_arrLineStyles.push_back(csToken);
		csToken = csStyles.Tokenize(L",", nStart);
	}
}

/////////////////////////////////////////////////////////////////////////////
CPropertiesWnd::~CPropertiesWnd()
{
}

/////////////////////////////////////////////////////////////////////////////
BEGIN_MESSAGE_MAP(CPropertiesWnd, CDockablePane)
	ON_WM_CREATE()
	ON_WM_SIZE()
	ON_COMMAND(ID_EXPAND_ALL, OnExpandAllProperties)
	ON_UPDATE_COMMAND_UI(ID_EXPAND_ALL, OnUpdateExpandAllProperties)
	ON_COMMAND(ID_SORTPROPERTIES, OnSortProperties)
	ON_UPDATE_COMMAND_UI(ID_SORTPROPERTIES, OnUpdateSortProperties)
	ON_COMMAND(ID_PROPERTIES_GO_TO, OnGoTo)
	ON_UPDATE_COMMAND_UI(ID_PROPERTIES_GO_TO, OnUpdateGoTo)
	ON_WM_SETFOCUS()
	ON_WM_SETTINGCHANGE()
	ON_REGISTERED_MESSAGE(AFX_WM_PROPERTY_CHANGED, OnPropertyChange)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
CBookDesignerDoc* CPropertiesWnd::GetBookDesignerDocument()
{
	CBookDesignerDoc* value = nullptr;
	CMainFrame* pFrame = nullptr;
	try
	{
		pFrame = (CMainFrame*)AfxGetMainWnd();
		value = pFrame->BookDesignerDocument;
	}
	catch (...)
	{
		return value;
	}

	return value;
} // GetBookDesignerDocument

/////////////////////////////////////////////////////////////////////////////
CBookDesignerView* CPropertiesWnd::GetBookDesignerView()
{
	CBookDesignerView* value = nullptr;
	CMainFrame* pFrame = (CMainFrame*)AfxGetMainWnd();
	value = pFrame->BookDesignerView;
	return value;
} // GetBookDesignerView

/////////////////////////////////////////////////////////////////////////////
// change the output from an external event like a selection change
void CPropertiesWnd::ChangeOutput(CString value)
{
	m_pPropOutput->SetValue(_variant_t(value));
	OnPropertyChange((UINT_PTR)nullptr, (LONG_PTR)m_pPropOutput);

} // ChangeOutput

/////////////////////////////////////////////////////////////////////////////
LRESULT CPropertiesWnd::OnPropertyChange
(
	WPARAM /*WP*/, // not used
	LPARAM lp // property grid property pointer
)
{
	LRESULT value = 0;

	CBookDesignerDoc* pDoc = BookDesignerDocument;
	if (pDoc == nullptr)
	{
		return value;
	}
	CBookDesignerView* pView = BookDesignerView;
	if (pView == nullptr)
	{
		return value;
	}

	// lambda to reduce duplication
	auto SetDoubleProp = 
		[&](const CString& csValueIn, double& target, double dDefault)
	{
		CString cs = csValueIn;
		cs.Trim();
		if (cs.IsEmpty())
			target = dDefault;
		else
			target = _tstof(cs);
	};

	double dTarget;

	// the message passed in the property panel property that changed
	// which is displaying a copy of the information in the selected
	// image's corresponding property
	CMFCPropertyGridProperty* pProp = (CMFCPropertyGridProperty*)lp;

	// the current value from the property panel
	const _variant_t varIn = pProp->GetValue();
	CString csValue = CString(varIn);

	// the property panel name of the property
	CString csName = pProp->GetName();

	// the parent of the property on the panel which contains
	// the group the property belongs to
	CMFCPropertyGridProperty* pParent = pProp->GetParent();
	if (pParent == nullptr)
	{
		return value;
	}

	CString csGroup = pParent->GetName();
	CString csLabel = csName;

	if (csGroup == L"Table of Contents")
	{
		OnGoTo();
		return value;
	}

	// test to see if an album property changed
	if (csGroup == L"Title Page Properties")
	{
		if (csName == L"Title")
		{
			pDoc->Title = CString(varIn);

		}
		else if (csName == L"Subtitle")
		{
			pDoc->Subtitle = CString(varIn);

		}
		else if (csName == L"Publisher")
		{
			pDoc->Publisher = CString(varIn);

		}
		else if (csName == L"ISBN")
		{
			pDoc->ISBN = CString(varIn);

		}
		else if (csName == L"Description")
		{
			pDoc->Description = CString(varIn);

		}
		else if (csName == L"Copyright")
		{
			pDoc->Copyright = CString(varIn);
		}
	}
	else if (csGroup == L"Export Properties")
	{
		if (csName == L"Export Folder")
		{
			CString csFolder = CString(varIn);
			CString csRelative = CHelper::ToRelative(csFolder);
			csRelative.TrimRight(L"\\");
			csRelative += L"\\";

			if (::PathFileExists(csRelative))
			{
				pDoc->ExportFolder = csRelative;
				m_pPropExportFolder->SetValue(_variant_t(csRelative));
			}
			else
			{
				CString csMessage;
				csMessage.Format
				(
					L"Pathname does not exist:\n%s",
					csRelative
				);
				AfxMessageBox(csMessage);
			}
		}
		else if (csName == L"Export Pages")
		{
			pDoc->ExportPages = CString(varIn);
		}
		else if (csName == L"Export DPI")
		{
			CString csDPI = CString(varIn);
			csDPI.Trim();
			if (csDPI.IsEmpty())
			{
				csDPI = L"400";
			}
			pDoc->ExportDPI = (UINT)_tstol(csDPI);
		}
		else if (csName == L"Export Quality")
		{
			CString csQuality = CString(varIn);
			csQuality.Trim();
			if (csQuality.IsEmpty())
			{
				csQuality = L"75";
			}
			pDoc->ExportQuality = (UINT)_tstol(csQuality);
		}
		else if (csName == L"Page Width (inches)")
		{
			SetDoubleProp(csValue, dTarget, 8.5);
			pDoc->WidthOfPage = dTarget;
		}
		else if (csName == L"Page Height (inches)")
		{
			SetDoubleProp(csValue, dTarget, 11.0);
			pDoc->HeightOfPage = dTarget;
		}
		else if (csName == L"Top Margin (inches)")
		{
			SetDoubleProp(csValue, dTarget, 0.5);
			pDoc->TopMargin = dTarget;
		}
		else if (csName == L"Bottom Margin (inches)")
		{
			SetDoubleProp(csValue, dTarget, 0.5);
			pDoc->BottomMargin = dTarget;
		}
		else if (csName == L"Inside Margin (inches)")
		{
			SetDoubleProp(csValue, dTarget, 0.6);
			pDoc->InsideMargin = dTarget;
		}
		else if (csName == L"Outside Margin (inches)")
		{
			SetDoubleProp(csValue, dTarget, 0.4);
			pDoc->OutsideMargin = dTarget;
		}
		else if (csName == L"Gutter (inches)")
		{
			SetDoubleProp(csValue, dTarget, 0.2);
			pDoc->Gutter = dTarget;
		}
	}
	else if (csGroup == L"Render Properties")
	{
		if (csName == L"Output")
		{
			CString value = CString(varIn);
			pDoc->Output = value;
			value.MakeLower();
			if (value == L"image")
			{
				m_pPropImagePath->Show();
			}
			else
			{
				m_pPropImagePath->Show(FALSE);
			}

			// enable/disable MD path
			if (value == L"md")
			{
				m_pPropMdPath->Show();
			}
			else
			{
				m_pPropMdPath->Show(FALSE);
			}
		}
		else if (csName == L"In Table of Contents")
		{
			pDoc->TOC = bool(varIn);
		}
		else if (csName == L"Content Title")
		{
			pDoc->ContentTitle = CString(varIn);
		}
		else if (csName == L"Title Font Size (pt)")
		{
			pDoc->TitleFontSizePoints = int(varIn);
		}
		else if (csName == L"Select an Image")
		{
			CString csPath = CString(varIn);
			if (csPath != pDoc->ImagePath)
			{
				CString csRelative = CHelper::ToRelative(csPath);

				if (::PathFileExists(csRelative))
				{
					pDoc->ImagePath = csRelative;
					m_pPropImagePath->SetValue(_variant_t(csRelative));
					CString csFile = CHelper::GetFileName(csPath);
					CString csTitle = m_pPropContentTitle->GetValue().bstrVal;
					if (csTitle.IsEmpty() || csTitle == L"Title")
					{
						m_pPropContentTitle->SetValue(_variant_t(csFile));
						pDoc->ContentTitle = csFile;
					}
				}
				else
				{
					CString csMessage;
					csMessage.Format
					(
						L"Pathname does not exist:\n%s",
						csRelative
					);
					AfxMessageBox(csMessage);
				}
			}
		}
		else if (csName == L"Select a Markdown")
		{
			CString csPath = CString(varIn);
			if (csPath != pDoc->MdPath)
			{
				CString csRelative = CHelper::ToRelative(csPath);

				if (::PathFileExists(csRelative))
				{
					pDoc->MdPath = csRelative;
					m_pPropMdPath->SetValue(_variant_t(csRelative));
					CString csFile = CHelper::GetFileName(csPath);
					CString csTitle = m_pPropContentTitle->GetValue().bstrVal;
					if (csTitle.IsEmpty() || csTitle == L"Title")
					{
						m_pPropContentTitle->SetValue(_variant_t(csFile));
						pDoc->ContentTitle = csFile;
					}
				}
				else
				{
					CString csMessage;
					csMessage.Format
					(
						L"Pathname does not exist:\n%s",
						csRelative
					);
					AfxMessageBox(csMessage);
				}
			}
		}
		else if (csName == L"Layout")
		{
			pDoc->Layout = CString(varIn);
		}
		else if (csName == L"Placement")
		{
			pDoc->Placement = CString(varIn);
		}
	}

	pProp->SetOriginalValue(varIn);

	// update the view
	pView->SetupScrollBars();
	pView->Invalidate();

	return value;
} // OnPropertyChange

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::UpdatePropertiesFromDocument(CBookDesignerDoc* pDoc)
{
	CBookDesignerView* pView = BookDesignerView;

	// Iterate through top-level properties
	for (int i = 0; i < m_wndPropList.GetPropertyCount(); ++i)
	{
		CMFCPropertyGridProperty* pCategory = m_wndPropList.GetProperty(i);

		if (!pCategory) continue;

		// Iterate through child properties within the category
		for (int j = 0; j < pCategory->GetSubItemsCount(); ++j)
		{
			CMFCPropertyGridProperty* pProp = pCategory->GetSubItem(j);

			CString csName = pProp->GetName();
			if (csName == L"Title")
			{
				CString csTitle = pDoc->Title;
				pProp->SetValue(csTitle);
			}
			else if (csName == L"Subtitle")
			{
				CString csSubtitle = pDoc->Subtitle;
				pProp->SetValue(csSubtitle);
			}
			else if (csName == L"Publisher")
			{
				CString csPublisher = pDoc->Publisher;
				pProp->SetValue(csPublisher);
			}
			else if (csName == L"ISBN")
			{
				CString csISBN = pDoc->ISBN;
				pProp->SetValue(csISBN);
			}
			else if (csName == L"Description")
			{
				CString csDescription = pDoc->Description;
				pProp->SetValue(csDescription);
			}
			else if (csName == L"Copyright")
			{
				CString csCopyright = pDoc->Copyright;
				pProp->SetValue(csCopyright);
			}
			else if (csName == L"Export Folder")
			{
				CString csExportFolder = pDoc->ExportFolder;
				pProp->SetValue(csExportFolder);
			}
			else if (csName == L"Export Pages")
			{
				CString csExportPages = pDoc->ExportPages;
				pProp->SetValue(csExportPages);
			}
			else if (csName == L"Export DPI")
			{
				CString csValue;
				csValue.Format(L"%d", pDoc->ExportDPI);
				if (csValue.IsEmpty())
				{
					csValue = L"400";
				}
				pProp->SetValue(csValue);
			}
			else if (csName == L"Export Quality")
			{
				CString csValue;
				csValue.Format(L"%d", pDoc->ExportQuality);
				if (csValue.IsEmpty())
				{
					csValue = L"50";
				}
				pProp->SetValue(csValue);
			}
			else if (csName == L"Page Width (inches)")
			{
				CString csValue;
				csValue.Format(L"%f", pDoc->WidthOfPage);
				if (csValue.IsEmpty())
				{
					csValue = L"8.5";
				}
				pProp->SetValue(csValue);
			}
			else if (csName == L"Page Height (inches)")
			{
				CString csValue;
				csValue.Format(L"%f", pDoc->HeightOfPage);
				if (csValue.IsEmpty())
				{
					csValue = L"11.0";
				}
				pProp->SetValue(csValue);
			}
			else if (csName == L"Top Margin (inches)")
			{
				CString csValue;
				csValue.Format(L"%f", pDoc->TopMargin);
				if (csValue.IsEmpty())
				{
					csValue = L"0.5";
				}
				pProp->SetValue(csValue);
			}
			else if (csName == L"Bottom Margin (inches)")
			{
				CString csValue;
				csValue.Format(L"%f", pDoc->BottomMargin);
				if (csValue.IsEmpty())
				{
					csValue = L"0.5";
				}
				pProp->SetValue(csValue);
			}
			else if (csName == L"Inside Margin (inches)")
			{
				CString csValue;
				csValue.Format(L"%f", pDoc->InsideMargin);
				if (csValue.IsEmpty())
				{
					csValue = L"0.6";
				}
				pProp->SetValue(csValue);
			}
			else if (csName == L"Outside Margin (inches)")
			{
				CString csValue;
				csValue.Format(L"%f", pDoc->OutsideMargin);
				if (csValue.IsEmpty())
				{
					csValue = L"0.4";
				}
				pProp->SetValue(csValue);
			}
			else if (csName == L"Gutter (inches)")
			{
				CString csValue;
				csValue.Format(L"%f", pDoc->Gutter);
				if (csValue.IsEmpty())
				{
					csValue = L"0.4";
				}
				pProp->SetValue(csValue);
			}
			else if (csName == L"Output")
			{
				CString value = pDoc->Output;
				pProp->SetValue(value);
			}
			else if (csName == L"In Table of Contents")
			{
				bool value = pDoc->TOC;
				pProp->SetValue(_variant_t(value));
			}
			else if (csName == L"Content Title")
			{
				CString value = pDoc->ContentTitle;
				pProp->SetValue(value);
			}
			else if (csName == L"Title Font Size (pt)")
			{
				long value = pDoc->TitleFontSizePoints;
				pProp->SetValue(_variant_t(value));
			}
			else if (csName == L"Layout")
			{
				CString value = pDoc->Layout;
				pProp->SetValue(value);
			}
			else if (csName == L"Select an Image")
			{
				CString value = pDoc->ImagePath;
				pProp->SetValue(value);
			}
			else if (csName == L"Select a Markdown")
			{
				CString value = pDoc->MdPath;
				pProp->SetValue(value);
			}
		}
	}

	// Refresh the property grid to reflect updates
	m_wndPropList.RedrawWindow();

} // UpdatePropertiesFromDocument

/////////////////////////////////////////////////////////////////////////////
// CResourceViewBar message handlers
void CPropertiesWnd::AdjustLayout()
{
	if
	(
		GetSafeHwnd() == nullptr ||
		(AfxGetMainWnd() != nullptr && AfxGetMainWnd()->IsIconic())
	)
	{
		return;
	}

	CRect rectClient;
	GetClientRect(rectClient);

	int cyTlb = m_wndToolBar.CalcFixedLayout(FALSE, TRUE).cy;

	m_wndToolBar.SetWindowPos
	(
		nullptr, rectClient.left, rectClient.top + m_nComboHeight, rectClient.Width(),
		cyTlb, SWP_NOACTIVATE | SWP_NOZORDER
	);
	m_wndPropList.SetWindowPos
	(
		nullptr, rectClient.left, rectClient.top + m_nComboHeight + cyTlb, rectClient.Width(),
		rectClient.Height() - (m_nComboHeight + cyTlb), SWP_NOACTIVATE | SWP_NOZORDER
	);
} // AdjustLayout

/////////////////////////////////////////////////////////////////////////////
int CPropertiesWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CDockablePane::OnCreate(lpCreateStruct) == -1)
		return -1;

	CRect rectDummy;
	rectDummy.SetRectEmpty();

	if (!m_wndPropList.Create(WS_VISIBLE | WS_CHILD, rectDummy, this, 2))
	{
		TRACE0("Failed to create Properties Grid \n");
		return -1;      // fail to create
	}

	InitPropList();

	m_wndToolBar.Create(this, AFX_DEFAULT_TOOLBAR_STYLE, IDR_PROPERTIES);
	m_wndToolBar.LoadToolBar(IDR_PROPERTIES, 0, 0, TRUE /* Is locked */);
	m_wndToolBar.CleanUpLockedImages();
	m_wndToolBar.LoadBitmap
	(
		theApp.m_bHiColorIcons ?
		IDB_PROPERTIES_HC : IDR_PROPERTIES, 0, 0, TRUE /* Locked */
	);

	m_wndToolBar.SetPaneStyle
	(
		m_wndToolBar.GetPaneStyle() | CBRS_TOOLTIPS | CBRS_FLYBY
	);
	m_wndToolBar.SetPaneStyle
	(
		m_wndToolBar.GetPaneStyle() &
		~(
			CBRS_GRIPPER | CBRS_SIZE_DYNAMIC | CBRS_BORDER_TOP |
			CBRS_BORDER_BOTTOM | CBRS_BORDER_LEFT | CBRS_BORDER_RIGHT
		)
	);

	m_wndToolBar.SetOwner(this);

	// All commands will be routed via this control, not via the parent frame:
	m_wndToolBar.SetRouteCommandsViaFrame(FALSE);

	AdjustLayout();
	return 0;
} // OnCreate

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::OnSize(UINT nType, int cx, int cy)
{
	CDockablePane::OnSize(nType, cx, cy);
	AdjustLayout();
}

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::OnExpandAllProperties()
{
	m_wndPropList.ExpandAll();
}

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::OnUpdateExpandAllProperties(CCmdUI* /* pCmdUI */)
{
}

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::OnSortProperties()
{
	m_wndPropList.SetAlphabeticMode(!m_wndPropList.IsAlphabeticMode());
}

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::OnUpdateSortProperties(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_wndPropList.IsAlphabeticMode());
}

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::OnGoTo()
{
	CBookDesignerDoc* pDoc = BookDesignerDocument;
	if (!pDoc)
	{
		return;
	}
	CBookDesignerView* pView = BookDesignerView;

	CMFCPropertyGridProperty* pSelectedProp = m_wndPropList.GetCurSel();
	CString propValue = pSelectedProp->GetValue().bstrVal;
	CString csTitle = pSelectedProp->GetName();
	const int nPage = (int)_tstoi(propValue);
	pDoc->Page = nPage;
	int nImage = pDoc->PageContentIndex[nPage][csTitle];
	if (nImage != -1)
	{
		pDoc->SelectLimit[nPage] = nImage;
	}
	const double dPageHeight = pDoc->HeightOfPage;
	const double dTop = dPageHeight * (nPage - 1);
	pView->TopOfView = dTop;
	pView->SetupScrollBars();
	pView->Invalidate();
} // OnGoTo

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::OnUpdateGoTo(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(FALSE);
	int nPages = 0;
	try
	{
		CBookDesignerDoc* pDoc = BookDesignerDocument;
		if (!pDoc)
		{
			return;
		}
		nPages = pDoc->Pages;
	}
	catch (...)
	{
		return;
	}

	CMFCPropertyGridProperty* pSelectedProp = m_wndPropList.GetCurSel();
	if (pSelectedProp)
	{
		CMFCPropertyGridProperty* pParent = pSelectedProp->GetParent();
		if (pParent)
		{
			CString csParent = pParent->GetName();
			if (csParent == L"Table of Contents")
			{
				CString propName = pSelectedProp->GetName();
				CString propValue = pSelectedProp->GetValue().bstrVal;
				const int nPage = (int)_tstoi(propValue);
				if (1 <= nPage && nPage <= nPages)
				{
					pCmdUI->Enable(TRUE);
				}
			}
		}
	}
} // OnUpdateGoTo

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::InitTitlePageProperties()
{
	CString csDescription;
	CString csCopyright;
	CString csPublisher;
	CString csSubtitle;

	csSubtitle = L"Subtitle of the book.";
	csDescription = L"Description of the book.";
	csCopyright = theApp.Copyright;
	csPublisher = theApp.Publisher;

	CMFCPropertyGridProperty* pTitleGroup =
		new CMFCPropertyGridProperty(L"Title Page Properties");
	pTitleGroup->SetDescription
	(
		L"Properties of the document to be displayed on the title page."
	);

	pTitleGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Title",
			(_variant_t)L"Book Designer",
			L"The title of the document being created."
		)
	);

	pTitleGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Subtitle",
			(_variant_t)csSubtitle,
			L"Brief additional information about this title."
		)
	);

	pTitleGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Publisher",
			(_variant_t)csPublisher,
			L"The name of the person or organization publishing the document."
		)
	);

	pTitleGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"ISBN",
			(_variant_t)L"ISBN: ",
			L"The International Standard Book Number of the document."
		)
	);

	pTitleGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Copyright",
			(_variant_t)csCopyright,
			L"Copyright information for the document."
		)
	);

	pTitleGroup->AddSubItem
	(
		new CPropertyGridMultilineText
		(
			L"Description",
			csDescription,
			L"A description of the contents of this document."
		)
	);

	m_wndPropList.AddProperty(pTitleGroup);

} // InitTitlePageProperties

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::InitExportPageProperties()
{
	CMFCPropertyGridProperty* pExportGroup =
		new CMFCPropertyGridProperty(L"Export Properties");
	pExportGroup->SetDescription
	(
		L"Specifies the information on how and where the document "
		L"will be exported."
	);

	m_pPropExportFolder = new CMFCPropertyGridFileProperty
	(
		L"Export Folder",
		L".\\Books\\"
	);
	m_pPropExportFolder->SetDescription
	(
		L"The folder where exported documents are written to."
	);
	pExportGroup->AddSubItem(m_pPropExportFolder);

	pExportGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Export Pages",
			(_variant_t)L"",
			L"The pages to be exported where:\n"
			L"  * A blank value is for all pages.\n"
			L"  * A range is spcified by a start and end separated with a dash.\n"
			L"  * Individual page numbers separated by commas.\n"
			L"  * Example: 5-8, 10-12, 15, 20\n"
			L"      would output pages 5, 6, 7, 8, 10, 11, 12, 15 and 20\n"
		)
	);

	pExportGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Export DPI",
			(_variant_t)L"400",
			L"The dots per inch used when exporting page images from the document."
		)
	);

	pExportGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Export Quality",
			(_variant_t)L"75",
			L"The quality of images in percent between 1 and 100 where a higher quality generates sharper images and a lower quality generates smaller images."
		)
	);

	//
	// NEW: Kindle‑critical page geometry properties
	//
	pExportGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Page Width (inches)",
			(_variant_t)L"8.500",
			L"The physical width of the PDF page in inches."
		)
	);

	pExportGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Page Height (inches)",
			(_variant_t)L"11.000",
			L"The physical height of the PDF page in inches."
		)
	);

	pExportGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Top Margin (inches)",
			(_variant_t)L"0.500",
			L"Distance from top edge to printable area."
		)
	);

	pExportGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Bottom Margin (inches)",
			(_variant_t)L"0.500",
			L"Distance from bottom edge to printable area."
		)
	);

	pExportGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Inside Margin (inches)",
			(_variant_t)L"0.600",
			L"Margin on the binding side (inside) without the gutter."
		)
	);

	pExportGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Outside Margin (inches)",
			(_variant_t)L"0.400",
			L"Margin on the outer (non‑binding) side."
		)
	);

	pExportGroup->AddSubItem
	(
		new CMFCPropertyGridProperty
		(
			L"Gutter (inches)",
			(_variant_t)L"0.2",
			L"Additional space added to the inside margin for binding."
		)
	);

	//
	// Add the group to the property list
	//
	m_wndPropList.AddProperty(pExportGroup);

} // InitExportPageProperties

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::InitRenderProperties()
{
	CMFCPropertyGridProperty* pRenderGroup =
		new CMFCPropertyGridProperty(L"Render Properties");

	pRenderGroup->SetDescription
	(
		L"Properties that define how the content is rendered."
	);

	m_wndPropList.AddProperty(pRenderGroup);

	// ---------------------------------------------------------------
	// Output (Plot, Image...)
	// ---------------------------------------------------------------
	CMFCPropertyGridProperty* pPropOutput =
		new CMFCPropertyGridProperty
		(
			L"Output",
			(_variant_t)L"Image",
			L"Select the visual output type:\n"
			L"  • Image — Displays an image the user selected.\n"
			L"  • MD    — Displays Markdown file the user selected.\n"
		);

	// Add dropdown options
	pPropOutput->AddOption(L"Image");
	pPropOutput->AddOption(L"MD");

	// Default selection
	pPropOutput->SetValue((_variant_t)L"Image");

	// remember the property
	m_pPropOutput = pPropOutput;

	// Add to group
	pRenderGroup->AddSubItem(pPropOutput);

	// ---------------------------------------------------------------
	// TOC (boolean) to include in the table of contents
	// ---------------------------------------------------------------
	CMFCPropertyGridProperty* pPropTOC =
		new CMFCPropertyGridProperty
		(
			L"In Table of Contents",
			(_variant_t)true,
			L"Include content title and page in table of contents."
		);

	// remember the property
	m_pPropTOC = pPropTOC;

	// Add to group
	pRenderGroup->AddSubItem(pPropTOC);

	// ---------------------------------------------------------------
	// Title of the content drawn above the content
	// ---------------------------------------------------------------
	m_pPropContentTitle =
		new CMFCPropertyGridProperty
		(
			L"Content Title",
			(_variant_t)L"Title",
			L"The title text placed at the top of the content."
		);

	// Add to group
	pRenderGroup->AddSubItem(m_pPropContentTitle);

	m_pPropTitlePoints =
		new CMFCPropertyGridProperty
		(
			L"Title Font Size (pt)",
			(_variant_t)long(14),
			L"Font size in points of the title text."
		);

	// Add to group
	pRenderGroup->AddSubItem(m_pPropTitlePoints);

	// CMFCPropertyGridProperty file filter
	static TCHAR BASED_CODE szFilter[] = 
		L"JPG Files(*.jpg)|*.jpg|"
		L"JPEG Files(*.jpeg)|*.jpeg|"
		L"PNG Files(*.png)|*.png|"
		L"All Files(*.*)| *.*||";

	m_pPropImagePath = new CMFCPropertyGridFileProperty
	(
		L"Select an Image", TRUE,
		L"", L"jpg", 0, szFilter,
		L"Relative path to the image to be used for Image outputs."
	);

	// hidden by default and enabled when the output is Image
	m_pPropImagePath->Show(FALSE);

	pRenderGroup->AddSubItem(m_pPropImagePath);
	
	// CMFCPropertyGridProperty file filter
	static TCHAR BASED_CODE szMdFilter[] = 
		L"MD Files(*.md)|*.md|"
		L"All Files(*.*)| *.*||";

	m_pPropMdPath = new CMFCPropertyGridFileProperty
	(
		L"Select a Markdown", TRUE,
		L"", L"md", 0, szMdFilter,
		L"Relative path to the markdown to be used for output."
	);

	// hidden by default and enabled when the output is Image
	m_pPropMdPath->Show(FALSE);

	pRenderGroup->AddSubItem(m_pPropMdPath);
	
	CMFCPropertyGridProperty* pPropLayout =
		new CMFCPropertyGridProperty
		(
			L"Layout",
			(_variant_t)L"Full",
			L"Select the page layout:\n"
			L"  • Full    — landscape plot or full-page table\n"
			L"  • Half    — portrait mode, stacked vertically\n"
			L"  • Quarter — landscape, quarter-page panel"
		);

	// Add dropdown options
	pPropLayout->AddOption(L"Full");
	pPropLayout->AddOption(L"Half");
	pPropLayout->AddOption(L"Quarter");

	// Default selection
	pPropLayout->SetValue((_variant_t)L"Full");

	// remember the property
	m_pPropLayout = pPropLayout;

	// Add to group
	pRenderGroup->AddSubItem(m_pPropLayout);

	// ---------------------------------------------------------------
	// Placement (append, insert, or replace)
	// ---------------------------------------------------------------
	CMFCPropertyGridProperty* pPropPlacement =
		new CMFCPropertyGridProperty
		(
			L"Placement",
			(_variant_t)L"Append",
			L"Select the placement of new query execution:\n"
			L"  • Append  — append to the end of the document.\n"
			L"  • Insert  — insert before a SINGLE selection.\n"
			L"  • Replace — replace a sINGLE selection.\n"
			L"NOTE: Execute button is disabled for Insert\n"
			L" and Replace if a single item is not selected."
		);

	// Add dropdown options
	pPropPlacement->AddOption(L"Append");
	pPropPlacement->AddOption(L"Insert");
	pPropPlacement->AddOption(L"Replace");

	// Default selection
	pPropPlacement->SetValue((_variant_t)L"Append");

	// remember the property
	m_pPropPlacement = pPropPlacement;

	// Add to group
	pRenderGroup->AddSubItem(pPropPlacement);

} // InitRenderProperties

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::InitPropList()
{
	m_wndPropList.RemoveAll();
	m_wndPropList.EnableHeaderCtrl(FALSE);
	m_wndPropList.EnableDescriptionArea();
	m_wndPropList.SetVSDotNetLook();
	m_wndPropList.MarkModifiedProperties();
	m_wndPropList.Host = this;

	SetPropListFont();

	// ===============================================
	// Title Page Properties 
	// ===============================================
	InitTitlePageProperties();

	// ===============================================
	// Export Properties 
	// ===============================================
	InitExportPageProperties();

	// ===============================================
	// Render Properties 
	// ===============================================
	InitRenderProperties();

} // InitPropList

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::UpdateTableOfContents(CBookDesignerDoc* pDoc)
{
	if (pDoc == nullptr)
	{
		pDoc = BookDesignerDocument;
	}

	if (!pDoc || !m_wndPropList.GetSafeHwnd())
		return;

	// Ensure the Table of Contents group exists
	if (!m_pTableOfContents)
	{
		m_pTableOfContents = 
			new CMFCPropertyGridProperty(L"Table of Contents");

		m_pTableOfContents->SetDescription
		(
			L"A list of pages with their corresponding page numbers."
		);
		m_wndPropList.AddProperty(m_pTableOfContents);
	}
	else
	{
		// Remove existing sub-items
		int subItemCount = m_pTableOfContents->GetSubItemsCount();

		// Remove from last to first
		for (int i = subItemCount - 1; i >= 0; --i) 
		{
			CMFCPropertyGridProperty* pSubItem = 
				m_pTableOfContents->GetSubItem(0);
			m_pTableOfContents->RemoveSubItem(pSubItem);
			delete pSubItem; // Prevent memory leaks
		}
	}

	// Populate new sub-items from the document
	vector<pair<CString, int>>& arrTableOfContents =
		pDoc->TableOfLinks;
	for (auto& album : arrTableOfContents)
	{
		CString csAlbum = album.first;
		int nPage = album.second;
		CString csPage;
		csPage.Format(L"%d", nPage);

		CMFCPropertyGridProperty* pSubItem =
			new CMFCPropertyGridProperty
			(
				csAlbum, (_variant_t)csPage,
				L"Page number of the named album."
			);
		pSubItem->AllowEdit(FALSE); // Make it read-only
		m_pTableOfContents->AddSubItem(pSubItem);
	}

	m_pTableOfContents->Expand();
	m_wndPropList.ExpandAll();
	m_wndPropList.RedrawWindow(); // Ensure UI updates

} // UpdateTableOfContents

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::OnSetFocus(CWnd* pOldWnd)
{
	CDockablePane::OnSetFocus(pOldWnd);
	m_wndPropList.SetFocus();
} // OnSetFocus

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::OnSettingChange(UINT uFlags, LPCTSTR lpszSection)
{
	CDockablePane::OnSettingChange(uFlags, lpszSection);
	SetPropListFont();
}

/////////////////////////////////////////////////////////////////////////////
void CPropertiesWnd::SetPropListFont()
{
	::DeleteObject(m_fntPropList.Detach());

	LOGFONT lf;
	afxGlobalData.fontRegular.GetLogFont(&lf);

	NONCLIENTMETRICS info;
	info.cbSize = sizeof(info);

	afxGlobalData.GetNonClientMetrics(info);

	lf.lfHeight = info.lfMenuFont.lfHeight;
	lf.lfWeight = info.lfMenuFont.lfWeight;
	lf.lfItalic = info.lfMenuFont.lfItalic;

	m_fntPropList.CreateFontIndirect(&lf);

	m_wndPropList.SetFont(&m_fntPropList);

}

/////////////////////////////////////////////////////////////////////////////
