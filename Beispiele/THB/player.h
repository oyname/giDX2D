#ifndef PLAYER_H
#define PLAYER_H

#include <gidx.h>

#include <vector>

#include "effects.h"
#include "lookup.h"

class player
{
public:
	void Init();
	void Reset();

	void Move(float dx, float dy);		// Mit den Pfeiltasten, bleibt im Bild
	bool Arrive();						// Fliegt am Anfang ins Bild, true: angekommen
	void Shoot(unsigned long time);
	void Update(unsigned long time);
	bool Hit(float x, float y, LPIMAGE img, int frame, effects& effekte, unsigned long time);	// Trifft ein Schuss?
	void PowerUp();
	bool StartBomb();
	void Draw(unsigned long time, bool destroyed) const;

	LPIMAGE Image() const { return m_img; }
	int   Frame() const   { return m_anim; }
	float X() const       { return m_x; }
	float Y() const       { return m_y; }
	float CenterX() const { return m_x + m_img->width / 2; }
	float CenterY() const { return m_y + m_img->height / 2; }

private:
	void Tilt(int ziel, unsigned long time, unsigned long pause);

	LPIMAGE m_img    = nullptr;
	LPIMAGE m_feuer  = nullptr;
	LPIMAGE m_kugel  = nullptr;
	LPSND   m_snd    = nullptr;

	float m_x = 0;
	float m_y = 0;
	int   m_anim    = 0;				// Neigung des Fliegers
	int   m_neigung = 0;				// -1 links, 1 rechts, 0 gerade
	unsigned long m_animTime = 0;

	std::vector<Schuss> m_schuesse;
	size_t m_stufe = 0;					// So viele Läufe schießen
	size_t m_lauf  = 0;					// Nächster Lauf der laufenden Salve
	bool   m_salve = false;
	unsigned long m_shootTime = 0;
	unsigned long m_feuerTime = 0;		// Beginn des Mündungsfeuers
	bool   m_feuerAn = false;
	int    m_bomben  = 0;
};

#endif//PLAYER_H
