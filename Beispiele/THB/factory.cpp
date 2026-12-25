#include "factory.h"

#include <algorithm>
#include <stdexcept>

#include "multipars.h"

namespace
{
	struct Beschreibung
	{
		Befehl befehl;
		int    werte;
	};

	const std::map<std::string, Beschreibung> BEFEHLE = {
		{ "deleted", { Befehl::Deleted, 0 } },
		{ "goto",    { Befehl::Goto,    1 } },
		{ "wait",    { Befehl::Wait,    1 } },
		{ "move",    { Befehl::Move,    3 } },
		{ "turn",    { Befehl::Turn,    2 } },
		{ "anion",   { Befehl::AniOn,   2 } },
		{ "anioff",  { Befehl::AniOff,  0 } },
		{ "cw",      { Befehl::Cw,      3 } },
		{ "ccw",     { Befehl::Ccw,     3 } },
		{ "fire",    { Befehl::Fire,    4 } }
	};

	const std::map<std::string, Ausrichtung> AUSRICHTUNGEN = {
		{ "standard", Ausrichtung::Standard },
		{ "type_a",   Ausrichtung::TypeA },
		{ "type_b",   Ausrichtung::TypeB },
		{ "type_c",   Ausrichtung::TypeC }
	};

	const std::map<std::string, Typ> TYPEN = {
		{ "normal",  Typ::Normal },
		{ "spezial", Typ::Spezial },
		{ "boss",    Typ::Boss }
	};

	[[noreturn]] void Fehler(const std::string& filename, const std::string& text)
	{
		throw std::runtime_error(filename + ": " + text);
	}

	template <typename T>
	const T& Suche(const std::map<std::string, T>& liste, const std::string& name, const std::string& filename)
	{
		const auto treffer = liste.find(name);
		if (treffer == liste.end())
			Fehler(filename, "unbekannt: " + name);
		return treffer->second;
	}

	// Gleiche Angaben bei Gegner und Waffe
	template <typename T>
	bool LiesBild(T& ziel, const Zeile& zeile)
	{
		if (zeile.name == "filename")    ziel.filename = zeile.Text(0);
		else if (zeile.name == "width")  ziel.width  = zeile.Zahl(0);
		else if (zeile.name == "height") ziel.height = zeile.Zahl(0);
		else if (zeile.name == "frame")  ziel.frame  = std::max(1, zeile.Zahl(0));
		else return false;
		return true;
	}

	void LiesGegner(OBJECT& objekt, const Zeile& zeile, const std::string& filename)
	{
		if (LiesBild(objekt, zeile))         return;
		if (zeile.name == "name")            objekt.name       = zeile.Text(0);
		else if (zeile.name == "shield")     objekt.shield     = zeile.Zahl(0);
		else if (zeile.name == "alignment")  objekt.adjustment = zeile.Text(0) == "true";
		else if (zeile.name == "type")       objekt.type       = Suche(TYPEN, zeile.Text(0), filename);
		else Fehler(filename, "unbekannt: " + zeile.name);
	}

	void LiesWaffe(ARMS& waffe, const Zeile& zeile, const std::string& filename)
	{
		if (LiesBild(waffe, zeile))          return;
		if (zeile.name == "x")               waffe.x          = zeile.Zahl(0);
		else if (zeile.name == "y")          waffe.y          = zeile.Zahl(0);
		else if (zeile.name == "time")       waffe.millisec   = zeile.Zahl(0);
		else if (zeile.name == "bullets")    waffe.numBullets = zeile.Zahl(0);
		else if (zeile.name == "angle")      waffe.angle      = zeile.Zahl(0);
		else if (zeile.name == "alignment")  waffe.adjustment = Suche(AUSRICHTUNGEN, zeile.Text(0), filename);
		else Fehler(filename, "unbekannt: " + zeile.name);
	}

	INSTRUCT LiesBefehl(const Zeile& zeile, const std::string& filename)
	{
		const Beschreibung& art = Suche(BEFEHLE, zeile.name, filename);
		INSTRUCT instruct{ art.befehl, {} };
		for (int i = 0; i < art.werte; i++)
			instruct.wert[i] = zeile.Zahl(i);
		return instruct;
	}

	// Lieber hier eine Meldung als ein Absturz mitten im Spiel
	void Pruefe(const OBJECT& objekt, const std::string& filename)
	{
		const int befehle = static_cast<int>(objekt.instruct.size());
		const int waffen  = static_cast<int>(objekt.arms.size());

		if (befehle == 0 || (objekt.instruct.back().befehl != Befehl::Deleted && objekt.instruct.back().befehl != Befehl::Goto))
			Fehler(filename, "Der letzte Befehl muss deleted oder goto sein.");
		for (const INSTRUCT& i : objekt.instruct)
		{
			if (i.befehl == Befehl::Goto && (i.wert[0] < 1 || i.wert[0] > befehle))
				Fehler(filename, "goto zeigt auf einen Befehl, den es nicht gibt.");
			if (i.befehl == Befehl::Fire && (i.wert[0] < 1 || i.wert[1] > waffen))
				Fehler(filename, "fire benutzt eine Waffe, die es nicht gibt.");
			if (i.befehl == Befehl::Turn && i.wert[1] == 0)
				Fehler(filename, "turn braucht ein Tempo.");
		}
	}
}

void factory::loadIniFile(const std::string& filename)
{
	for (const Zeile& zeile : LiesDatei(filename))
	{
		if (zeile.name == "start")
			m_start = zeile.Text(0);
		else if (zeile.name == "objects")
			for (const Zeile& objekt : LiesDatei(zeile.Text(0)))
				loadObject(objekt.Text(0));
	}
}

void factory::loadObject(const std::string& filename)
{
	OBJECT objekt;
	std::string block;		// entity, arm oder command

	for (const Zeile& zeile : LiesDatei(filename))
	{
		if (zeile.name == "end")
			block.clear();
		else if (block.empty())
		{
			block = zeile.name;
			if (block == "arm")
				objekt.arms.emplace_back();
		}
		else if (block == "entity")
			LiesGegner(objekt, zeile, filename);
		else if (block == "arm")
			LiesWaffe(objekt.arms.back(), zeile, filename);
		else if (block == "command")
			objekt.instruct.push_back(LiesBefehl(zeile, filename));
		else
			Fehler(filename, "unbekannt: " + block);
	}

	Pruefe(objekt, filename);
	m_objekte[objekt.name] = objekt;
}

LEVEL factory::loadLevel(const std::string& filename) const
{
	LEVEL level;
	for (const Zeile& zeile : LiesDatei(filename))
	{
		// object = NAME,X,Y,ZEIT;
		if (zeile.name == "object")
			level.objekte.push_back({ &Suche(m_objekte, zeile.Text(0), filename), zeile.Zahl(1), zeile.Zahl(2), zeile.Zahl(3) });
		else if (zeile.name == "level" && zeile.Text(0) != "end")
			level.next = zeile.Text(0);
	}

	// Ist ein Gegner noch nicht dran, sind es alle nach ihm auch nicht
	std::stable_sort(level.objekte.begin(), level.objekte.end(),
					 [](const START& a, const START& b) { return a.time < b.time; });
	return level;
}
