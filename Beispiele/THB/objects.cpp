#include "objects.h"

#include <algorithm>

#include "manager.h"

// EMITTER ///////////////////////////////////////////////////////////////////

emitter::emitter(const ARMS& arms)
	: m_arms(&arms),
	  m_img(manager::instance().loadAnimImage(arms.filename, arms.width, arms.height, arms.frame, GXTEXTURE))
{
}

void emitter::Start(int winkel, int tempo)
{
	// Erst wieder schießen, wenn alle Schüsse aus dem Bild sind
	if (m_rest > 0 || !m_schuesse.empty())
		return;

	m_rest   = m_arms->numBullets;
	m_tempo  = tempo;
	m_offset = 0;
	m_winkel = 0;
	switch (m_arms->adjustment)
	{
	case Ausrichtung::Standard:
		break;
	case Ausrichtung::TypeA:
		m_offset = winkel;
		break;
	case Ausrichtung::TypeB:
		m_offset = winkel;
		m_winkel = static_cast<float>(m_arms->angle);
		break;
	case Ausrichtung::TypeC:
		m_winkel = static_cast<float>(winkel);
		break;
	}
}

void emitter::Shoot(unsigned long time, float x, float y, float zielwinkel)
{
	if (m_rest == 0 || time < m_naechster)
		return;

	do
	{
		const float winkel = m_arms->adjustment == Ausrichtung::Standard ? zielwinkel : Grad(m_winkel);
		m_schuesse.emplace_back(x + m_arms->x, y + m_arms->y, winkel, static_cast<float>(m_tempo), m_arms->frame);
		m_winkel += m_offset;
		m_rest--;
	} while (m_rest > 0 && m_arms->adjustment == Ausrichtung::TypeA);

	m_naechster = time + m_arms->millisec;
}

bool emitter::Move(const player& ply)
{
	bool treffer = false;
	const float breite = static_cast<float>(m_arms->width);
	const float hoehe  = static_cast<float>(m_arms->height);

	m_schuesse.erase(std::remove_if(m_schuesse.begin(), m_schuesse.end(), [&](Schuss& schuss) {
		if (schuss.Trifft(m_img, ply.X(), ply.Y(), ply.Image(), ply.Frame()))
		{
			treffer = true;
			return true;
		}
		schuss.Move();
		return schuss.x < -breite || schuss.x > 800 || schuss.y < -hoehe || schuss.y > 600;
	}), m_schuesse.end());
	return treffer;
}

void emitter::Draw() const
{
	for (const Schuss& schuss : m_schuesse)
		schuss.Draw(m_img, GXCLIPPING | GXCOLORKEY | GXADD);
}

void emitter::Clear()
{
	m_schuesse.clear();
	m_rest = 0;
}

// OBJECTS ///////////////////////////////////////////////////////////////////

objects::objects(const START& start)
	: m_obj(start.object),
	  m_img(manager::instance().loadAnimImage(m_obj->filename, m_obj->width, m_obj->height, m_obj->frame)),
	  m_startTime(start.time),
	  m_energie(m_obj->shield),
	  m_x(static_cast<float>(start.x)),
	  m_y(static_cast<float>(start.y)),
	  m_adjustment(m_obj->adjustment)
{
	for (const ARMS& arms : m_obj->arms)
		m_emitter.emplace_back(arms);
}

void objects::Script(unsigned long time)
{
	// Nächster Befehl erst, wenn die letzte Bewegung fertig ist
	if (m_moveSteps > 0 || m_circle || m_drehRest > 0 || time < m_waitTime)
		return;

	// Siehe Befehl in factory.h: weiter, solange die Reihenfolge stimmt
	int letzter = -1;
	while (m_active && time >= m_waitTime)
	{
		const INSTRUCT& instruct = m_obj->instruct[m_befehl];
		if (static_cast<int>(instruct.befehl) <= letzter)
			break;
		letzter = static_cast<int>(instruct.befehl);
		m_befehl++;
		Execute(instruct, time);
	}
}

