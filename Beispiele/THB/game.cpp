#include "game.h"

#include <algorithm>

#include "manager.h"

namespace
{
	constexpr unsigned long TICKTIME     = 21;		// Millisekunden pro Durchlauf
	constexpr unsigned long LADEZEIT     = 2000;	// So lange steht STAGE im Bild
	constexpr unsigned long ENDZEIT      = 2000;
	constexpr unsigned long STANDBILD    = 250;		// Nach dem Treffer kurz weiter, dann steht das Bild
	constexpr unsigned long ZERSTOERT    = 1250;
	constexpr float         SCHRITT      = 10.0f;
}

CGame::CGame()
{
	color(0, 0, 0);
	cls();
	setfont(createfont(15, 15, GXDONTCARE, L"Arial"));
	fontcolor(255, 126, 0);
	print(10, 5, L"boot game...");
	flip(GXFLIP_WAIT);

	// Alles vorher laden, damit das Spiel später nicht ruckelt
	manager::instance().loadList("LOADER.txt");
	m_factory.loadIniFile("INIT.txt");
	m_font.Init();
	m_bkground.Init();
	m_ply.Init();
	m_effects.Init();
	m_powerup.Init();
}

void CGame::SetPhase(Phase phase)
{
	m_phase     = phase;
	m_phaseTime = m_time;
}

void CGame::LoadLevel()
{
	const LEVEL level = m_factory.loadLevel(m_level);
	m_objects.clear();
	for (const START& start : level.objekte)
		m_objects.emplace_back(start);
	m_gestartet = 0;
	m_level     = level.next;
}

void CGame::Play()
{
	m_time      = 0;
	m_levelTime = 0;
	m_level     = m_factory.firstLevel();
	m_stage     = 1;
	m_arriving  = true;
	m_bombe     = false;
	m_objects.clear();
	m_ply.Reset();
	m_effects.Reset();
	m_powerup.Stop();
	SetPhase(Phase::Laden);

	unsigned long uhr      = timeGetTime();
	unsigned long naechste = 0;
	while (iswindow() && m_phase != Phase::Ende)
	{
		statkey();
		if (keyhit(DIK_ESCAPE))
			break;
		if (keyhit(DIK_SPACE) && m_phase == Phase::Spielen)
			m_bombe = true;

		// Nach einer langen Unterbrechung geht es dort weiter, wo das Spiel stand
		const unsigned long jetzt = timeGetTime();
		m_time += std::min(jetzt - uhr, 100ul);
		uhr = jetzt;

		while (naechste <= m_time)
		{
			naechste += TICKTIME;
			Update();
		}
		Draw();
	}
}

void CGame::Update()
{
	const unsigned long dauer = m_time - m_phaseTime;

	if (m_phase == Phase::Zerstoert)
	{
		if (dauer >= ZERSTOERT)
			m_phase = Phase::Ende;
		return;
	}
	if (m_phase == Phase::Geschafft && dauer >= ENDZEIT)
	{
		m_phase = Phase::Ende;
		return;
	}
	if (m_phase == Phase::Laden && dauer >= LADEZEIT)
	{
		LoadLevel();
		SetPhase(Phase::Spielen);
	}

	// Spieler
	if (keydown(DIK_Q))
		m_ply.Shoot(m_time);
	if (m_arriving)
		m_arriving = !m_ply.Arrive();
	else
		m_ply.Move(SCHRITT * (keydown(DIK_RIGHT) - keydown(DIK_LEFT)), SCHRITT * (keydown(DIK_DOWN) - keydown(DIK_UP)));
	m_ply.Update(m_time);

	m_bkground.Update();
	m_effects.Move(m_time);
	if (m_powerup.Update(m_time, m_ply))
		m_ply.PowerUp();

	if (m_phase == Phase::Spielen)
		UpdateObjects();
}

