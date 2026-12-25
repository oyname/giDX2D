#include "manager.h"

#include <stdexcept>

#include "multipars.h"

namespace
{
	// Die Dateinamen im Spiel sind reines ASCII
	std::wstring Breit(const std::string& text)
	{
		return std::wstring(text.begin(), text.end());
	}
}

manager& manager::instance()
{
	static manager manager_;
	return manager_;
}

void manager::loadList(const std::string& filename)
{
	// load = DATEI,BREITE,HÖHE,BILDER,FORMAT;   TEX = Textur, NOR = normal
	for (const Zeile& zeile : LiesDatei(filename))
		if (zeile.name == "load")
			loadAnimImage(zeile.Text(0), zeile.Zahl(1), zeile.Zahl(2), zeile.Zahl(3),
						  zeile.Text(4) == "TEX" ? GXTEXTURE : GXVIDEOMEMORY);
}

LPIMAGE manager::loadImage(const std::string& filename, int mem)
{
	return loadAnimImage(filename, 0, 0, 0, mem);
}

LPIMAGE manager::loadAnimImage(const std::string& filename, int width, int height, int frame, int mem)
{
	const auto vorhanden = m_bilder.find(filename);
	if (vorhanden != m_bilder.end())
		return vorhanden->second;

	LPIMAGE img = nullptr;
	const int result = frame > 0 ? loadanimimage(Breit(filename).c_str(), &img, width, height, frame, mem)
								 : loadimage(Breit(filename).c_str(), &img, mem);
	if (result != 0)
		throw std::runtime_error("Das Bild fehlt oder passt nicht: " + filename);

	colorkey(img, 0, 255, 0);
	m_bilder[filename] = img;
	return img;
}

LPSND manager::loadSound(const std::string& filename)
{
	// Ohne Soundkarte spielt das Spiel stumm weiter
	LPSND snd = nullptr;
	loadsound(Breit(filename).c_str(), &snd);
	return snd;
}
