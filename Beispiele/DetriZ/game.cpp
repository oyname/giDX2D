#include "game.h"

#include <algorithm>
#include <string>

namespace
{
	constexpr int           ARTEN        = 7;
	constexpr int           QUADRAT      = 3;		// Dreht sich nicht
	constexpr unsigned long SCHNELL      = 50;		// Millisekunden pro Zeile mit Pfeil runter
	constexpr unsigned long REIHEN_PAUSE = 100;		// Volle Reihen verschwinden nacheinander
	constexpr unsigned long ERSTE_PAUSE  = 200;		// Links/Rechts gehalten: erst warten,
	constexpr unsigned long WIEDERHOLEN  = 50;		// dann schnell weiter

	constexpr std::array<std::array<std::array<bool, 3>, 3>, ARTEN> STEINE = { {
		{ { { 0,1,0 }, { 1,1,1 }, { 0,0,0 } } },
		{ { { 0,1,0 }, { 0,1,0 }, { 1,1,0 } } },
		{ { { 0,1,0 }, { 0,1,0 }, { 0,1,0 } } },
		{ { { 1,1,0 }, { 1,1,0 }, { 0,0,0 } } },
		{ { { 0,1,0 }, { 0,1,0 }, { 0,1,1 } } },
		{ { { 0,1,0 }, { 1,1,0 }, { 1,0,0 } } },
		{ { { 1,0,0 }, { 1,1,0 }, { 0,1,0 } } }
	} };
}

bool CGame::Init()
{
	const bool ok = loadimage(L"media/block.bmp", &m_imgBlock) == 0
				 && loadimage(L"media/backgr.bmp", &m_imgBack) == 0
				 && loadimage(L"media/backsml.bmp", &m_imgBackSml) == 0
				 && loadimage(L"media/backtext.bmp", &m_imgText) == 0;

	colorkey(m_imgBlock, 0, 255, 0);
	m_font30 = createfont(30, 0, GXHEAVY, L"Courier New");
	m_font25 = createfont(25, 0, GXHEAVY, L"Courier New");
	return ok;
}

void CGame::Reset()
{
	for (auto& spalte : m_feld)
		std::fill(std::begin(spalte), std::end(spalte), false);

	m_gameOver = false;
	m_reihen   = 0;
	m_score    = 0;
	SetSpeed();

	m_naechste = std::uniform_int_distribution<int>(0, ARTEN - 1)(m_zufall);
	NextBlock();
}

void CGame::SetSpeed()
{
	m_level = m_score / 500 + 1;
	m_tempo = std::max<int>(520 - 20 * m_level, SCHNELL);
}

void CGame::NextBlock()
{
	m_art      = m_naechste;
	m_block    = STEINE[m_art];
	m_naechste = std::uniform_int_distribution<int>(0, ARTEN - 1)(m_zufall);
	m_x = 4;
	m_y = 0;

	// Kein Platz mehr für den neuen Stein
	m_gameOver = !Fits(m_block, m_x, m_y);
}

bool CGame::Fits(const Block& block, int x, int y) const
{
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
		{
			if (!block[i][j])
				continue;
			if (x + j < 0 || x + j >= BREITE || y + i >= HOEHE || m_feld[x + j][y + i])
				return false;
		}
	return true;
}

void CGame::Shift(int dx)
{
	if (Fits(m_block, m_x + dx, m_y))
		m_x += dx;
}

void CGame::Turn()
{
	if (m_art == QUADRAT)
		return;

	Block gedreht{};
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			gedreht[i][j] = m_block[2 - j][i];
	if (Fits(gedreht, m_x, m_y))
		m_block = gedreht;
}

void CGame::Fall(bool schnell)
{
	// Extrapunkte, wenn der Spieler den Stein beschleunigt
	if (schnell)
		m_score++;

	if (Fits(m_block, m_x, m_y + 1))
	{
		m_y++;
		return;
	}

	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			if (m_block[i][j])
				m_feld[m_x + j][m_y + i] = true;
	m_block = {};	// Der nächste Stein kommt, wenn die vollen Reihen weg sind
}

