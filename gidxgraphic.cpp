// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#define NOMINMAX
#include "gidxgraphic.h"

#include <algorithm>
#include <iterator>

using namespace gdx;
using Microsoft::WRL::ComPtr;

namespace
{
	// Entspricht GXSYSTEMMEMORY, GXVIDEOMEMORY, GXTEXTURE, GXCLIPPING, GXCOLORKEY und GXADD in gidx.h
	constexpr int kSystemMemory = 0;
	constexpr int kVideoMemory  = 1;
	constexpr int kTexture      = 2;
	constexpr int kClipping     = 1;
	constexpr int kColorKey     = 2;
	constexpr int kAdd          = 4;

	constexpr DWORD kWindowStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;

	DDSURFACEDESC2 MakeSurfaceDesc()
	{
		DDSURFACEDESC2 desc{};
		desc.dwSize = sizeof(desc);
		return desc;
	}

	int CountBits(unsigned long value)
	{
		int count = 0;
		for (; value != 0; value &= value - 1)
			++count;
		return count;
	}

	// Linke obere Ecke des Einzelbildes (ab 1 gezählt) im Bildstreifen
	POINT FrameOrigin(const IMG& image, int frame)
	{
		const int index = std::clamp(frame, 1, static_cast<int>(image.frame)) - 1;
		const int row   = static_cast<int>(image.reihe);
		return { (index % row) * image.width, (index / row) * image.height };
	}

	bool IsSolid(const IMG& image, int x, int y)
	{
		if (x < 0 || y < 0 || x >= image.imageWidth || y >= image.imageHeight)
			return false;
		return image.mask.empty() || image.mask[static_cast<size_t>(y) * image.imageWidth + x] != 0;
	}
}

//
// Farbkanäle
//
void CGidxGraphic::Channel::Set(unsigned long channelMask)
{
	mask  = channelMask;
	bits  = CountBits(channelMask);
	shift = 0;
	while (channelMask != 0 && !(channelMask & 1))
	{
		channelMask >>= 1;
		++shift;
	}
}

unsigned long CGidxGraphic::Channel::Make(unsigned int value) const
{
	return ((std::min(value, 255u) >> (8 - bits)) << shift) & mask;
}

int CGidxGraphic::Channel::Get(unsigned long color) const
{
	return static_cast<int>(((color & mask) >> shift) << (8 - bits));
}

//
// Start und Ende
//
CGidxGraphic::~CGidxGraphic()
{
	ShutDown();
	for (HFONT font : m_fonts)
		DeleteObject(font);
}

// Gibt alle DirectX-Objekte frei. Die Bilder selbst bleiben für Restore() erhalten.
void CGidxGraphic::ShutDown()
{
	m_pixels = nullptr;
	for (auto& image : m_images)
		image->img.Reset();

	m_device.Reset();
	m_direct3D.Reset();
	m_back.Reset();
	m_primary.Reset();
	m_draw.Reset();
}

int CGidxGraphic::Graphic(int width, int height, int bpp, int mode)
{
	ShutDown();

	m_mode   = mode;
	m_width  = width;
	m_height = height;

	int result;
	if (m_mode == 0)
	{
		m_bpp  = bpp == 32 ? 32 : 16;
		result = InitFullscreen();
	}
	else
		result = InitWindowed();

	if (result == 0)
		result = InitDirect3D();
	if (result == 0)
		Restore();
	return result;
}

