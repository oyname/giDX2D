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
	void Draw();

	LPIMAGE m_titel = nullptr;
	LPIMAGE m_text  = nullptr;
	HFONT   m_font  = nullptr;
	int     m_topScore = 0;
};

#endif//MENUE_H
