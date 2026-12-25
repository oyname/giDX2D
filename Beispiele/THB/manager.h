#ifndef MANAGER_H
#define MANAGER_H

#include <gidx.h>

#include <map>
#include <string>

/*
	Lädt jedes Bild nur einmal. Grün (0,255,0) ist überall durchsichtig.
	Fehlt eine Datei, gibt es eine Ausnahme mit dem Dateinamen.
*/
class manager
{
public:
	static manager& instance();

	void    loadList(const std::string& filename);	// Bilder schon vor dem Spiel laden
	LPIMAGE loadImage(const std::string& filename, int mem = GXVIDEOMEMORY);
	LPIMAGE loadAnimImage(const std::string& filename, int width, int height, int frame, int mem = GXVIDEOMEMORY);
	LPSND   loadSound(const std::string& filename);	// Jedes Mal neu, damit sich Töne überlagern können

private:
	manager() = default;

	std::map<std::string, LPIMAGE> m_bilder;
};

#endif//MANAGER_H
