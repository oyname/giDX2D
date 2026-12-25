// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/**********************************************************
	gidxinput.h - Header-Datei
-----------------------------------------------------------
	begin			: 9.10.2004
	last changed		: 25.12.2026
**********************************************************/
#ifndef GIDXINPUT_H
#define GIDXINPUT_H

#define DIRECTINPUT_VERSION  0x0700

// Das Windows-SDK enthält keine dinput.lib mehr. Die Datenformate stehen auch in
// dinput8.lib, DirectInput 7 selbst wird aus der dinput.dll von Windows geladen.
#pragma comment(lib,"dinput8.lib")
#pragma comment(lib,"dxguid.lib")

#include <windows.h>
#include <dinput.h>
#include <wrl/client.h>

#include <array>
#include <memory>

namespace gdx
{
	class CGidxInput
	{
	public:
		CGidxInput() = default;
		~CGidxInput();
		CGidxInput(const CGidxInput&) = delete;
		CGidxInput& operator=(const CGidxInput&) = delete;

		void Init(HINSTANCE hinst, HWND hwnd);
		int  InitInput(int mode);
		void ShutDown();
		void SetScreenXY(int width, int height);

		// Tastatur
		bool Statkey();
		bool KeyDown(int key) const;
		bool KeyHit(int key);
		bool AnyKeyHit();

		// Maus
		bool Statmouse();
		bool MouseDown(int button) const;
		int  GetMouseX() const { return m_mouse.x; }
		int  GetMouseY() const { return m_mouse.y; }

	private:
		static constexpr int kKeys = 256;

		HINSTANCE	m_hinst  = nullptr;
		HWND		m_hwnd   = nullptr;
		int			m_mode   = 0;		// 0 = Vollbild, sonst Fenster
		int			m_width  = 0;
		int			m_height = 0;

		Microsoft::WRL::ComPtr<IDirectInput7>		m_input;
		Microsoft::WRL::ComPtr<IDirectInputDevice7>	m_keyboard;
		Microsoft::WRL::ComPtr<IDirectInputDevice7>	m_mouseDevice;

		std::array<unsigned char, kKeys>	m_keys{};
		std::array<bool, kKeys>				m_reported{};	// Tastendruck schon gemeldet
		std::array<bool, 2>					m_buttons{};
		POINT								m_mouse{};
	};
	using LPGIDXINPUT = CGidxInput*;
}

extern std::unique_ptr<gdx::CGidxInput> pInput;

#endif//GIDXINPUT_H