void objects::Execute(const INSTRUCT& instruct, unsigned long time)
{
	const int* wert = instruct.wert;
	switch (instruct.befehl)
	{
	case Befehl::Deleted:
		m_active = false;
		break;

	case Befehl::Goto:
		m_befehl = wert[0] - 1;
		break;

	case Befehl::Wait:
		m_waitTime = time + wert[0];
		break;

	case Befehl::Move:
		m_vonX  = m_x;
		m_vonY  = m_y;
		m_nachX = m_x + wert[0];
		m_nachY = m_y + wert[1];
		m_moveStep  = 0;
		m_moveSteps = std::max(1, std::max(abs(wert[0]), abs(wert[1])) / std::max(1, wert[2]));
		break;

	case Befehl::Turn:
		m_drehTempo  = static_cast<float>(wert[1]);
		m_drehRest   = m_drehTempo < 0 ? Grad(m_winkel - wert[0]) : Grad(wert[0] - m_winkel);
		m_adjustment = false;
		break;

	case Befehl::AniOn:
		m_aniRichtung = wert[0];
		m_aniPause    = wert[1];
		break;

	case Befehl::AniOff:
		m_aniRichtung = 0;
		break;

	case Befehl::Cw:
	case Befehl::Ccw:
		m_circle      = true;
		m_radius      = static_cast<float>(instruct.befehl == Befehl::Cw ? wert[0] : -wert[0]);
		m_kreisX      = m_x + wert[0];
		m_kreisY      = m_y;
		m_kreisWinkel = instruct.befehl == Befehl::Cw ? 180.0f : 0.0f;
		m_kreisRest   = static_cast<float>(wert[1]);	// Bei einem negativen Winkel bleibt der Gegner stehen
		m_kreisTempo  = wert[2] / 10.0f * (instruct.befehl == Befehl::Cw ? 1 : -1);
		break;

	case Befehl::Fire:
		for (int i = wert[0]; i <= wert[1]; i++)
			m_emitter[i - 1].Start(wert[2], wert[3]);
		break;
	}
}

void objects::Move()
{
	if (m_moveSteps == 0)
		return;
	m_moveStep++;
	const float teil = static_cast<float>(m_moveStep) / m_moveSteps;
	m_x = m_vonX + (m_nachX - m_vonX) * teil;
	m_y = m_vonY + (m_nachY - m_vonY) * teil;
	if (m_moveStep == m_moveSteps)
		m_moveSteps = 0;
}

void objects::Circle()
{
	if (!m_circle)
		return;
	m_x = m_kreisX + m_radius * cosf(m_kreisWinkel * GX_PI);
	m_y = m_kreisY + m_radius * sinf(m_kreisWinkel * GX_PI);
	m_kreisWinkel += m_kreisTempo;
	m_kreisRest   -= fabsf(m_kreisTempo);
	if (m_kreisRest <= 0 || m_kreisTempo == 0)
		m_circle = false;
}

void objects::Turn()
{
	if (m_drehRest <= 0)
		return;
	const float schritt = std::min(fabsf(m_drehTempo), m_drehRest);
	m_winkel    = Grad(m_winkel + (m_drehTempo < 0 ? -schritt : schritt));
	m_drehRest -= schritt;
}

bool objects::Update(unsigned long time, const player& ply)
{
	const float ziel = WinkelZu(ply.CenterX() - CenterX(), ply.CenterY() - CenterY());

	if (m_active)
	{
		Script(time);
		if (m_adjustment)
			m_winkel = ziel;
		if (m_aniRichtung != 0 && time >= m_aniTime)
		{
			m_frame   = (m_frame + m_aniRichtung + m_obj->frame) % m_obj->frame;
			m_aniTime = time + m_aniPause;
		}
		for (emitter& em : m_emitter)
			em.Shoot(time, CenterX(), CenterY(), ziel);
		Turn();
		Circle();
		Move();
	}

	// Schüsse fliegen weiter, auch wenn der Gegner schon weg ist
	bool treffer = false;
	for (emitter& em : m_emitter)
		treffer = em.Move(ply) || treffer;
	return treffer;
}

int objects::Frame() const
{
	return m_aniRichtung != 0 ? m_frame + 1 : WinkelBild(m_winkel, m_obj->frame);
}

void objects::Draw() const
{
	for (const emitter& em : m_emitter)
		em.Draw();
	if (m_active)
		drawanimimage(static_cast<int>(m_x), static_cast<int>(m_y), m_img, Frame(), GXCLIPPING | GXCOLORKEY);
}

void objects::ClearBullets()
{
	for (emitter& em : m_emitter)
		em.Clear();
}

bool objects::IsDone() const
{
	return !m_active && std::none_of(m_emitter.begin(), m_emitter.end(), [](const emitter& em) { return em.IsActive(); });
}

bool objects::IsVisible() const
{
	return m_y > 0 && m_y + m_obj->height < 600 && m_x + m_obj->width < 800;
}
