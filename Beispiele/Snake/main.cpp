/*
	²Snake
	Copyright (c) 2004 Halit Ogul
*/
#include <gidx.h>

#include "game.h"
#include "menue.h"

int main()
{
	if (graphic(600, 480, 32, GXDEBUG) != 0)
	{
		MessageBox(nullptr, L"DirectDraw konnte nicht initialisiert werden.", L"Fehler", MB_OK);
		return (GXRETURN);
	}
	apptitle(L"²Snake");

	CMenue menue;
	CGame  game;
	if (!menue.Init() || !game.Init())
	{
		MessageBox(nullptr, L"Die Bilder im Ordner media fehlen.", L"Fehler", MB_OK);
		return (GXRETURN);
	}

	// Menü und Spiel wechseln sich ab, bis der Spieler aufhört
	while (menue.Move())
		menue.SetScore(game.Move());

	return (GXRETURN);
}