int CGidxGraphic::InitFullscreen()
{
	SetWindowLong(m_hwnd, GWL_STYLE, WS_POPUP);
	ShowWindow(m_hwnd, SW_SHOWNORMAL);
	UpdateWindow(m_hwnd);

	if (FAILED(DirectDrawCreateEx(nullptr, reinterpret_cast<void**>(m_draw.GetAddressOf()), IID_IDirectDraw7, nullptr)))
		return 1;
	if (FAILED(m_draw->SetCooperativeLevel(m_hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN)))
		return 2;
	if (FAILED(m_draw->SetDisplayMode(m_width, m_height, m_bpp, 0, 0)))
		return 3;

	DDSURFACEDESC2 desc = MakeSurfaceDesc();
	desc.dwFlags           = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
	desc.ddsCaps.dwCaps    = DDSCAPS_3DDEVICE | DDSCAPS_FLIP | DDSCAPS_COMPLEX | DDSCAPS_PRIMARYSURFACE | DDSCAPS_VIDEOMEMORY;
	desc.dwBackBufferCount = 2;
	if (FAILED(m_draw->CreateSurface(&desc, &m_primary, nullptr)))
		return 4;

	DDSCAPS2 caps{};
	caps.dwCaps = DDSCAPS_BACKBUFFER;
	if (FAILED(m_primary->GetAttachedSurface(&caps, &m_back)))
		return 5;

	return ReadDisplayFormat() ? 0 : 6;
}

int CGidxGraphic::InitWindowed()
{
	RECT rect{0, 0, m_width, m_height};
	AdjustWindowRect(&rect, kWindowStyle, FALSE);
	const int width  = rect.right - rect.left;
	const int height = rect.bottom - rect.top;

	SetWindowLong(m_hwnd, GWL_STYLE, kWindowStyle);
	SetWindowPos(m_hwnd, nullptr,
				 (GetSystemMetrics(SM_CXSCREEN) - width) / 2,
				 (GetSystemMetrics(SM_CYSCREEN) - height) / 2,
				 width, height, SWP_NOZORDER | SWP_FRAMECHANGED);
	ShowWindow(m_hwnd, SW_SHOWNORMAL);
	UpdateWindow(m_hwnd);

	if (FAILED(DirectDrawCreateEx(nullptr, reinterpret_cast<void**>(m_draw.GetAddressOf()), IID_IDirectDraw7, nullptr)))
		return 1;
	if (FAILED(m_draw->SetCooperativeLevel(m_hwnd, DDSCL_NORMAL)))
		return 2;

	DDSURFACEDESC2 desc = MakeSurfaceDesc();
	desc.dwFlags        = DDSD_CAPS;
	desc.ddsCaps.dwCaps = DDSCAPS_3DDEVICE | DDSCAPS_PRIMARYSURFACE | DDSCAPS_VIDEOMEMORY;
	if (FAILED(m_draw->CreateSurface(&desc, &m_primary, nullptr)))
		return 4;

	ComPtr<IDirectDrawClipper> clipper;
	if (FAILED(m_draw->CreateClipper(0, &clipper, nullptr)))
		return 7;
	if (FAILED(clipper->SetHWnd(0, m_hwnd)))
		return 8;
	if (FAILED(m_primary->SetClipper(clipper.Get())))
		return 9;

	desc = MakeSurfaceDesc();
	desc.dwFlags        = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
	desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE | DDSCAPS_VIDEOMEMORY;
	desc.dwWidth        = m_width;
	desc.dwHeight       = m_height;
	if (FAILED(m_draw->CreateSurface(&desc, &m_back, nullptr)))
		return 5;

	if (!ReadDisplayFormat())
		return 6;
	return m_bpp == 16 || m_bpp == 32 ? 0 : 12;
}

bool CGidxGraphic::ReadDisplayFormat()
{
	DDSURFACEDESC2 desc = MakeSurfaceDesc();
	if (FAILED(m_draw->GetDisplayMode(&desc)))
		return false;

	m_bpp = static_cast<int>(desc.ddpfPixelFormat.dwRGBBitCount);
	m_red.Set(desc.ddpfPixelFormat.dwRBitMask);
	m_green.Set(desc.ddpfPixelFormat.dwGBitMask);
	m_blue.Set(desc.ddpfPixelFormat.dwBBitMask);
	m_color = MakeColor(m_r, m_g, m_b);
	return true;
}

