#include "player.h"

#include <algorithm>
#include <iterator>

#include "manager.h"

namespace
{
	constexpr int   BILDER      = 15;
	constexpr int   GERADE      = 8;		// Einzelbild ohne Neigung
	constexpr float TEMPO       = 25.0f;
	constexpr size_t START_STUFE = 6;

	constexpr unsigned long SCHUSS_PAUSE = 150;
	constexpr unsigned long FEUER_STEP   = 15;
	constexpr unsigned long FEUER_BILDER = 8;

	// Die Läufe schießen immer paarweise
	struct Lauf
	{
		float x;
		float winkel;
	};
	constexpr Lauf LAEUFE[] = {
		{ 0, 180 }, { 0, 180 }, { 0, 182 }, { 0, 178 }, { 0, 184 }, { 0, 176 },
		{ 0, 186 }, { 0, 174 }, { 0, 188 }, { 0, 172 }, { 0, 190 }, { 0, 170 },
		{ -5, 192 }, { 5, 168 }, { -10, 194 }, { 10, 166 }, { -30, 196 }, { 30, 164 }
	};
}

void player::Init()
{
	m_img   = manager::instance().loadAnimImage("GFX_DATA/player.bmp", 100, 100, BILDER);
	m_feuer = manager::instance().loadAnimImage("GFX_DATA/blaze.bmp", 32, 32, FEUER_BILDER, GXTEXTURE);
	m_kugel = manager::instance().loadAnimImage("GFX_DATA/temp.bmp", 32, 32, 72);
	m_snd   = manager::instance().loadSound("SND_DATA/fire.wav");
	Reset();
}

void player::Reset()
{
	m_x = 350;
	m_y = 700;
	m_anim      = GERADE;
	m_neigung   = 0;
	m_animTime  = 0;
	m_schuesse.clear();
	m_stufe     = START_STUFE;
	m_lauf      = 0;
	m_salve     = false;
	m_shootTime = 0;
	m_feuerAn   = false;
	m_bomben    = 1;
}

void player::Move(float dx, float dy)
{
	m_x = std::clamp(m_x + dx, 70.0f, 630.0f);
	m_y = std::clamp(m_y + dy, 0.0f, 520.0f);
	m_neigung = (dx > 0) - (dx < 0);
}

bool player::Arrive()
{
	m_y -= 3;
	return m_y < 493;
}

void player::Shoot(unsigned long time)
{
	if (!m_feuerAn)
	{
		m_feuerAn   = true;
		m_feuerTime = time;
	}
	if (time >= m_shootTime)
	{
		play(m_snd, 0, 0, 0);
		m_salve     = true;
		m_shootTime = time + SCHUSS_PAUSE;
	}
}

void player::Tilt(int ziel, unsigned long time, unsigned long pause)
{
	if (m_anim == ziel || time < m_animTime)
		return;
	m_anim += ziel > m_anim ? 1 : -1;
	m_animTime = time + pause;
}

void player::Update(unsigned long time)
{
	if (m_neigung > 0)
		Tilt(BILDER, time, 30);
	else if (m_neigung < 0)
		Tilt(1, time, 30);
	else
		Tilt(GERADE, time, 50);
	m_neigung = 0;

	if (m_feuerAn && (time - m_feuerTime) / FEUER_STEP > FEUER_BILDER)
		m_feuerAn = false;

	// Eine Salve dauert immer gleich lang, auch wenn noch nicht alle Läufe schießen
	if (m_salve)
	{
		for (int i = 0; i < 2; i++, m_lauf++)
			if (m_lauf < m_stufe)
				m_schuesse.emplace_back(CenterX() + 3 + LAEUFE[m_lauf].x, CenterY(), LAEUFE[m_lauf].winkel, TEMPO, m_kugel->frame);
		if (m_lauf >= std::size(LAEUFE))
		{
			m_lauf  = 0;
			m_salve = false;
		}
	}

	for (Schuss& schuss : m_schuesse)
		schuss.Move();
	m_schuesse.erase(std::remove_if(m_schuesse.begin(), m_schuesse.end(), [](const Schuss& schuss) {
		return schuss.x < 0 || schuss.x > 800 || schuss.y < 0 || schuss.y > 600;
	}), m_schuesse.end());
}

bool player::Hit(float x, float y, LPIMAGE img, int frame, effects& effekte, unsigned long time)
{
	const size_t vorher = m_schuesse.size();
	m_schuesse.erase(std::remove_if(m_schuesse.begin(), m_schuesse.end(), [&](const Schuss& schuss) {
		if (!schuss.Trifft(m_kugel, x, y, img, frame))
			return false;
		effekte.Sparks(schuss.x - 16, schuss.y - 16, time);
		return true;
	}), m_schuesse.end());
	return m_schuesse.size() < vorher;
}

void player::PowerUp()
{
	m_stufe = std::min(m_stufe + 2, std::size(LAEUFE));
}

bool player::StartBomb()
{
	if (m_bomben == 0)
		return false;
	m_bomben--;
	return true;
}

void player::Draw(unsigned long time, bool destroyed) const
{
	for (const Schuss& schuss : m_schuesse)
		schuss.Draw(m_kugel, GXCLIPPING | GXCOLORKEY);
	if (destroyed)
		return;

	const int x = static_cast<int>(m_x);
	const int y = static_cast<int>(m_y);
	drawanimimage(x, y, m_img, m_anim, GXCLIPPING | GXCOLORKEY);

	// Mündungsfeuer, wandert beim Verlöschen nach oben
	if (m_feuerAn)
	{
		const int bild = static_cast<int>((time - m_feuerTime) / FEUER_STEP);
		drawanimimage(x + 20, y + 30 - 2 * bild, m_feuer, bild, GXADD);
		drawanimimage(x + 52, y + 30 - 2 * bild, m_feuer, bild, GXADD);
	}
}
