#ifndef GAME_H
#define GAME_H

#include <gidx.h>

#include <array>
#include <random>

class CGame
{
public:
	bool Init();
	int  Move();		// Spielt eine Runde und liefert die Punkte

private:
	static constexpr int BREITE = 10;
	static constexpr int HOEHE  = 18;
	static constexpr int KACHEL = 24;

	using Block = std::array<std::array<bool, 3>, 3>;	// [Zeile][Spalte]

	void Reset();
	void NextBlock();
	bool Fits(const Block& block, int x, int y) const;
	void Shift(int dx);
	void Turn();
	void Fall(bool schnell);
	bool ClearRow();	// Löscht eine volle Reihe, false: es gibt keine
	void AddRows();		// Punkte für die gelöschten Reihen
	void SetSpeed();
	void Draw();
	void DrawBlock(const Block& block, int x, int y);

	LPIMAGE m_imgBlock   = nullptr;
	LPIMAGE m_imgBack    = nullptr;
	LPIMAGE m_imgBackSml = nullptr;
	LPIMAGE m_imgText    = nullptr;
	HFONT   m_font30     = nullptr;
	HFONT   m_font25     = nullptr;

	bool  m_feld[BREITE][HOEHE]{};	// Nur die liegenden Steine
	Block m_block{};				// Der fallende Stein
	int   m_x = 0;
	int   m_y = 0;
	int   m_art     = 0;
	int   m_naechste = 0;
	bool  m_gameOver = false;

	int   m_reihen = 0;				// Gerade gelöschte Reihen
	int   m_score  = 0;
	int   m_level  = 1;
	unsigned long m_tempo = 0;		// Millisekunden pro Zeile

	std::mt19937 m_zufall{ std::random_device{}() };
};

#endif//GAME_H