int CGidxGraphic::InitDirect3D()
{
	if (FAILED(m_draw->QueryInterface(IID_IDirect3D7, reinterpret_cast<void**>(m_direct3D.GetAddressOf()))))
		return 10;

	// Vom schnellsten zum langsamsten Gerät
	const GUID devices[] = { IID_IDirect3DTnLHalDevice, IID_IDirect3DHALDevice, IID_IDirect3DMMXDevice, IID_IDirect3DRGBDevice };
	const bool created = std::any_of(std::begin(devices), std::end(devices), [this](const GUID& id) {
		return SUCCEEDED(m_direct3D->CreateDevice(id, m_back.Get(), &m_device));
	});
	if (!created)
		return 11;

	D3DVIEWPORT7 viewport{};
	viewport.dwWidth  = m_width;
	viewport.dwHeight = m_height;
	viewport.dvMaxZ   = 1.0f;
	m_device->SetViewport(&viewport);

	m_device->SetRenderState(D3DRENDERSTATE_ZENABLE,          FALSE);
	m_device->SetRenderState(D3DRENDERSTATE_COLORKEYENABLE,   TRUE);
	m_device->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
	m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND,         D3DBLEND_SRCALPHA);
	// Deckkraft = Alpha der Textur mal Alpha der Eckpunkte
	m_device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
	return 0;
}

// Legt nach einem Neustart von DirectX alle Bilder wieder an. Was mit setpixel()
// gezeichnet wurde, ist verloren.
void CGidxGraphic::Restore()
{
	for (auto& image : m_images)
	{
		switch (image->origin)
		{
		case ImageOrigin::File:
			LoadBitmap(*image);
			break;
		case ImageOrigin::User:
			CreateSurface(*image, image->imageWidth, image->imageHeight, image->memtype);
			break;
		case ImageOrigin::BackBuffer:
			image->img = m_back;
			break;
		case ImageOrigin::None:
			break;
		}
	}

	// Erst jetzt kopieren, damit jede Quelle schon da ist
	for (auto& image : m_images)
		if (image->source != nullptr)
			CopySurface(*image);

	for (auto& image : m_images)
	{
		if (!image->usecolorkey)
			continue;
		ApplyColorKey(*image);
		if (image->origin == ImageOrigin::File)
			BuildMask(*image);
	}
}

int CGidxGraphic::Flip(unsigned long flag)
{
	if (!m_primary || !m_back)
		return 1;

	const auto show = [this](unsigned long flipFlag) {
		if (m_mode == 0)
			return m_primary->Flip(nullptr, flipFlag);

		RECT source{0, 0, m_width, m_height};
		RECT dest{};
		GetClientRect(m_hwnd, &dest);
		MapWindowPoints(m_hwnd, nullptr, reinterpret_cast<POINT*>(&dest), 2);
		return m_primary->Blt(&dest, m_back.Get(), &source, DDBLT_WAIT, nullptr);
	};

	const HRESULT result = show(flag);
	if (SUCCEEDED(result))
		return 0;

	if (result == DDERR_SURFACELOST)
	{
		// Mit der Anzeige geht auch der Inhalt der Bilder verloren
		if (FAILED(m_draw->RestoreAllSurfaces()))
			return 1;
		Restore();
	}
	return SUCCEEDED(show(DDFLIP_WAIT)) ? 0 : 2;
}

//
// Bilder
//
LPIMAGE CGidxGraphic::NewImage()
{
	m_images.push_back(std::make_unique<IMG>());
	return m_images.back().get();
}

void CGidxGraphic::FreeImage(LPIMAGE image)
{
	for (auto& other : m_images)
		if (other->source == image)
			other->source = nullptr;

	m_images.erase(std::remove_if(m_images.begin(), m_images.end(),
		[image](const std::unique_ptr<IMG>& entry) { return entry.get() == image; }), m_images.end());
}

