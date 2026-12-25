/*
	__________.__                 __   _________ __         .__ __
	\_  _____/|__|______  _______/  |_/   _____//  |________|__|  | __ ____
	 |   __)  |  \_  __ \/  ___/\   __\_____  \\   __\_  __ \  |  |/ // __ \
	 |    \   |  ||  | \/\___ \  |  | /        \|  |  |  | \/  |    <\  ___/
	 \__  /   |__||__|  /____  > |__|/_______  /|__|  |__|  |__|__|_ \\___  >
	    \/                   \/              \/                     \/    \/
								PROGRAMM BY HALIT OGUL
						Copyright (c) 2008 POWERED BY giDX² 2D Engine
*/
#include <gidx.h>

#include <stdexcept>

#include "game.h"
#include "intro.h"

int main()
{
	if (graphic(800, 600, 32, GXDEBUG) != 0)
	{
		MessageBox(nullptr, L"giDX² lässt sich nicht starten.", L"Fehler", MB_OK);
		return (GXRETURN);
	}
	apptitle(L"powered by giDX²");

	timeBeginPeriod(1);
	try
	{
		CIntro intro;
		CGame  game;
		while (intro.Move())
			game.Play();
	}
	catch (const std::exception& fehler)
	{
		// Eine Datei fehlt oder ist fehlerhaft, der Text nennt sie
		MessageBoxA(gethwnd(), fehler.what(), "Fehler", MB_OK);
	}
	timeEndPeriod(1);
	return (GXRETURN);
}
