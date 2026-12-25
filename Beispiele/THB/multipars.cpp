#include "multipars.h"

#include <fstream>
#include <stdexcept>

namespace
{
	std::string Trim(const std::string& text)
	{
		const char* const LEER = " \t\r\n";
		const size_t von = text.find_first_not_of(LEER);
		if (von == std::string::npos)
			return {};
		return text.substr(von, text.find_last_not_of(LEER) - von + 1);
	}
}

const std::string& Zeile::Text(size_t i) const
{
	if (i >= werte.size())
		throw std::runtime_error("In einer Textdatei fehlt ein Wert bei: " + name);
	return werte[i];
}

int Zeile::Zahl(size_t i) const
{
	try
	{
		return std::stoi(Text(i));
	}
	catch (const std::logic_error&)
	{
		throw std::runtime_error("In einer Textdatei steht keine Zahl bei: " + name + " = " + Text(i));
	}
}

std::vector<Zeile> LiesDatei(const std::string& filename)
{
	std::ifstream in(filename);
	if (!in)
		throw std::runtime_error("Die Datei fehlt: " + filename);

	std::vector<Zeile> zeilen;
	std::string text;
	while (std::getline(in, text))
	{
		text = text.substr(0, text.find(';'));
		const size_t gleich = text.find('=');

		Zeile zeile;
		zeile.name = Trim(text.substr(0, gleich));
		if (zeile.name.empty())
			continue;

		size_t von = gleich;
		while (von != std::string::npos)
		{
			const size_t bis = text.find(',', von + 1);
			zeile.werte.push_back(Trim(text.substr(von + 1, bis == std::string::npos ? bis : bis - von - 1)));
			von = bis;
		}
		zeilen.push_back(zeile);
	}
	return zeilen;
}
