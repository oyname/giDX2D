#include "fsfont.h"

#include "manager.h"

namespace
{
	const std::string ZEICHEN = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ\xA9";
	constexpr size_t  ANZAHL  = 37;

	// Abstand bis zum nächsten Zeichen
	constexpr int BREITE29[ANZAHL] = {
		30, 21, 29, 28, 30, 29, 28, 27, 28, 28,
		35, 29, 30, 31, 26, 25, 31, 31, 9, 26, 32, 24, 39,
		32, 32, 29, 35, 29, 29, 29, 31, 33, 48, 35, 33, 29, 30
	};
	constexpr int BREITE16[ANZAHL] = {
		17, 11, 16, 17, 17, 17, 16, 16, 16, 16,
		20, 17, 17, 17, 15, 15, 18, 18, 5, 14, 17, 14, 22,
		19, 18, 16, 19, 17, 17, 17, 17, 19, 27, 20, 17, 17, 17
	};

	void Zeichne(int x, int y, const std::string& text, LPIMAGE img, int breite, int hoehe, const int* abstand)
	{
		int weiter = abstand[0];
		for (const char zeichen : text)
		{
			// Ein Leerzeichen ist so breit wie das Zeichen davor
			const size_t i = ZEICHEN.find(zeichen);
			if (i != std::string::npos)
			{
				drawrect(x, y, img, static_cast<int>(i) * breite, 0, breite, hoehe);
				weiter = abstand[i];
			}
			x += weiter;
		}
	}
}

void font::Init()
{
	m_font29 = manager::instance().loadImage("GFX_DATA/font29.bmp");
	m_font16 = manager::instance().loadImage("GFX_DATA/font16.bmp");
}

void font::DrawFont29(int x, int y, const std::string& text) const
{
	Zeichne(x, y, text, m_font29, 48, 24, BREITE29);
}

void font::DrawFont16(int x, int y, const std::string& text) const
{
	Zeichne(x, y, text, m_font16, 27, 14, BREITE16);
}
