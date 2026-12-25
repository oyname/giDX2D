#ifndef MULTIPARS_H
#define MULTIPARS_H

#include <string>
#include <vector>

/*
	Eine Zeile aus den Textdateien:
		name = wert1,wert2,wert3;
	Ein Wort ohne "=" hat nur einen Namen.
*/
struct Zeile
{
	std::string name;
	std::vector<std::string> werte;

	const std::string& Text(size_t i) const;	// Fehlt der Wert, gibt es eine Meldung
	int Zahl(size_t i) const;
};

// Liest alle Zeilen einer Datei, leere fallen weg
std::vector<Zeile> LiesDatei(const std::string& filename);

#endif//MULTIPARS_H
