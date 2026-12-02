#include "StyleModifier.h"

#include <array>

namespace
{
    HTHEME OpenStyleTheme(StyleBitmaps& bitmaps, LPCWSTR name, UINT dpi)
    {
        std::unique_ptr<void, CloseTheme> theme(dpi
            ? OpenThemeDataForDpi(nullptr, name, dpi) : OpenThemeData(nullptr, name));
        const auto handle = theme.get();
        if (handle)
            bitmaps.themes.push_back(std::move(theme));
        return handle;
    }

    HBITMAP FindBitmap(HTHEME theme, int part, int state, int property)
    {
        HBITMAP bitmap = nullptr;
        if (!theme || FAILED(GetThemeBitmap(theme, part, state, property, GBF_DIRECT, &bitmap)))
            return nullptr;
        return bitmap;
    }

    void FindDarkBitmaps(StyleBitmaps& bitmaps, UINT dpi)
    {
        struct Rule
        {
            LPCWSTR name;
            int firstPart;
            int lastPart;
            int lastState;
        };
        constexpr Rule rules[] = {
            { L"DarkMode_Explorer::Button", BP_PUSHBUTTON, BP_CHECKBOX, 12 },
            { L"DarkMode_Explorer::ListView", LVP_LISTITEM, LVP_COLLAPSEBUTTON, 6 },
            { L"DarkMode_ItemsView::ListView", LVP_LISTITEM, LVP_COLLAPSEBUTTON, 6 },
            { L"DarkMode_Explorer::TreeView", TVP_TREEITEM, TVP_HOTGLYPH, 6 },
            { L"DarkMode_ItemsView::Header", HP_HEADERITEM, HP_HEADERITEM, 3 },
            { L"DarkMode_CFD::Edit", EP_EDITBORDER_NOSCROLL, EP_EDITBORDER_HVSCROLL, 4 },
            { L"DarkMode_CFD::ComboBox", CP_DROPDOWNBUTTON, CP_DROPDOWNBUTTONLEFT, 4 },
        };

        for (const auto& rule : rules)
        {
            const auto theme = OpenStyleTheme(bitmaps, rule.name, dpi);
            if (!theme)
                continue;
            for (int part = rule.firstPart; part <= rule.lastPart; ++part)
            {
                for (int state = 0; state <= rule.lastState; ++state)
                {
                    for (int property : { 0, TMT_DIBDATA, TMT_GLYPHDIBDATA })
                    {
                        if (const auto bitmap = FindBitmap(theme, part, state, property))
                            bitmaps.dark.insert(bitmap);
                    }
                }
            }
        }
    }

    void FindProgressBitmaps(StyleBitmaps& bitmaps, UINT dpi)
    {
        constexpr std::array classes{
            VSCLASS_PROGRESS,
            L"DarkMode_CopyEngine::Progress",
            L"DarkMode_DarkTheme::Progress",
        };
        constexpr std::array parts{PP_FILL, PP_FILLVERT};
        std::unordered_set<HBITMAP> warnings;
        std::unordered_set<HBITMAP> candidates;

        for (LPCWSTR name : classes)
        {
            const auto theme = OpenStyleTheme(bitmaps, name, dpi);
            if (!theme)
                continue;

            bool warningsVerified = true;
            for (int part : parts)
            {
                for (int state : { PBFS_ERROR, PBFS_PAUSED })
                {
                    const auto bitmap = FindBitmap(theme, part, state, 0);
                    if (!bitmap)
                        warningsVerified = false;
                    else
                        warnings.insert(bitmap);
                }
            }
            if (!warningsVerified)
                continue;

            for (int part : parts)
            {
                for (int state : { PBFS_NORMAL, PBFS_PARTIAL })
                {
                    if (const auto bitmap = FindBitmap(theme, part, state, 0))
                        candidates.insert(bitmap);
                }
            }
        }

        for (const auto bitmap : candidates)
        {
            if (warnings.count(bitmap) == 0)
                bitmaps.progress.insert(bitmap);
        }
    }
}

std::unordered_set<HBITMAP> StyleBitmaps::All() const
{
    std::unordered_set<HBITMAP> result;
    result.reserve(classic.size() + dark.size() + progress.size());
    for (const auto* group : { &classic, &dark, &progress })
        result.insert(group->begin(), group->end());
    return result;
}