bool CGidxGraphic::CreateSurface(IMG& image, int width, int height, int memtype)
{
	image.img.Reset();
	if (!m_draw || width <= 0 || height <= 0)
		return false;

	DDSURFACEDESC2 desc = MakeSurfaceDesc();
	desc.dwFlags  = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
	desc.dwWidth  = width;
	desc.dwHeight = height;

	if (memtype == kTexture)
	{
		D3DDEVICEDESC7 device{};
		if (!m_device || FAILED(m_device->GetCaps(&device)))
			return false;

		desc.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
		if (device.deviceGUID == IID_IDirect3DHALDevice || device.deviceGUID == IID_IDirect3DTnLHalDevice)
			desc.ddsCaps.dwCaps2 = DDSCAPS2_TEXTUREMANAGE;
		else
			desc.ddsCaps.dwCaps |= DDSCAPS_SYSTEMMEMORY;

		const DWORD caps = device.dpcTriCaps.dwTextureCaps;
		if (caps & D3DPTEXTURECAPS_POW2)
		{
			const auto powerOfTwo = [](int size) {
				DWORD result = 1;
				while (result < static_cast<DWORD>(size))
					result <<= 1;
				return result;
			};
			desc.dwWidth  = powerOfTwo(width);
			desc.dwHeight = powerOfTwo(height);
		}
		if (caps & D3DPTEXTURECAPS_SQUAREONLY)
			desc.dwWidth = desc.dwHeight = std::max(desc.dwWidth, desc.dwHeight);
	}
	else
		desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | (memtype == kVideoMemory ? DDSCAPS_VIDEOMEMORY : DDSCAPS_SYSTEMMEMORY);

	if (FAILED(m_draw->CreateSurface(&desc, &image.img, nullptr)))
		return false;

	image.imageWidth    = width;
	image.imageHeight   = height;
	image.surfaceWidth  = static_cast<int>(desc.dwWidth);
	image.surfaceHeight = static_cast<int>(desc.dwHeight);
	image.memtype       = memtype;
	image.istextur      = memtype == kTexture;
	return true;
}

int CGidxGraphic::CreateImage(LPIMAGE image, int width, int height, int memtype)
{
	if (!CreateSurface(*image, width, height, memtype))
		return 1;
	image->origin = ImageOrigin::User;
	image->width  = width;
	image->height = height;
	return 0;
}

int CGidxGraphic::LoadImg(const wchar_t* filename, LPIMAGE image, int memtype)
{
	image->filename = filename;
	image->memtype  = memtype;

	const int result = LoadBitmap(*image);
	if (result == 0)
	{
		image->origin = ImageOrigin::File;
		image->width  = image->imageWidth;
		image->height = image->imageHeight;
	}
	return result;
}

int CGidxGraphic::LoadBitmap(IMG& image)
{
	const HBITMAP file = static_cast<HBITMAP>(LoadImageW(nullptr, image.filename.c_str(), IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION));
	if (file == nullptr)
		return 1;

	BITMAP bitmap{};
	GetObject(file, sizeof(bitmap), &bitmap);

	int result = 2;
	HDC dest = nullptr;
	if (CreateSurface(image, bitmap.bmWidth, bitmap.bmHeight, image.memtype) && SUCCEEDED(image.img->GetDC(&dest)))
	{
		const HDC source = CreateCompatibleDC(dest);
		const HGDIOBJ previous = SelectObject(source, file);
		BitBlt(dest, 0, 0, bitmap.bmWidth, bitmap.bmHeight, source, 0, 0, SRCCOPY);
		SelectObject(source, previous);
		DeleteDC(source);
		image.img->ReleaseDC(dest);
		result = 0;
	}
	DeleteObject(file);
	return result;
}

int CGidxGraphic::CopyRect(int x, int y, int width, int height, int x2, int y2, LPIMAGE source, LPIMAGE dest)
{
	if (source == nullptr || dest == nullptr)
		return 1;
	dest->source     = source;
	dest->sourceRect = { x, y, x + width, y + height };
	dest->x          = x2;
	dest->y          = y2;
	return CopySurface(*dest);
}

