#ifndef BACKGROUND_H
#define BACKGROUND_H

#include <gidx.h>

#include <random>

class CBackground
{
public:
	void Init();
	void Update();
	void Draw() const;
	void DrawBorder() const;

private:
	static constexpr int STERNE = 150;

	struct Stern
	{
		int x;
		int y;
		int tempo;
	};

	int RandomX() { return std::uniform_int_distribution<int>(100, 699)(m_zufall); }

	LPIMAGE m_bild   = nullptr;
	LPIMAGE m_rahmen = nullptr;
	LPIMAGE m_stern  = nullptr;
	int     m_y      = 0;
	Stern   m_sterne[STERNE]{};
	std::mt19937 m_zufall{ std::random_device{}() };
};

#endif//BACKGROUND_H
