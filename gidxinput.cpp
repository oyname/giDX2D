// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#define NOMINMAX
#include "gidxinput.h"

#include <algorithm>

using namespace gdx;
using Microsoft::WRL::ComPtr;

namespace
{
	HRESULT CreateDirectInput7(HINSTANCE hinst, IDirectInput7** input)
	{
		using CreateFunction = HRESULT(WINAPI*)(HINSTANCE, DWORD, REFIID, void**, IUnknown*);
		static const HMODULE library = LoadLibraryExW(L"dinput.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
		if (library == nullptr)
			return E_FAIL;
		const auto create = reinterpret_cast<CreateFunction>(GetProcAddress(library, "DirectInputCreateEx"));
		if (create == nullptr)
			return E_FAIL;
		return create(hinst, DIRECTINPUT_VERSION, IID_IDirectInput7, reinterpret_cast<void**>(input), nullptr);
	}
}

CGidxInput::~CGidxInput()
{
	ShutDown();
}

void CGidxInput::ShutDown()
{
	if (m_keyboard)
		m_keyboard->Unacquire();
	if (m_mouseDevice)
		m_mouseDevice->Unacquire();
	m_keyboard.Reset();
	m_mouseDevice.Reset();
	m_input.Reset();
	m_keys.fill(0);
	m_reported.fill(false);
	m_buttons.fill(false);
}

void CGidxInput::Init(HINSTANCE hinst, HWND hwnd)
{
	m_hinst = hinst;
	m_hwnd  = hwnd;
}

void CGidxInput::SetScreenXY(int width, int height)
{
	m_width  = width;
	m_height = height;
}

int CGidxInput::InitInput(int mode)
{
	ShutDown();
	m_mode = mode;

	if (FAILED(CreateDirectInput7(m_hinst, &m_input)))
		return 10;

	if (FAILED(m_input->CreateDeviceEx(GUID_SysKeyboard, IID_IDirectInputDevice7, reinterpret_cast<void**>(m_keyboard.GetAddressOf()), nullptr)))
		return 20;
	if (FAILED(m_keyboard->SetDataFormat(&c_dfDIKeyboard)))
		return 30;
	if (FAILED(m_keyboard->SetCooperativeLevel(m_hwnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE | DISCL_NOWINKEY)))
		return 201;
	m_keyboard->Acquire();

	if (FAILED(m_input->CreateDeviceEx(GUID_SysMouse, IID_IDirectInputDevice7, reinterpret_cast<void**>(m_mouseDevice.GetAddressOf()), nullptr)))
		return 4;
	if (FAILED(m_mouseDevice->SetDataFormat(&c_dfDIMouse)))
		return 5;
	if (FAILED(m_mouseDevice->SetCooperativeLevel(m_hwnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE)))
		return 6;
	m_mouseDevice->Acquire();

	if (m_mode != 0)
		SetCursorPos(GetSystemMetrics(SM_CXSCREEN) / 2, GetSystemMetrics(SM_CYSCREEN) / 2);
	return 0;
}

//
// Tastatur
//
bool CGidxInput::Statkey()
{
	if (!m_keyboard)
		return false;

	HRESULT result = m_keyboard->GetDeviceState(kKeys, m_keys.data());
	if (FAILED(result) && SUCCEEDED(m_keyboard->Acquire()))
		result = m_keyboard->GetDeviceState(kKeys, m_keys.data());
	if (FAILED(result))
		m_keys.fill(0);		// Fenster nicht aktiv: keine Taste bleibt hängen

	for (int key = 0; key < kKeys; ++key)
		if (!KeyDown(key))
			m_reported[key] = false;
	return SUCCEEDED(result);
}

bool CGidxInput::KeyDown(int key) const
{
	return key >= 0 && key < kKeys && (m_keys[key] & 0x80) != 0;
}

// Meldet jeden Tastendruck genau einmal, für jede Taste getrennt.
bool CGidxInput::KeyHit(int key)
{
	if (!KeyDown(key) || m_reported[key])
		return false;
	m_reported[key] = true;
	return true;
}

// Wie bisher ohne ESC (1) und die Codes ab 237
bool CGidxInput::AnyKeyHit()
{
	for (int key = 2; key < 237; ++key)
		if (KeyHit(key))
			return true;
	return false;
}

//
// Maus
//
bool CGidxInput::Statmouse()
{
	if (!m_mouseDevice)
		return false;

	DIMOUSESTATE state{};
	HRESULT result = m_mouseDevice->GetDeviceState(sizeof(state), &state);
	if (FAILED(result) && SUCCEEDED(m_mouseDevice->Acquire()))
		result = m_mouseDevice->GetDeviceState(sizeof(state), &state);
	if (FAILED(result))
		state = {};

	m_buttons[0] = (state.rgbButtons[0] & 0x80) != 0;
	m_buttons[1] = (state.rgbButtons[1] & 0x80) != 0;

	if (m_mode == 0)
	{
		m_mouse.x = std::clamp<LONG>(m_mouse.x + state.lX, 0, std::max(m_width - 1, 0));
		m_mouse.y = std::clamp<LONG>(m_mouse.y + state.lY, 0, std::max(m_height - 1, 0));
	}
	else
	{
		GetCursorPos(&m_mouse);
		ScreenToClient(m_hwnd, &m_mouse);
	}
	return SUCCEEDED(result);
}

bool CGidxInput::MouseDown(int button) const
{
	return button >= 0 && button < static_cast<int>(m_buttons.size()) && m_buttons[button];
}