int CGidxGraphic::CopySurface(IMG& dest)
{
	if (!dest.img || !dest.source->img)
		return 1;
	return SUCCEEDED(dest.img->BltFast(dest.x, dest.y, dest.source->img.Get(), &dest.sourceRect, DDBLTFAST_WAIT)) ? 0 : 1;
}

LPIMAGE CGidxGraphic::GetBackBuffer()
{
	const auto found = std::find_if(m_images.begin(), m_images.end(),
		[](const std::unique_ptr<IMG>& entry) { return entry->origin == ImageOrigin::BackBuffer; });
	IMG* image = found != m_images.end() ? found->get() : NewImage();

	image->img    = m_back;
	image->origin = ImageOrigin::BackBuffer;
	image->width  = image->imageWidth  = image->surfaceWidth  = m_width;
	image->height = image->imageHeight = image->surfaceHeight = m_height;
	return image;
}

void CGidxGraphic::ColorKey(LPIMAGE image, unsigned int r, unsigned int g, unsigned int b)
{
	image->usecolorkey = true;
	image->r = r;
	image->g = g;
	image->b = b;
	ApplyColorKey(*image);
	BuildMask(*image);
}

void CGidxGraphic::ApplyColorKey(IMG& image)
{
	if (!image.img)
		return;
	DDCOLORKEY key{};
	key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = MakeColor(image.r, image.g, image.b);
	image.img->SetColorKey(DDCKEY_SRCBLT, &key);
}

// Merkt sich für die Kollision, welche Pixel nicht die Farbe des Colorkeys haben.
void CGidxGraphic::BuildMask(IMG& image)
{
	image.mask.clear();
	if (LockBuffer(&image) != 0)
		return;

	const unsigned long rgb = m_red.mask | m_green.mask | m_blue.mask;
	const unsigned long key = MakeColor(image.r, image.g, image.b);
	image.mask.reserve(static_cast<size_t>(image.imageWidth) * image.imageHeight);
	for (int y = 0; y < image.imageHeight; ++y)
		for (int x = 0; x < image.imageWidth; ++x)
			image.mask.push_back((GetPixel(x, y) & rgb) != key);
	UnlockBuffer(&image);
}

// Rückgabe: GXRGB555, GXRGB565, GXRGB16, GXRGB24 oder GXRGB32
int CGidxGraphic::GetMode(LPIMAGE image) const
{
	if (image == nullptr || !image->img)
		return 0;

	DDSURFACEDESC2 desc = MakeSurfaceDesc();
	image->img->GetSurfaceDesc(&desc);
	const DDPIXELFORMAT& format = desc.ddpfPixelFormat;
	switch (format.dwRGBBitCount)
	{
	case 16:
	{
		const int r = CountBits(format.dwRBitMask);
		const int g = CountBits(format.dwGBitMask);
		const int b = CountBits(format.dwBBitMask);
		if (r == 5 && g == 5 && b == 5) return 0;
		if (r == 5 && g == 6 && b == 5) return 1;
		return 2;
	}
	case 24: return 3;
	case 32: return 4;
	default: return 0;
	}
}

//
// Zeichnen
//
int CGidxGraphic::Cls()
{
	if (!m_back)
		return 1;
	DDBLTFX effect{};
	effect.dwSize      = sizeof(effect);
	effect.dwFillColor = m_color;
	return SUCCEEDED(m_back->Blt(nullptr, nullptr, nullptr, DDBLT_COLORFILL | DDBLT_WAIT, &effect)) ? 0 : 1;
}

int CGidxGraphic::DrawImage(int x, int y, LPIMAGE image, int flag, unsigned char alpha)
{
	if (image == nullptr)
		return 0;
	return DrawRect(x, y, image, 0, 0, image->imageWidth, image->imageHeight, flag, alpha);
}

