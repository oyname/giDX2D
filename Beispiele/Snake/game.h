#ifndef GAME_H
#define GAME_H

#include <gidx.h>

#include <deque>
#include <random>

class CGame
{
public:
	bool Init();
	int  Move();		// Spielt eine Runde und liefert die Punkte

private:
	static constexpr int BREITE = 20;
	static constexpr int HOEHE  = 15;
	static constexpr int KACHEL = 30;

	enum class Feld { Leer, Wand, Schlange, Futter };

	struct Punkt
	{
		int x = 0;
		int y = 0;
		bool operator==(const Punkt& p) const { return x == p.x && y == p.y; }
	};

	void Reset();
	bool Step();		// Ein Feld weiter, false bei einem Zusammenstoß
	bool SetFood();		// false, wenn kein Feld mehr frei ist
	void SetSpeed();
	void Draw();
	void GameOver();

	LPIMAGE m_img      = nullptr;
	LPIMAGE m_food     = nullptr;
	LPIMAGE m_gameover = nullptr;
	LPIMAGE m_back     = nullptr;
	HFONT   m_font15   = nullptr;
	HFONT   m_font12   = nullptr;

	Feld              m_feld[BREITE][HOEHE]{};
	std::deque<Punkt> m_schlange;		// Der Kopf ist hinten
	Punkt             m_richtung;		// Letzter Schritt
	Punkt             m_neueRichtung;	// Vom Spieler gewünscht
	int               m_wachsen = 0;	// So viele Felder muss die Schlange noch wachsen
	int               m_score   = 0;
	int               m_level   = 1;
	unsigned long     m_tempo   = 0;	// Millisekunden pro Schritt

	std::mt19937      m_zufall{ std::random_device{}() };
};

#endif//GAME_H
