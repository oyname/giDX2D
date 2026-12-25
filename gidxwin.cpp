// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "gidxwin.h"
#include "gidx.h"

#include <process.h>
#include <stdlib.h>

using namespace gdx;

// Das Programm des Anwenders
int main(int argc, char* argv[]);

namespace
{
	constexpr wchar_t kName[]  = L"giDX\u00B2";
	constexpr int     kSize    = 300;		// bis graphic() die richtige Größe setzt
	constexpr int     kIcon    = 101;		// Icon des Programms, falls es eines mitbringt
	constexpr DWORD   kEndWait = 5000;		// Millisekunden

	LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
	{
		switch (msg)
		{
		case WM_CLOSE:
			// Nur merken: iswindow() meldet es dem Programm, das sich dann selbst beendet
			if (pGraphic)
				pGraphic->CloseWindow();
			return 0;

		case WM_SETCURSOR:
			// Im Vollbild ist der Mauszeiger unsichtbar
			if (pGraphic && pGraphic->GetModus() == 0)
			{
				SetCursor(nullptr);
				return TRUE;
			}
			break;
		}
		return DefWindowProcW(hwnd, msg, wParam, lParam);
	}

	unsigned __stdcall RunMain(void* hwnd)
	{
		main(__argc, __argv);
		PostMessageW(static_cast<HWND>(hwnd), WM_QUIT, 0, 0);
		return 0;
	}

	int Fail(const wchar_t* part)
	{
		MessageBoxW(nullptr, part, L"giDX\u00B2 konnte nicht starten", MB_OK | MB_ICONERROR);
		return 1;
	}
}

CGidxWindow::~CGidxWindow()
{
	Destroy();
}

bool CGidxWindow::Create(HINSTANCE hinst)
{
	m_hinst = hinst;

	HICON icon = LoadIconW(hinst, MAKEINTRESOURCEW(kIcon));
	if (icon == nullptr)
		icon = LoadIconW(nullptr, IDI_APPLICATION);

	WNDCLASSEXW window{};
	window.cbSize        = sizeof(window);
	window.style         = CS_HREDRAW | CS_VREDRAW;
	window.lpfnWndProc   = WindowProc;
	window.hInstance     = hinst;
	window.hIcon         = icon;
	window.hIconSm       = icon;
	window.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
	window.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
	window.lpszClassName = kName;
	if (!RegisterClassExW(&window))
		return false;

	m_hwnd = CreateWindowExW(0, kName, kName, WS_SYSMENU | WS_MINIMIZEBOX,
							 (GetSystemMetrics(SM_CXSCREEN) - kSize) / 2,
							 (GetSystemMetrics(SM_CYSCREEN) - kSize) / 2,
							 kSize, kSize, nullptr, nullptr, hinst, nullptr);
	if (m_hwnd == nullptr)
		return false;

	ShowWindow(m_hwnd, SW_SHOW);
	UpdateWindow(m_hwnd);
	SetFocus(m_hwnd);
	return true;
}

void CGidxWindow::Destroy()
{
	if (m_hwnd == nullptr)
		return;
	DestroyWindow(m_hwnd);
	UnregisterClassW(kName, m_hinst);
	m_hwnd = nullptr;
}

/*
	Einsprung von Windows. Das Fenster läuft in diesem Thread, main() in einem
	eigenen. So darf main() in einer Schleife zeichnen, ohne dass das Fenster hängt.
*/
int APIENTRY WinMain(HINSTANCE hinst, HINSTANCE, LPSTR, int)
{
	CGidxWindow window;
	if (!window.Create(hinst))
		return Fail(L"Das Fenster l\u00E4sst sich nicht erstellen.");

	pGraphic = std::make_unique<CGidxGraphic>();
	pInput   = std::make_unique<CGidxInput>();
	pSound   = std::make_unique<CGidxSound>();
	pGraphic->Init(window.GetHWND());
	pInput->Init(hinst, window.GetHWND());
	pSound->Init(window.GetHWND());
	pSound->InitSound();		// ohne Soundkarte läuft das Programm stumm weiter

	const HANDLE thread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, RunMain, window.GetHWND(), 0, nullptr));
	if (thread == nullptr)
		return Fail(L"main() l\u00E4sst sich nicht starten.");

	MSG msg{};
	while (GetMessageW(&msg, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	// GXRETURN beendet die Schleife kurz bevor main() ganz fertig ist
	WaitForSingleObject(thread, kEndWait);
	CloseHandle(thread);

	pGraphic.reset();
	pInput.reset();
	pSound.reset();
	return static_cast<int>(msg.wParam);
}
