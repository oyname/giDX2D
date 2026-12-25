#ifndef LOOKUP_H
#define LOOKUP_H

#include <gidx.h>

/*
	Winkel in Grad: 0 zeigt nach unten, 90 nach links, 180 nach oben.
*/

// Bringt einen Winkel in den Bereich 0 bis 360
inline float Grad(float winkel)
{
	winkel = fmodf(winkel, 360.0f);
	return winkel < 0.0f ? winkel + 360.0f : winkel;
}

// Richtung von einem Punkt zu einem anderen
inline float WinkelZu(float dx, float dy)
{
	return Grad(atan2f(-dx, dy) / GX_PI);
}

// Einzelbild zu einem Winkel, wenn die Animation eine volle Drehung zeigt. Das erste Bild ist 1.
inline int WinkelBild(float winkel, int bilder)
{
	return static_cast<int>(winkel * bilder / 360.0f + 0.5f) % bilder + 1;
}

struct Schuss
{
	float x;		// Mitte
	float y;
	float dx;		// Bewegung pro Durchlauf
	float dy;
	int   frame;

	Schuss(float startX, float startY, float winkel, float tempo, int bilder)
		: x(startX), y(startY),
		  dx(-sinf(winkel * GX_PI) * tempo), dy(cosf(winkel * GX_PI) * tempo),
		  frame(WinkelBild(winkel, bilder)) {}

	void Move()
	{
		x += dx;
		y += dy;
	}

	bool Trifft(LPIMAGE img, float zielX, float zielY, LPIMAGE ziel, int zielFrame) const
	{
		return collision(static_cast<int>(x) - img->width / 2, static_cast<int>(y) - img->height / 2, img, frame,
						 static_cast<int>(zielX), static_cast<int>(zielY), ziel, zielFrame);
	}

	void Draw(LPIMAGE img, int flag) const
	{
		drawanimimage(static_cast<int>(x) - img->width / 2, static_cast<int>(y) - img->height / 2, img, frame, flag);
	}
};

#endif//LOOKUP_H
