#ifndef GAME_H
#define GAME_H

#include <gidx.h>

#include <string>
#include <vector>

#include "background.h"
#include "effects.h"
#include "factory.h"
#include "fsfont.h"
#include "objects.h"
#include "player.h"
#include "powerup.h"

class CGame
{
public:
	CGame();
	void Play();		// Spielt, bis der Spieler zerstört, fertig oder ausgestiegen ist

private:
	enum class Phase { Laden, Spielen, Zerstoert, Geschafft, Ende };

	void SetPhase(Phase phase);
	void LoadLevel();
	void Update();
	void UpdateObjects();
	void Explode(const objects& objekt);
	void Draw() const;

	CBackground m_bkground;
	font        m_font;
	player      m_ply;
	effects     m_effects;
	powerup     m_powerup;
	factory     m_factory;

	std::vector<objects> m_objects;		// Nach der Startzeit sortiert
	size_t               m_gestartet = 0;	// So viele Gegner sind schon da
	std::string          m_level;		// Nächste Leveldatei, leer nach dem letzten Level
	int                  m_stage = 0;

	Phase         m_phase      = Phase::Laden;
	unsigned long m_phaseTime  = 0;		// Beginn der Phase
	unsigned long m_levelTime  = 0;		// Beginn des Levels
	unsigned long m_time       = 0;		// Spielzeit, steht still, solange das Fenster minimiert ist
	bool          m_arriving   = true;
	bool          m_bombe      = false;
};

#endif//GAME_H
