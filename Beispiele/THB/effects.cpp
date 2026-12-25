#include "effects.h"

#include <algorithm>

#include "manager.h"

namespace
{
	constexpr unsigned long BILDER   = 16;		// Alle Effekte haben 16 Einzelbilder
	constexpr size_t        STIMMEN  = 8;		// So viele Explosionen sind gleichzeitig zu hören

	struct Teil
	{
		float         dx;
		float         dy;
		unsigned long step;
	};

	constexpr Teil FUNKEN[] = {
		{ 2, 2, 20 }, { 1, 5, 20 }, { -5, 3, 20 }, { -3, 1, 20 }, { 4, 4, 20 }, { -4, 4, 20 }
	};
	constexpr Teil TRUEMMER[] = {
		{ -9, -4, 10 }, { -4, -1, 20 }, { -3, 5, 50 }, { 6, -1, 60 }, { 7, 7, 5 }
	};
}

void effects::Init()
{
	m_explosion = manager::instance().loadAnimImage("GFX_DATA/explosion.bmp", 256, 256, BILDER, GXTEXTURE);
	m_funke     = manager::instance().loadAnimImage("GFX_DATA/particle.bmp", 8, 16, BILDER, GXTEXTURE);
	m_truemmer  = manager::instance().loadAnimImage("GFX_DATA/particle2.bmp", 32, 64, BILDER, GXTEXTURE);
	for (size_t i = 0; i < STIMMEN; i++)
		m_snd.push_back(manager::instance().loadSound("SND_DATA/explosion.wav"));
}

void effects::Explosion(float x, float y, unsigned long start)
{
	m_liste.push_back({ m_explosion, x - 128, y - 128, 0, 0, start, 25 });
	play(m_snd[m_naechsterSnd], 0, 0, 0);
	m_naechsterSnd = (m_naechsterSnd + 1) % STIMMEN;
}

void effects::Sparks(float x, float y, unsigned long start)
{
	for (const Teil& teil : FUNKEN)
		m_liste.push_back({ m_funke, x, y, teil.dx, teil.dy, start, teil.step });
}

void effects::Wreckage(float x, float y, unsigned long start)
{
	for (const Teil& teil : TRUEMMER)
		m_liste.push_back({ m_truemmer, x, y, teil.dx, teil.dy, start, teil.step });
}

void effects::Move(unsigned long time)
{
	for (Effekt& effekt : m_liste)
	{
		effekt.x += effekt.dx;
		effekt.y += effekt.dy;
	}
	m_liste.erase(std::remove_if(m_liste.begin(), m_liste.end(), [time](const Effekt& effekt) {
		return time > effekt.start && (time - effekt.start) / effekt.step >= BILDER;
	}), m_liste.end());
}

void effects::Draw(unsigned long time) const
{
	for (const Effekt& effekt : m_liste)
	{
		if (time <= effekt.start)
			continue;
		const unsigned long bild = (time - effekt.start) / effekt.step;
		if (bild < BILDER)
			drawanimimage(static_cast<int>(effekt.x), static_cast<int>(effekt.y), effekt.img, bild + 1, GXADD);
	}
}
