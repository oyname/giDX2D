#include "menue.h"

#include <fstream>
#include <string>

namespace
{
	const char* const SCORE_DATEI = "media/scr.dat";
}

bool CMenue::Init()
{
	// Beim ersten Start gibt es die Datei noch nicht, dann bleibt der Rekord 0
	std::ifstream(SCORE_DATEI) >> m_topScore;

	m_font = createfont(30, 0, GXEXTRABOLD, L"Courier New");
	return loadimage(L"media/menue.bmp", &m_titel) == 0
		&& loadimage(L"media/text.bmp", &m_text) == 0;
}

void CMenue::Draw()
{
	color(60, 60, 28);
	cls();
	drawimage(25, 10, m_titel, GXCLIPPING);

	// Der Text blinkt jede halbe Sekunde
	if (timeGetTime() / 500 % 2 == 0)
		drawimage(25, 403, m_text, GXCLIPPING);

	setfont(m_font);
	fontcolor(252, 252, 124);
	print(160, 300, (L"- " + std::to_wstring(m_topScore) + L" -").c_str());
	flip(GXFLIP_WAIT);
}

bool CMenue::Move()
{
	while (iswindow())
	{
		statkey();
		if (keyhit(DIK_ESCAPE))
			return false;
		if (keyhit(DIK_SPACE))
			return true;
		Draw();
	}
	return false;
}

void CMenue::SetScore(int score)
{
	if (score <= m_topScore)
		return;
	m_topScore = score;
	std::ofstream(SCORE_DATEI) << m_topScore;
}
