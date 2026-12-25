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

	m_font20 = createfont(20, 0, GXDONTCARE, L"Arial");
	m_font15 = createfont(15, 0, GXDONTCARE, L"Arial");
	m_font12 = createfont(12, 0, GXDONTCARE, L"Arial");

	return loadimage(L"media/start.bmp", &m_titel) == 0
		&& loadimage(L"media/game.bmp", &m_bild[SPIEL]) == 0
		&& loadimage(L"media/game_b.bmp", &m_bildAktiv[SPIEL]) == 0
		&& loadimage(L"media/score.bmp", &m_bild[REKORD]) == 0
		&& loadimage(L"media/score_b.bmp", &m_bildAktiv[REKORD]) == 0
		&& loadimage(L"media/exit.bmp", &m_bild[ENDE]) == 0
		&& loadimage(L"media/exit_b.bmp", &m_bildAktiv[ENDE]) == 0;
}

void CMenue::Draw()
{
	color(67, 163, 116);
	cls();
	drawimage(75, 80, m_titel, GXCLIPPING);
	for (int i = 0; i < EINTRAEGE; i++)
		drawimage(245, 250 + i * 50, i == m_auswahl ? m_bildAktiv[i] : m_bild[i], GXCLIPPING);

	fontcolor(0, 0, 0);
	setfont(m_font15);
	print(10, 452, L"SCORE");
	setfont(m_font12);
	print(10, 468, std::to_wstring(m_topScore).c_str());
	flip(GXFLIP_WAIT);
}

void CMenue::DrawScore()
{
	color(67, 163, 116);
	cls();
	fontcolor(0, 0, 0);
	setfont(m_font20);
	print(240, 210, (L"TOP SCORE: " + std::to_wstring(m_topScore)).c_str());
	flip(GXFLIP_WAIT);

	const unsigned long start = timeGetTime();
	while (iswindow() && timeGetTime() - start < 1500)
		Sleep(10);
}

int CMenue::Select()
{
	while (iswindow())
	{
		statkey();
		if (keyhit(DIK_UP))
			m_auswahl = (m_auswahl + EINTRAEGE - 1) % EINTRAEGE;
		if (keyhit(DIK_DOWN))
			m_auswahl = (m_auswahl + 1) % EINTRAEGE;
		if (keyhit(DIK_RETURN))
			return m_auswahl;
		if (keyhit(DIK_ESCAPE))
			return ENDE;
		Draw();
	}
	return ENDE;
}

bool CMenue::Move()
{
	for (;;)
	{
		const int wahl = Select();
		if (wahl != REKORD)
			return wahl == SPIEL;
		DrawScore();
	}
}

void CMenue::SetScore(int score)
{
	if (score <= m_topScore)
		return;
	m_topScore = score;
	std::ofstream(SCORE_DATEI) << m_topScore;
	DrawScore();
}
