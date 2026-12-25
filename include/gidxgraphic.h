// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/**********************************************************
	gidxgraphic.h - Header-Datei
-----------------------------------------------------------
	begin			: 3.10.2004
	last changed		: 25.12.2026
**********************************************************/
#ifndef GIDXGRAPHIC_H
#define GIDXGRAPHIC_H

#define DIRECTDRAW_VERSION   0x0700

#pragma comment(lib,"dxguid.lib")
#pragma comment(lib,"ddraw.lib")
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"gdi32.lib")

#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include <wrl/client.h>

#include <atomic>
#include <memory>
#include <string>
#include <vector>

// Woher kommt der Inhalt eines Bildes? Danach richtet sich Restore().
enum class ImageOrigin
{
	None,
	File,
	User,
	BackBuffer
};

struct IMG
{
	Microsoft::WRL::ComPtr<IDirectDrawSurface7> img;

	// Größe des ganzen Bildes in Pixeln
	int				imageWidth  = 0;
	int				imageHeight = 0;

	// Größe der Surface. Bei Texturen kann sie größer als das Bild sein.
	int				surfaceWidth  = 0;
	int				surfaceHeight = 0;

	// Animation: Größe eines Einzelbildes, Anzahl und Bilder pro Zeile
	int				width  = 0;
	int				height = 0;
	unsigned int	frame  = 1;
	unsigned int	reihe  = 1;

	// Colorkey
	bool			usecolorkey = false;
	unsigned int	r = 0, g = 0, b = 0;

	// Kollision: ein Eintrag je Pixel, zeilenweise. Leer = ganz undurchsichtig.
	std::vector<unsigned char> mask;

	// Speicherverwaltung
	ImageOrigin		origin   = ImageOrigin::None;
	int				memtype  = 0;
	bool			istextur = false;
	std::wstring	filename;

	// Letzte Kopie in dieses Bild, damit Restore() sie wiederholen kann
	IMG*			source = nullptr;
	RECT			sourceRect{};
	int				x = 0;
	int				y = 0;
};
using LPIMAGE   = IMG*;
using LPLPIMAGE = IMG**;

namespace gdx
{
	class CGidxGraphic
	{
	public:
		CGidxGraphic() = default;
		~CGidxGraphic();
		CGidxGraphic(const CGidxGraphic&) = delete;
		CGidxGraphic& operator=(const CGidxGraphic&) = delete;

		void  Init(HWND hwnd) { m_hwnd = hwnd; }
		int   Graphic(int width, int height, int bpp, int mode);
		void  ShutDown();
		void  Restore();
		int   Flip(unsigned long flag);

		void  CloseWindow()       { m_close = true; }
		bool  IsWindow() const    { return m_close; }	// true: Fenster wurde geschlossen
		HWND  GetHWND() const     { return m_hwnd; }
		int   GetX() const        { return m_width; }
		int   GetY() const        { return m_height; }
		int   GetBPP() const      { return m_bpp; }
		int   GetModus() const    { return m_mode; }

		// Bilder
		LPIMAGE NewImage();
		void  FreeImage(LPIMAGE image);
		int   LoadImg(const wchar_t* filename, LPIMAGE image, int memtype);
		int   CreateImage(LPIMAGE image, int width, int height, int memtype);
		int   CopyRect(int x, int y, int width, int height, int x2, int y2, LPIMAGE source, LPIMAGE dest);
		LPIMAGE GetBackBuffer();
		void  ColorKey(LPIMAGE image, unsigned int r, unsigned int g, unsigned int b);
		int   GetMode(LPIMAGE image) const;

		// Zeichnen
		int   Cls();
		int   DrawImage(int x, int y, LPIMAGE image, int flag, unsigned char alpha);
		int   DrawRect(int x, int y, LPIMAGE image, int sx, int sy, int width, int height, int flag, unsigned char alpha);

		// Schrift
		HFONT CreateFont(int height, int width, int weight, const wchar_t* face);
		void  SetFont(HFONT font) { m_font = font; }
		void  FontColor(int r, int g, int b) { m_fontcolor = RGB(r, g, b); }
		void  Print(int x, int y, const wchar_t* text);

		// Farben und Pixel
		unsigned long Color(unsigned int r, unsigned int g, unsigned int b);
		int   GetRed(unsigned long color) const   { return m_red.Get(color); }
		int   GetGreen(unsigned long color) const { return m_green.Get(color); }
		int   GetBlue(unsigned long color) const  { return m_blue.Get(color); }
		int   LockBuffer(LPIMAGE image);
		int   UnlockBuffer(LPIMAGE image);
		void  SetPixel(int x, int y);
		unsigned long GetPixel(int x, int y) const;

		// Kollision
		bool  CollisionRect(int x1, int y1, const IMG* img1, int x2, int y2, const IMG* img2) const;
		bool  Collision(int x1, int y1, const IMG* img1, int frame1,
						int x2, int y2, const IMG* img2, int frame2) const;

	private:
		template <typename T> using ComPtr = Microsoft::WRL::ComPtr<T>;

		// Lage eines Farbkanals im Pixelformat
		struct Channel
		{
			unsigned long mask  = 0;
			int           shift = 0;
			int           bits  = 0;

			void Set(unsigned long channelMask);
			unsigned long Make(unsigned int value) const;
			int Get(unsigned long color) const;
		};

		int  InitFullscreen();
		int  InitWindowed();
		int  InitDirect3D();
		bool ReadDisplayFormat();
		bool CreateSurface(IMG& image, int width, int height, int memtype);
		int  LoadBitmap(IMG& image);
		void ApplyColorKey(IMG& image);
		void BuildMask(IMG& image);
		int  CopySurface(IMG& dest);
		int  DrawTexture(int x, int y, IMG& image, int sx, int sy, int width, int height, int flag, unsigned char alpha);
		int  Blit(int x, int y, IMG& image, RECT source, int flag);
		unsigned long MakeColor(unsigned int r, unsigned int g, unsigned int b) const;

		HWND				m_hwnd   = nullptr;
		int					m_width  = 0;
		int					m_height = 0;
		int					m_bpp    = 0;
		std::atomic<int>	m_mode{0};			// 0 = Vollbild, sonst Fenster; der Fenster-Thread liest mit
		std::atomic<bool>	m_close{false};		// wird vom Fenster-Thread gesetzt

		ComPtr<IDirectDraw7>		m_draw;
		ComPtr<IDirectDrawSurface7>	m_primary;
		ComPtr<IDirectDrawSurface7>	m_back;
		ComPtr<IDirect3D7>			m_direct3D;
		ComPtr<IDirect3DDevice7>	m_device;

		std::vector<std::unique_ptr<IMG>> m_images;

		// Farben
		Channel				m_red, m_green, m_blue;
		unsigned int		m_r = 0, m_g = 0, m_b = 0;
		unsigned long		m_color = 0;

		// Schrift
		std::vector<HFONT>	m_fonts;
		HFONT				m_font      = nullptr;
		COLORREF			m_fontcolor = 0;

		// Gesperrter Bildbuffer, nur zwischen LockBuffer() und UnlockBuffer()
		unsigned char*		m_pixels     = nullptr;
		long				m_pitch      = 0;	// Bytes pro Zeile
		int					m_pixelBytes = 0;
		int					m_lockWidth  = 0;
		int					m_lockHeight = 0;
	};
	using LPGIDXGRAPHIC = CGidxGraphic*;
}

extern std::unique_ptr<gdx::CGidxGraphic> pGraphic;

#endif//GIDXGRAPHIC_H