int CGidxGraphic::DrawRect(int x, int y, LPIMAGE image, int sx, int sy, int width, int height, int flag, unsigned char alpha)
{
	if (image == nullptr || !image->img || !m_back)
		return 1;
	if (image->istextur)
		return DrawTexture(x, y, *image, sx, sy, width, height, flag, alpha);
	return Blit(x, y, *image, RECT{ sx, sy, sx + width, sy + height }, flag);
}

int CGidxGraphic::DrawTexture(int x, int y, IMG& image, int sx, int sy, int width, int height, int flag, unsigned char alpha)
{
	const float left   = static_cast<float>(x);
	const float top    = static_cast<float>(y);
	const float right  = static_cast<float>(x + width);
	const float bottom = static_cast<float>(y + height);
	const float u1 = static_cast<float>(sx) / image.surfaceWidth;
	const float v1 = static_cast<float>(sy) / image.surfaceHeight;
	const float u2 = static_cast<float>(sx + width) / image.surfaceWidth;
	const float v2 = static_cast<float>(sy + height) / image.surfaceHeight;
	const D3DCOLOR color = RGBA_MAKE(255, 255, 255, alpha);

	const auto corner = [color](float px, float py, float u, float v) {
		D3DTLVERTEX vertex{};
		vertex.sx    = px;
		vertex.sy    = py;
		vertex.rhw   = 1.0f;
		vertex.color = color;
		vertex.tu    = u;
		vertex.tv    = v;
		return vertex;
	};
	D3DTLVERTEX square[4] = {
		corner(left,  top,    u1, v1),
		corner(right, top,    u2, v1),
		corner(left,  bottom, u1, v2),
		corner(right, bottom, u2, v2)
	};

	m_device->SetTexture(0, image.img.Get());
	m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, flag & kAdd ? D3DBLEND_ONE : D3DBLEND_INVSRCALPHA);
	if (FAILED(m_device->BeginScene()))
		return 1;
	const HRESULT result = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, square, 4, 0);
	m_device->EndScene();
	return SUCCEEDED(result) ? 0 : 1;
}

int CGidxGraphic::Blit(int x, int y, IMG& image, RECT source, int flag)
{
	if (flag & kClipping)
	{
		if (x < 0)
		{
			source.left -= x;
			x = 0;
		}
		if (y < 0)
		{
			source.top -= y;
			y = 0;
		}
		source.right  = std::min<LONG>(source.right,  source.left + m_width  - x);
		source.bottom = std::min<LONG>(source.bottom, source.top  + m_height - y);
		if (source.left >= source.right || source.top >= source.bottom)
			return 0;	// ganz außerhalb des Bildschirms
	}

	DWORD mode = DDBLTFAST_WAIT;
	if (flag & kColorKey)
		mode |= DDBLTFAST_SRCCOLORKEY;
	return SUCCEEDED(m_back->BltFast(x, y, image.img.Get(), &source, mode)) ? 0 : 1;
}

//
// Schrift
//
HFONT CGidxGraphic::CreateFont(int height, int width, int weight, const wchar_t* face)
{
	const HFONT font = ::CreateFontW(height, width, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
		OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, face);
	if (font != nullptr)
		m_fonts.push_back(font);
	return font;
}

void CGidxGraphic::Print(int x, int y, const wchar_t* text)
{
	HDC hdc = nullptr;
	if (!m_back || FAILED(m_back->GetDC(&hdc)))
		return;

	const HGDIOBJ previous = m_font != nullptr ? SelectObject(hdc, m_font) : nullptr;
	SetBkMode(hdc, TRANSPARENT);
	SetTextColor(hdc, m_fontcolor);
	TextOutW(hdc, x, y, text, lstrlenW(text));
	if (previous != nullptr)
		SelectObject(hdc, previous);
	m_back->ReleaseDC(hdc);
}