void CGame::UpdateObjects()
{
	// Gegner starten, sobald ihre Strecke erreicht ist
	const int strecke = static_cast<int>((m_time - m_levelTime) / 5);
	while (m_gestartet < m_objects.size() && strecke > m_objects[m_gestartet].StartTime())
		m_gestartet++;

	const bool bombe = m_bombe && m_ply.StartBomb();
	m_bombe = false;
	if (bombe)
	{
		m_effects.Explosion(400, 280, m_time);
		m_effects.Explosion(420, 300, m_time + 50);
		m_effects.Explosion(380, 320, m_time + 20);
	}

	bool getroffen = false;
	bool fertig    = m_gestartet == m_objects.size();
	for (size_t i = 0; i < m_gestartet; i++)
	{
		objects& objekt = m_objects[i];
		getroffen = objekt.Update(m_time, m_ply) || getroffen;
		if (objekt.IsActive())
		{
			if (bombe)
				objekt.Hit(10);
			if (objekt.IsVisible())
			{
				if (m_ply.Hit(objekt.X(), objekt.Y(), objekt.Image(), objekt.Frame(), m_effects, m_time))
					objekt.Hit(1);
				if (objekt.IsDestroyed())
				{
					if (bombe)
						objekt.ClearBullets();
					Explode(objekt);
					objekt.Destroy();
				}
			}
		}
		fertig = fertig && objekt.IsDone();
	}

	if (getroffen)
	{
		m_effects.Explosion(m_ply.CenterX(), m_ply.CenterY(), m_time);
		SetPhase(Phase::Zerstoert);
	}
	else if (fertig && m_level.empty())
		SetPhase(Phase::Geschafft);
	else if (fertig)
	{
		m_stage++;
		m_powerup.Stop();
		m_levelTime = m_time;
		SetPhase(Phase::Laden);
	}
}

void CGame::Explode(const objects& objekt)
{
	const float x = objekt.CenterX();
	const float y = objekt.CenterY();

	switch (objekt.Type())
	{
	case Typ::Normal:
		m_effects.Explosion(x, y, m_time);
		m_effects.Wreckage(objekt.X(), objekt.Y(), m_time);
		break;

	case Typ::Spezial:
		m_powerup.Start(x, y);
		m_effects.Explosion(x, y - 20, m_time);
		m_effects.Explosion(x - 20, y + 20, m_time + 50);
		m_effects.Explosion(x + 20, y + 20, m_time + 20);
		m_effects.Wreckage(x, y, m_time);
		m_effects.Wreckage(objekt.X(), y, m_time);
		m_effects.Wreckage(x, y, m_time);
		break;

	case Typ::Boss:
		for (const unsigned long spaeter : { 0, 10, 0, 250, 300, 320 })
		{
			m_effects.Explosion(x, y, m_time + spaeter);
			m_effects.Wreckage(x, y, m_time + spaeter);
		}
		break;
	}
}

void CGame::Draw() const
{
	const bool zerstoert = m_phase == Phase::Zerstoert || m_phase == Phase::Ende;

	m_bkground.Draw();
	m_ply.Draw(m_time, zerstoert);
	m_powerup.Draw();
	for (size_t i = 0; i < m_gestartet; i++)
		m_objects[i].Draw();
	m_effects.Draw(zerstoert ? std::min(m_time, m_phaseTime + STANDBILD) : m_time);
	m_bkground.DrawBorder();

	// Die Punkte zählt das Spiel noch nicht
	m_font.DrawFont29(102, 10, "100");
	m_font.DrawFont16(104, 33, "SCORE");
	m_font.DrawFont29(590, 10, "999");
	m_font.DrawFont16(585, 33, "HISCORE");

	if (m_phase == Phase::Laden)
		m_font.DrawFont16(342, 292, "STAGE " + std::to_string(m_stage));
	if (m_phase == Phase::Geschafft)
	{
		m_font.DrawFont16(260, 292, "MISSION");
		m_font.DrawFont16(380, 292, "COMPLETED");
	}
	flip(GXFLIP_NOVSYNC);
}
