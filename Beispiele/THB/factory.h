#ifndef FACTORY_H
#define FACTORY_H

#include <map>
#include <string>
#include <vector>

/*
	Die Befehle eines Gegners. Die Reihenfolge hier zählt: In einem Durchlauf
	starten mehrere Befehle hintereinander, solange sie in dieser Liste weiter
	unten stehen. Darum schießt ein Gegner bei "move" und danach "fire" schon,
	während er losfliegt.
*/
enum class Befehl
{
	Deleted,	// Gegner verschwindet
	Goto,		// NUMMER des Befehls, der erste ist 1
	Wait,		// MILLISEKUNDEN
	Move,		// X,Y,TEMPO
	Turn,		// ZIELWINKEL,TEMPO
	AniOn,		// RICHTUNG,MILLISEKUNDEN
	AniOff,
	Cw,			// RADIUS,WINKEL,TEMPO
	Ccw,		// RADIUS,WINKEL,TEMPO
	Fire		// VON,BIS,WINKEL,TEMPO
};

struct INSTRUCT
{
	Befehl befehl;
	int    wert[4];
};

enum class Ausrichtung
{
	Standard,	// Zielt auf den Spieler
	TypeA,		// Alle Schüsse auf einmal als Fächer
	TypeB,		// Nacheinander, jeder Schuss um den Winkel weiter gedreht
	TypeC		// Nacheinander, alle in dieselbe Richtung
};

struct ARMS
{
	std::string filename;
	Ausrichtung adjustment = Ausrichtung::Standard;
	int width      = 0;
	int height     = 0;
	int frame      = 1;
	int millisec   = 0;		// Pause zwischen zwei Schüssen
	int numBullets = 0;
	int x          = 0;		// Abstand von der Mitte des Gegners
	int y          = 0;
	int angle      = 0;
};

enum class Typ { Normal, Spezial, Boss };

struct OBJECT
{
	std::string name;
	std::string filename;
	int  width  = 0;
	int  height = 0;
	int  frame  = 1;
	int  shield = 1;
	Typ  type   = Typ::Normal;
	bool adjustment = false;	// Dreht sich zum Spieler
	std::vector<ARMS>     arms;
	std::vector<INSTRUCT> instruct;
};

struct START
{
	const OBJECT* object = nullptr;
	int x    = 0;
	int y    = 0;
	int time = 0;				// Zurückgelegte Strecke, bei der der Gegner kommt
};

struct LEVEL
{
	std::vector<START> objekte;	// Nach der Zeit sortiert
	std::string        next;	// Leer beim letzten Level
};

// Liest die Beschreibungen der Gegner und der Level
class factory
{
public:
	void  loadIniFile(const std::string& filename);
	LEVEL loadLevel(const std::string& filename) const;
	const std::string& firstLevel() const { return m_start; }

private:
	void loadObject(const std::string& filename);

	std::string m_start;
	std::map<std::string, OBJECT> m_objekte;
};

#endif//FACTORY_H