bool CGame::ClearRow()
{
	for (int y = HOEHE - 1; y >= 0; y--)
	{
		bool voll = true;
		for (int x = 0; x < BREITE; x++)
			voll = voll && m_feld[x][y];
		if (!voll)
			continue;

		// Alles darüber rutscht eine Zeile nach unten
		for (auto& spalte : m_feld)
		{
			for (int i = y; i > 0; i--)
				spalte[i] = spalte[i - 1];
			spalte[0] = false;
		}
		m_reihen++;
		return true;
	}
	return false;
}

void CGame::AddRows()
{
	constexpr int PUNKTE[] = { 0, 50, 100, 200 };
	m_score += PUNKTE[m_reihen];
	m_reihen = 0;
	SetSpeed();
}

void CGame::DrawBlock(const Block& block, int x, int y)
{
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			if (block[i][j])
				drawimage(x + j * KACHEL, y + i * KACHEL, m_imgBlock, GXCOLORKEY);
}

void CGame::Draw()
{
	color(60, 60, 28);
	cls();
	drawimage(20, 20, m_imgBack, GXCLIPPING);
	drawimage(300, 55, m_imgBackSml, GXCLIPPING);
	drawimage(300, 210, m_imgText, GXCLIPPING);

	for (int x = 0; x < BREITE; x++)
		for (int y = 0; y < HOEHE; y++)
			if (m_feld[x][y])
				drawimage(24 + x * KACHEL, 24 + y * KACHEL, m_imgBlock, GXCOLORKEY);

	DrawBlock(m_block, 24 + m_x * KACHEL, 24 + m_y * KACHEL);
	DrawBlock(STEINE[m_naechste], 324, 80);

	fontcolor(60, 60, 28);
	setfont(m_font30);
	print(310, 220, L"SCORE:");
	print(310, 280, L"LEVEL:");
	setfont(m_font25);
	print(310, 250, std::to_wstring(m_score).c_str());
	print(310, 310, std::to_wstring(m_level).c_str());
	flip(GXFLIP_WAIT);
}

int CGame::Move()
{
	Reset();

	bool pause    = false;
	bool gelandet = false;				// Volle Reihen löschen, dann kommt der nächste Stein
	unsigned long letzterFall  = timeGetTime();
	unsigned long wiederholung = 0;		// Ab wann Links/Rechts wieder schiebt

	while (iswindow() && !m_gameOver)
	{
		Draw();

		statkey();
		if (keyhit(DIK_ESCAPE))
			break;
		if (keyhit(DIK_P))
			pause = !pause;

		// Immer abfragen, damit ein Druck in der Pause nicht später noch wirkt
		const bool rechts = keyhit(DIK_RIGHT);
		const bool links  = keyhit(DIK_LEFT);
		const bool hoch   = keyhit(DIK_UP);
		const bool leer   = keyhit(DIK_SPACE);

		const unsigned long jetzt = timeGetTime();
		if (pause)
		{
			letzterFall = jetzt;
			continue;
		}

		if (gelandet)
		{
			if (jetzt - letzterFall < REIHEN_PAUSE)
				continue;
			letzterFall = jetzt;
			if (!ClearRow())
			{
				AddRows();
				NextBlock();
				gelandet = false;
			}
			continue;
		}

		if (rechts || links)
		{
			Shift(rechts ? 1 : -1);
			wiederholung = jetzt + ERSTE_PAUSE;
		}
		else if (keydown(DIK_RIGHT) != keydown(DIK_LEFT) && static_cast<long>(jetzt - wiederholung) >= 0)
		{
			Shift(keydown(DIK_RIGHT) ? 1 : -1);
			wiederholung = jetzt + WIEDERHOLEN;
		}
		if (hoch || leer)
			Turn();

		const bool schnell = keydown(DIK_DOWN);
		if (jetzt - letzterFall >= (schnell ? SCHNELL : m_tempo))
		{
			letzterFall = jetzt;
			Fall(schnell);
			gelandet = m_block == Block{};
			if (gelandet && !ClearRow())
			{
				// Keine volle Reihe, gleich weiter
				AddRows();
				NextBlock();
				gelandet = false;
			}
		}
	}

	Draw();
	return m_score;
}