//
// Farben und Pixel
//
unsigned long CGidxGraphic::MakeColor(unsigned int r, unsigned int g, unsigned int b) const
{
	return m_red.Make(r) | m_green.Make(g) | m_blue.Make(b);
}

unsigned long CGidxGraphic::Color(unsigned int r, unsigned int g, unsigned int b)
{
	m_r = r;
	m_g = g;
	m_b = b;
	m_color = MakeColor(r, g, b);
	return m_color;
}

int CGidxGraphic::LockBuffer(LPIMAGE image)
{
	m_pixels = nullptr;
	if (image == nullptr || !image->img)
		return 1;

	DDSURFACEDESC2 desc = MakeSurfaceDesc();
	if (FAILED(image->img->Lock(nullptr, &desc, DDLOCK_SURFACEMEMORYPTR | DDLOCK_WAIT, nullptr)))
		return 1;

	m_pixelBytes = static_cast<int>(desc.ddpfPixelFormat.dwRGBBitCount / 8);
	if (m_pixelBytes != 2 && m_pixelBytes != 4)
	{
		image->img->Unlock(nullptr);
		return 1;
	}
	m_pixels     = static_cast<unsigned char*>(desc.lpSurface);
	m_pitch      = desc.lPitch;
	m_lockWidth  = image->imageWidth;
	m_lockHeight = image->imageHeight;
	return 0;
}

int CGidxGraphic::UnlockBuffer(LPIMAGE image)
{
	m_pixels = nullptr;
	if (image == nullptr || !image->img)
		return 1;
	return SUCCEEDED(image->img->Unlock(nullptr)) ? 0 : 1;
}

void CGidxGraphic::SetPixel(int x, int y)
{
	if (m_pixels == nullptr || x < 0 || y < 0 || x >= m_lockWidth || y >= m_lockHeight)
		return;
	unsigned char* pixel = m_pixels + y * m_pitch + x * m_pixelBytes;
	if (m_pixelBytes == 2)
		*reinterpret_cast<USHORT*>(pixel) = static_cast<USHORT>(m_color);
	else
		*reinterpret_cast<ULONG*>(pixel) = m_color;
}

unsigned long CGidxGraphic::GetPixel(int x, int y) const
{
	if (m_pixels == nullptr || x < 0 || y < 0 || x >= m_lockWidth || y >= m_lockHeight)
		return 0;
	const unsigned char* pixel = m_pixels + y * m_pitch + x * m_pixelBytes;
	if (m_pixelBytes == 2)
		return *reinterpret_cast<const USHORT*>(pixel);
	return *reinterpret_cast<const ULONG*>(pixel);
}

//
// Kollision
//
bool CGidxGraphic::CollisionRect(int x1, int y1, const IMG* img1, int x2, int y2, const IMG* img2) const
{
	return img1 != nullptr && img2 != nullptr &&
		x1 < x2 + img2->width  && x2 < x1 + img1->width &&
		y1 < y2 + img2->height && y2 < y1 + img1->height;
}

bool CGidxGraphic::Collision(int x1, int y1, const IMG* img1, int frame1,
							 int x2, int y2, const IMG* img2, int frame2) const
{
	if (!CollisionRect(x1, y1, img1, x2, y2, img2))
		return false;
	if (img1->mask.empty() && img2->mask.empty())
		return true;

	const POINT origin1 = FrameOrigin(*img1, frame1);
	const POINT origin2 = FrameOrigin(*img2, frame2);
	const int right  = std::min(x1 + img1->width,  x2 + img2->width);
	const int bottom = std::min(y1 + img1->height, y2 + img2->height);
	for (int y = std::max(y1, y2); y < bottom; ++y)
		for (int x = std::max(x1, x2); x < right; ++x)
			if (IsSolid(*img1, x - x1 + origin1.x, y - y1 + origin1.y) &&
				IsSolid(*img2, x - x2 + origin2.x, y - y2 + origin2.y))
				return true;
	return false;
}
