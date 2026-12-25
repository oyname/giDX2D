#ifndef OBJECTS_H
#define OBJECTS_H

#include <gidx.h>

#include <vector>

#include "factory.h"
#include "lookup.h"
#include "player.h"

// Eine Waffe eines Gegners mit ihren fliegenden Schüssen
class emitter
{
public:
	explicit emitter(const ARMS& arms);

	void Start(int winkel, int tempo);
	void Shoot(unsigned long time, float x, float y, float zielwinkel);
	bool Move(const player& ply);			// true: der Spieler ist getroffen
	void Draw() const;
	void Clear();
	bool IsActive() const { return !m_schuesse.empty(); }

private:
	const ARMS* m_arms;
	LPIMAGE     m_img;
	std::vector<Schuss> m_schuesse;
	int   m_rest   = 0;						// So viele Schüsse fehlen noch
	int   m_offset = 0;
	int   m_tempo  = 0;
	float m_winkel = 0;
	unsigned long m_naechster = 0;
};

// Ein Gegner. Er folgt den Befehlen aus seiner Beschreibung.
class objects
{
public:
	explicit objects(const START& start);

	int  StartTime() const { return m_startTime; }
	bool Update(unsigned long time, const player& ply);	// true: der Spieler ist getroffen
	void Draw() const;

	void Hit(int energie) { m_energie -= energie; }
	void Destroy()        { m_active = false; }
	void ClearBullets();
	bool IsDestroyed() const { return m_energie <= 0; }
	bool IsActive() const    { return m_active; }
	bool IsDone() const;					// Weg, und auch kein Schuss fliegt mehr
	bool IsVisible() const;					// Ganz im Bild, erst dann verwundbar

	Typ     Type() const    { return m_obj->type; }
	LPIMAGE Image() const   { return m_img; }
	int     Frame() const;
	float   X() const       { return m_x; }
	float   Y() const       { return m_y; }
	float   CenterX() const { return m_x + m_obj->width / 2; }
	float   CenterY() const { return m_y + m_obj->height / 2; }

private:
	void Script(unsigned long time);
	void Execute(const INSTRUCT& instruct, unsigned long time);
	void Circle();
	void Turn();
	void Move();

	const OBJECT* m_obj;
	LPIMAGE       m_img;
	std::vector<emitter> m_emitter;
	int   m_startTime;
	int   m_energie;
	bool  m_active = true;
	float m_x;
	float m_y;

	size_t        m_befehl   = 0;
	unsigned long m_waitTime = 0;

	// Bewegung
	int   m_moveStep = 0, m_moveSteps = 0;
	float m_vonX = 0, m_vonY = 0, m_nachX = 0, m_nachY = 0;

	// Kreis
	bool  m_circle = false;
	float m_radius = 0, m_kreisX = 0, m_kreisY = 0, m_kreisWinkel = 0, m_kreisRest = 0, m_kreisTempo = 0;

	// Drehung
	bool  m_adjustment;
	float m_winkel = 0, m_drehRest = 0, m_drehTempo = 0;

	// Animation
	int           m_aniRichtung = 0;		// 0: das Einzelbild richtet sich nach dem Winkel
	unsigned long m_aniPause = 0, m_aniTime = 0;
	int           m_frame = 0;
};

#endif//OBJECTS_H