StyleBitmaps FindStyleBitmaps(bool includeMenus, bool includeProgress, UINT dpi)
{
	StyleBitmaps result;
	HTHEME theme = nullptr;
	const auto SetCurrentTheme = [&](LPCWSTR name)
	{
		theme = OpenStyleTheme(result, name, dpi);
	};
	const auto ModifyStyle = [&](int part, int state, int property)
	{
		if (const auto bitmap = FindBitmap(theme, part, state, property))
			result.classic.insert(bitmap);
	};

	int i, j, k;
	//


	SetCurrentTheme(VSCLASS_BUTTON);
	//
	ModifyStyle(BP_PUSHBUTTON, 0, TMT_DIBDATA);
	for (j = 1; j <= 7; j++)
	{
		ModifyStyle(BP_CHECKBOX, 0, j);
		ModifyStyle(BP_RADIOBUTTON, 0, j);
	}
	for (j = 1; j <= 3; j++)
	{
		ModifyStyle(BP_GROUPBOX, 0, j);
	}


	SetCurrentTheme(VSCLASS_COMBOBOX);
	//
	for (i = CP_DROPDOWNBUTTON; i <= CP_DROPDOWNBUTTONLEFT; i++)
	{
		ModifyStyle(i, 0, TMT_DIBDATA);
	}


	SetCurrentTheme(VSCLASS_EDIT);
	//
	for (i = EP_EDITBORDER_NOSCROLL; i <= EP_EDITBORDER_HVSCROLL; i++)
	{
		ModifyStyle(i, 0, TMT_DIBDATA);
	}


	SetCurrentTheme(VSCLASS_TAB);
	//
	for (i = TABP_TABITEM; i <= TABP_TOPTABITEMBOTHEDGE; i++)
	{
		ModifyStyle(i, 0, TMT_DIBDATA);
	}


	SetCurrentTheme(VSCLASS_TRACKBAR);
	//
	for (i = TKP_THUMB; i <= TKP_THUMBRIGHT; i++)
	{
		for (j = 1; j <= 7; j++)
		{
			ModifyStyle(i, 0, j);
		}
	}


	SetCurrentTheme(VSCLASS_LISTBOX);
	//
	for (i = LBCP_BORDER_HSCROLL; i <= LBCP_ITEM; i++)
	{
		ModifyStyle(i, 0, TMT_DIBDATA);
	}


	SetCurrentTheme(VSCLASS_SPIN);
	//
	for (i = SPNP_UP; i <= SPNP_DOWNHORZ; i++)
	{
		ModifyStyle(i, 0, TMT_DIBDATA);
	}


	SetCurrentTheme(VSCLASS_HEADERSTYLE);
	//
	ModifyStyle(HP_HEADERITEM, 0, TMT_DIBDATA);


	/////////////////////////////////////////////////////
	SetCurrentTheme(L"Toolbar");
	//
	for (i = TP_BUTTON; i <= TP_SPLITBUTTONDROPDOWN; i++)
	{
		ModifyStyle(i, 1, TMT_DIBDATA);
	}


	SetCurrentTheme(L"ExplorerMenu::Toolbar");
	//
	for (i = TP_BUTTON; i <= TP_SPLITBUTTONDROPDOWN; i++)
	{
		ModifyStyle(i, 1, TMT_DIBDATA);
	}


	SetCurrentTheme(L"Alternate::Toolbar");
	//
	for (i = TP_BUTTON; i <= TP_SPLITBUTTONDROPDOWN; i++)
	{
		ModifyStyle(i, 1, TMT_DIBDATA);
	}


	SetCurrentTheme(L"Communications::Toolbar");
	//
	for (i = TP_BUTTON; i <= TP_SPLITBUTTONDROPDOWN; i++)
	{
		ModifyStyle(i, 1, TMT_DIBDATA);
	}


	SetCurrentTheme(L"InfoPaneToolbar::Toolbar");
	//
	for (i = TP_BUTTON; i <= TP_SPLITBUTTONDROPDOWN; i++)
	{
		ModifyStyle(i, 1, TMT_DIBDATA);
	}
	/////////////////////////////////////////////////////


	SetCurrentTheme(L"BreadcrumbBar");
	//
	ModifyStyle(1, 0, TMT_DIBDATA);


	SetCurrentTheme(L"Explorer::TreeView");
	//
	for (i = 1; i <= 6; i++)
	{
		for (j = 1; j <= 2; j++)
		{
			ModifyStyle(i, j, TMT_DIBDATA);
		}
	}


	SetCurrentTheme(L"Explorer::ListView");
	//
	for (i = 1; i <= 10; i++)
	{
		for (j = 1; j <= 16; j++)
		{
			ModifyStyle(i, j, TMT_DIBDATA);
		}
	}


	SetCurrentTheme(L"PreviewPane");
	//
	ModifyStyle(1, 1, TMT_DIBDATA); // Windows Vista/7 Explorer Bottom Details Panel


	SetCurrentTheme(L"CommandModule");
	//
	for (i = 1; i <= 11; i++)
	{
		if (i == 8) continue;
		ModifyStyle(i, 0, TMT_DIBDATA);
		ModifyStyle(i, 1, TMT_DIBDATA);
	}


	SetCurrentTheme(L"ItemsView");
	//
	for (i = 1; i <= 7; i++)
	{
		ModifyStyle(3, i, TMT_DIBDATA);
	}

	
	SetCurrentTheme(L"ItemsView::Header");
	//
	ModifyStyle(1, 0, TMT_DIBDATA); // Explorer File Groups Header
	for (i = 1; i <= 16; i++)
	{
		for (j = 1; j <= 16; j++)
		{
			ModifyStyle(i, j, TMT_DIBDATA);
		}
	}


	/////////////////////////////////////////////////////
	SetCurrentTheme(L"ItemsView::ListView");
	//
	for (i = 1; i <= 16; i++)
	{
		for (j = 1; j <= 16; j++)
		{
			ModifyStyle(i, j, TMT_DIBDATA); // Explorer File Selection
		}
	}
	for (i = 8; i <= 9; i++)
	{
		for (j = 1; j <= 7; j++)
		{
			for (k = 1; k <= 7; k++)
			{
				ModifyStyle(i, j, k);
			}
		}
	}


	SetCurrentTheme(L"ListView");
	//
	for (i = 8; i <= 9; i++)
	{
		for (j = 1; j <= 7; j++)
		{
			for (k = 1; k <= 7; k++)
			{
				ModifyStyle(i, j, k);
			}
		}
	}


	SetCurrentTheme(L"Explorer::ListView");
	//
	for (i = 8; i <= 9; i++)
	{
		for (j = 1; j <= 7; j++)
		{
			for (k = 1; k <= 7; k++)
			{
				ModifyStyle(i, j, k);
			}
		}
	}


	SetCurrentTheme(L"Explorer::TreeView");
	//
	for (j = 1; j <= 7; j++)
	{
		for (k = 1; k <= 7; k++)
		{
			ModifyStyle(4, j, k);
		}
	}
	/////////////////////////////////////////////////////


	SetCurrentTheme(L"BB::Toolbar");
	//
	for (i = 1; i <= 4; i++)
	{
		ModifyStyle(i, 0, TMT_DIBDATA); // Explorer Breadcrumbs Highlight color
	}

	/////////////////////////////////////////////////////
	SetCurrentTheme(L"Go::Toolbar");
	//
	ModifyStyle(1, 1, TMT_DIBDATA);


	SetCurrentTheme(L"InactiveGo::Toolbar");
	//
	ModifyStyle(1, 1, TMT_DIBDATA);
	/////////////////////////////////////////////////////


	SetCurrentTheme(L"MaxGo::Toolbar");
	//
	ModifyStyle(1, 1, TMT_DIBDATA);


	/////////////////////////////////////////////////////
	SetCurrentTheme(L"LVPopup::Toolbar");
	//
	ModifyStyle(1, 1, TMT_DIBDATA);


	SetCurrentTheme(L"LVPopupBottom::Toolbar");
	//
	ModifyStyle(1, 1, TMT_DIBDATA);
	/////////////////////////////////////////////////////



	/////////////////////////////////////////////////////
	SetCurrentTheme(L"InactiveBB::Toolbar");
	//
	ModifyStyle(3, 1, TMT_DIBDATA);
	for (j = 1; j <= 6; j++)
	{
		ModifyStyle(4, j, j);
		ModifyStyle(4, j, TMT_DIBDATA);
	}


	SetCurrentTheme(L"InactiveBBComposited::Toolbar");
	//
	for (j = 1; j <= 6; j++)
	{
		ModifyStyle(4, j, j);
		ModifyStyle(4, j, TMT_DIBDATA);
	}
	/////////////////////////////////////////////////////


	SetCurrentTheme(L"DragDrop");
	//
	ModifyStyle(7, 0, TMT_DIBDATA);
	ModifyStyle(8, 0, TMT_DIBDATA);


	SetCurrentTheme(L"Header");
	//
	ModifyStyle(1, 0, TMT_DIBDATA);


	SetCurrentTheme(L"PAUSE");
	//
	for (j = 1; j <= 7; j++)
	{
		ModifyStyle(1, 0, j);
	}


	SetCurrentTheme(L"Tab");
	//
	for (i = 1; i <= 8; i++)
	{
		ModifyStyle(i, 1, TMT_DIBDATA);
	}


	SetCurrentTheme(VSCLASS_MONTHCAL); // Explorer / Legacy Shell Date Picker
	//
	for (i = 1; i <= 4; i++)
	{
		ModifyStyle(i, 0, TMT_DIBDATA);
		ModifyStyle(i, 1, TMT_DIBDATA);
	}
	for (j = 1; j <= 6; j++)
	{
		ModifyStyle(MC_GRIDCELLBACKGROUND, j, TMT_DIBDATA);
	}


	SetCurrentTheme(L"DatePicker");
	//
	for (i = 1; i <= 2; i++)
	{
		for (j = 0; j <= 1; j++)
		{
			ModifyStyle(i, j, 1);
			ModifyStyle(i, j, TMT_DIBDATA);
		}
	}


	/////////////////////////////////////////////////////
	SetCurrentTheme(L"Rebar");
	//
	ModifyStyle(6, 0, TMT_DIBDATA);
	for (i = 4; i <= 6; i++) {
		ModifyStyle(i, 1, TMT_DIBDATA);
	}


	SetCurrentTheme(L"Navbar::Rebar");
	//
	ModifyStyle(6, 0, TMT_DIBDATA);
	ModifyStyle(6, 1, TMT_DIBDATA);


	SetCurrentTheme(L"InactiveNavbar::Rebar");
	//
	ModifyStyle(6, 0, TMT_DIBDATA);
	ModifyStyle(6, 1, TMT_DIBDATA);
	/////////////////////////////////////////////////////


	SetCurrentTheme(L"Desktop::ListView");
	//
	for (j = 0; j <= 9; j++)
	{
		ModifyStyle(1, j, TMT_DIBDATA); // Desktop icons
	}

	/////////////////////////////////////////////////////
	SetCurrentTheme(L"TreeView");
	//
	for (i = 0; i <= 10; i++)
	{
		for (j = 0; j <= 10; j++)
		{
			for (k = 0; k <= 10; k++)
			{
				ModifyStyle(i, j, k);
			}
		}
	}


	SetCurrentTheme(L"Navigation");
	//
	for (i = 0; i <= 10; i++)
	{
		for (j = 0; j <= 10; j++)
		{
			for (k = 0; k <= 10; k++)
			{
				ModifyStyle(i, j, k);
			}
		}
	}
	/////////////////////////////////////////////////////


	/////////////////////////////////////////////////////
	SetCurrentTheme(L"CopyClose");
	//
	for (j = 1; j <= 7; j++)
	{
		for (k = 1; k <= 7; k++)
		{
			ModifyStyle(1, j, k);
		}
	}


	SetCurrentTheme(L"SearchBox");
	//
	for (j = 1; j <= 7; j++)
	{
		for (k = 1; k <= 7; k++)
		{
			ModifyStyle(2, j, k);
		}
	}


	SetCurrentTheme(L"SearchBoxComposited::SearchBox");
	//
	for (j = 1; j <= 7; j++)
	{
		for (k = 1; k <= 7; k++)
		{
			ModifyStyle(2, j, k);
		}
	}


	SetCurrentTheme(L"SearchButton::Toolbar");
	//
	for (j = 1; j <= 7; j++)
	{
		for (k = 1; k <= 7; k++)
		{
			ModifyStyle(3, j, k);
			ModifyStyle(4, j, k);
		}
	}
	/////////////////////////////////////////////////////


	SetCurrentTheme(L"TaskbandExtendedUI");	// Taskbar Thumbnail Media Controls
	//
	for (i = 6; i <= 9; i++)
	{
		ModifyStyle(i, 0, TMT_DIBDATA);
		ModifyStyle(i, 1, TMT_DIBDATA);
	}

	if (includeMenus)
	{
		SetCurrentTheme(L"Menu");
		//
		ModifyStyle(14, 0, TMT_DIBDATA);
		ModifyStyle(13, 0, TMT_DIBDATA);
		ModifyStyle(12, 0, TMT_DIBDATA);
		ModifyStyle(8, 0, TMT_DIBDATA);
		ModifyStyle(7, 0, TMT_DIBDATA);

		// Menu Checkbox
		for (j = 0; j <= 7; j++)
		{
			for (k = 0; k <= 7; k++)
			{
				ModifyStyle(11, j, k);
			}
		}
	}

	/** Tweaks for legacy components **/

	SetCurrentTheme(L"Communications::Rebar");
	//
	ModifyStyle(6, 0, TMT_DIBDATA);


	SetCurrentTheme(L"StartPanel");
	//
	ModifyStyle(1, 1, TMT_DIBDATA);


	SetCurrentTheme(L"StartMenu::Toolbar");
	//
	ModifyStyle(10, 1, TMT_DIBDATA);
	ModifyStyle(12, 1, TMT_DIBDATA);


	/////////////////////////////////////////////////////
	SetCurrentTheme(L"StartPanelPriv");
	//
	for (i = 1; i <= 38; i++)
	{
		ModifyStyle(i, 0, TMT_DIBDATA);
	}


	SetCurrentTheme(L"StartPanelComposited::StartPanelPriv");
	//
	for (i = 1; i <= 38; i++)
	{
		ModifyStyle(i, 0, TMT_DIBDATA);
	}
	/////////////////////////////////////////////////////
	FindDarkBitmaps(result, dpi);
	if (includeProgress)
		FindProgressBitmaps(result, dpi);
	return result;
}
