#include "intro.h"

#include "manager.h"

CIntro::CIntro()
{
	m_title = manager::instance().loadImage("GFX_DATA/title.bmp");
	m_bkgrd = manager::instance().loadImage("GFX_DATA/intro_bkgr.bmp");
	m_font.Init();
}

bool CIntro::Move()
{
	constexpr unsigned long TICKTIME = 15;
	constexpr float         ZIEL     = 70.0f;

	float y = 1500.0f;
	unsigned long lastTime = timeGetTime();

	while (iswindow())
	{
		statkey();
		if (keyhit(DIK_ESCAPE))
			return false;
		if (keyhit(DIK_SPACE) && y <= ZIEL)
			return true;

		// Zwischen Fenster und Vollbild wechseln
		if (keyhit(DIK_F1))
			graphic(800, 600, 32, GXDEBUG);
		if (keyhit(DIK_F2))
			graphic(800, 600, 32, GXFULLSCREEN);

		// Der Titel fliegt von unten ein und bremst dabei ab
		if (timeGetTime() - lastTime >= TICKTIME)
		{
			lastTime = timeGetTime();
			if (y > ZIEL)
				y -= y / 19.0f;
		}
		Draw(y);
	}
	return false;
}

void CIntro::Draw(float y) const
{
	drawimage(0, 0, m_bkgrd, GXCLIPPING);
	drawimage(75, static_cast<int>(y), m_title, GXCLIPPING | GXCOLORKEY);
	if (y < 200)
		m_font.DrawFont29(120, 400, "PRESS SPACE TO START");
	flip(GXFLIP_WAIT);
}
