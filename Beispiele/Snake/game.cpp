#include "game.h"

#include <algorithm>
#include <string>
#include <vector>

bool CGame::Init()
{
	const bool ok = loadimage(L"media/img.bmp", &m_img) == 0
				 && loadimage(L"media/food.bmp", &m_food) == 0
				 && loadimage(L"media/gameover.bmp", &m_gameover) == 0
				 && loadimage(L"media/back.bmp", &m_back) == 0;

	colorkey(m_gameover, 0, 255, 0);
	colorkey(m_food, 0, 255, 0);
	colorkey(m_img, 0, 255, 0);

	m_font15 = createfont(15, 0, GXDONTCARE, L"Arial");
	m_font12 = createfont(12, 0, GXDONTCARE, L"Arial");
	return ok;
}

void CGame::Reset()
{
	for (int x = 0; x < BREITE; x++)
		for (int y = 0; y < HOEHE; y++)
		{
			const bool rand = x == 0 || y == 0 || x == BREITE - 1 || y == HOEHE - 1;
			m_feld[x][y] = rand ? Feld::Wand : Feld::Leer;
		}

	m_schlange.clear();
	for (int x = 6; x <= 12; x++)
	{
		m_schlange.push_back({ x, 12 });
		m_feld[x][12] = Feld::Schlange;
	}

	m_richtung     = { 1, 0 };
	m_neueRichtung = m_richtung;
	m_wachsen      = 0;
	m_score        = 0;
	SetSpeed();
	SetFood();
}

void CGame::SetSpeed()
{
	// Alle fünf Happen ein Level höher und etwas schneller
	m_level = m_score / (5 * 33) + 1;
	m_tempo = std::max(220 - 20 * m_level, 40);
}

bool CGame::SetFood()
{
	std::vector<Punkt> frei;
	for (int x = 0; x < BREITE; x++)
		for (int y = 0; y < HOEHE; y++)
			if (m_feld[x][y] == Feld::Leer)
				frei.push_back({ x, y });
	if (frei.empty())
		return false;

	std::uniform_int_distribution<size_t> wahl(0, frei.size() - 1);
	const Punkt p = frei[wahl(m_zufall)];
	m_feld[p.x][p.y] = Feld::Futter;
	return true;
}

bool CGame::Step()
{
	m_richtung = m_neueRichtung;
	const Punkt kopf{ m_schlange.back().x + m_richtung.x, m_schlange.back().y + m_richtung.y };
	const Feld  ziel = m_feld[kopf.x][kopf.y];

	if (ziel == Feld::Wand || ziel == Feld::Schlange)
		return false;

	m_schlange.push_back(kopf);
	m_feld[kopf.x][kopf.y] = Feld::Schlange;

	if (ziel == Feld::Futter)
	{
		m_score   += 33;
		m_wachsen += 2;
		SetSpeed();
		if (!SetFood())
			return false;
	}

	if (m_wachsen > 0)
		m_wachsen--;
	else
	{
		const Punkt ende = m_schlange.front();
		m_schlange.pop_front();
		m_feld[ende.x][ende.y] = Feld::Leer;
	}
	return true;
}

void CGame::Draw()
{
	drawimage(0, 0, m_back, GXCLIPPING);

	for (int x = 0; x < BREITE; x++)
		for (int y = 0; y < HOEHE; y++)
		{
			if (m_feld[x][y] == Feld::Futter)
				drawimage(x * KACHEL, y * KACHEL, m_food, GXCOLORKEY);
			else if (m_feld[x][y] != Feld::Leer)
				drawimage(x * KACHEL, y * KACHEL, m_img, GXCOLORKEY);
		}

	fontcolor(0, 0, 0);
	setfont(m_font15);
	print(10, 452, L"SCORE");
	print(200, 452, L"Level");
	setfont(m_font12);
	print(10, 468, std::to_wstring(m_score).c_str());
	print(200, 468, std::to_wstring(m_level).c_str());
}

void CGame::GameOver()
{
	Draw();
	drawimage(200, 163, m_gameover, GXCOLORKEY);
	flip(GXFLIP_WAIT);

	const unsigned long start = timeGetTime();
	while (iswindow() && timeGetTime() - start < 2500)
		Sleep(10);
}

int CGame::Move()
{
	Reset();

	bool pause = false;
	unsigned long letzterSchritt = timeGetTime();

	while (iswindow())
	{
		// Umdrehen auf der Stelle geht nicht
		statkey();
		if (keyhit(DIK_RIGHT) && m_richtung.x == 0) m_neueRichtung = { 1, 0 };
		if (keyhit(DIK_LEFT)  && m_richtung.x == 0) m_neueRichtung = { -1, 0 };
		if (keyhit(DIK_UP)    && m_richtung.y == 0) m_neueRichtung = { 0, -1 };
		if (keyhit(DIK_DOWN)  && m_richtung.y == 0) m_neueRichtung = { 0, 1 };
		if (keyhit(DIK_P))
			pause = !pause;
		if (keyhit(DIK_ESCAPE))
			break;

		const unsigned long jetzt = timeGetTime();
		if (pause)
			letzterSchritt = jetzt;
		else if (jetzt - letzterSchritt >= m_tempo)
		{
			letzterSchritt = jetzt;
			if (!Step())
				break;
		}

		Draw();
		flip(GXFLIP_WAIT);
	}

	GameOver();
	return m_score;
}
