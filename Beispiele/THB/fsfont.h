#ifndef FSFONT_H
#define FSFONT_H

#include <gidx.h>

#include <string>

// Schrift aus einem Bild: Ziffern, Großbuchstaben und ©
class font
{
public:
	void Init();
	void DrawFont29(int x, int y, const std::string& text) const;
	void DrawFont16(int x, int y, const std::string& text) const;

private:
	LPIMAGE m_font29 = nullptr;
	LPIMAGE m_font16 = nullptr;
};

#endif//FSFONT_H
