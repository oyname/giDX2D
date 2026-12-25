#include "background.h"

#include "manager.h"

void CBackground::Init()
{
	m_bild   = manager::instance().loadImage("GFX_DATA/bkgrd.bmp");
	m_rahmen = manager::instance().loadImage("GFX_DATA/border.bmp");
	m_stern  = manager::instance().loadImage("GFX_DATA/star.bmp");

	// Drei Ebenen: vorne schnell, hinten langsam
	constexpr int TEMPO[] = { 12, 6, 3 };
	std::uniform_int_distribution<int> hoehe(0, 599);
	for (int i = 0; i < STERNE; i++)
		m_sterne[i] = { RandomX(), hoehe(m_zufall), TEMPO[i % 3] };
}

void CBackground::Update()
{
	m_y = (m_y + 1) % 600;
	for (Stern& stern : m_sterne)
	{
		stern.y += stern.tempo;
		if (stern.y > 600)
		{
			stern.x = RandomX();
			stern.y = 0;
		}
	}
}

void CBackground::Draw() const
{
	drawimage(100, m_y, m_bild, GXCLIPPING);
	drawimage(100, m_y - 600, m_bild, GXCLIPPING);
	for (const Stern& stern : m_sterne)
		drawimage(stern.x, stern.y, m_stern, GXCLIPPING);
}

void CBackground::DrawBorder() const
{
	drawimage(0, 0, m_rahmen, GXCLIPPING);
	drawimage(700, 0, m_rahmen, GXCLIPPING);
}
