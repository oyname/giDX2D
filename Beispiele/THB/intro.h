#ifndef INTRO_H
#define INTRO_H

#include <gidx.h>

#include "fsfont.h"

class CIntro
{
public:
	CIntro();
	bool Move();		// true: Spiel starten, false: beenden

private:
	void Draw(float y) const;

	LPIMAGE m_title = nullptr;
	LPIMAGE m_bkgrd = nullptr;
	font    m_font;
};

#endif//INTRO_H
