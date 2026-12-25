#include "powerup.h"

#include "manager.h"

namespace
{
	constexpr int GROESSE = 64;
	constexpr int BILDER  = 72;
}

void powerup::Init()
{
	m_img = manager::instance().loadAnimImage("GFX_DATA/powr.bmp", GROESSE, GROESSE, BILDER);
	m_snd = manager::instance().loadSound("SND_DATA/powerup.wav");
}

void powerup::Start(float x, float y)
{
	if (m_active)
		return;
	m_active = true;
	m_x      = static_cast<int>(x) - GROESSE / 2;
	m_y      = static_cast<int>(y) - GROESSE / 2;
	m_frame  = 1;
}

bool powerup::Update(unsigned long time, const player& ply)
{
	if (!m_active)
		return false;

	m_y += 2;
	if (m_y > 600)
		m_active = false;
	if (time >= m_time)
	{
		m_frame = m_frame % BILDER + 1;
		m_time  = time + 50;
	}

	if (!collision(m_x, m_y, m_img, m_frame, static_cast<int>(ply.X()), static_cast<int>(ply.Y()), ply.Image(), ply.Frame()))
		return false;
	play(m_snd, 0, 0, 0);
	m_active = false;
	return true;
}

void powerup::Draw() const
{
	if (m_active)
		drawanimimage(m_x, m_y, m_img, m_frame, GXCLIPPING | GXCOLORKEY);
}
