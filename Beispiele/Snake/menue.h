#ifndef MENUE_H
#define MENUE_H

#include <gidx.h>

class CMenue
{
public:
	bool Init();
	bool Move();				// true: neues Spiel, false: beenden
	void SetScore(int score);	// Speichert einen neuen Rekord

private:
	enum { SPIEL, REKORD, ENDE, EINTRAEGE };

	int  Select();
	void Draw();
	void DrawScore();

	LPIMAGE m_titel = nullptr;
	LPIMAGE m_bild[EINTRAEGE]{};
	LPIMAGE m_bildAktiv[EINTRAEGE]{};
	HFONT   m_font20 = nullptr;
	HFONT   m_font15 = nullptr;
	HFONT   m_font12 = nullptr;
	int     m_auswahl  = SPIEL;
	int     m_topScore = 0;
};

#endif//MENUE_H
