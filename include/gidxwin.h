// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/**********************************************************
	gidxwin.h - Header-Datei
-----------------------------------------------------------
	begin			: 3.10.2004
	last changed		: 25.12.2026
**********************************************************/
#ifndef GIDXWIN_H
#define GIDXWIN_H

#include <windows.h>

namespace gdx
{
	// Das Fenster der Anwendung. Es gehört dem Thread, der Create() aufruft.
	class CGidxWindow
	{
	public:
		CGidxWindow() = default;
		~CGidxWindow();
		CGidxWindow(const CGidxWindow&) = delete;
		CGidxWindow& operator=(const CGidxWindow&) = delete;

		bool Create(HINSTANCE hinst);
		void Destroy();
		HWND GetHWND() const { return m_hwnd; }

	private:
		HINSTANCE	m_hinst = nullptr;
		HWND		m_hwnd  = nullptr;
	};
}

#endif//GIDXWIN_H
