#ifndef EFFECTS_H
#define EFFECTS_H

#include <gidx.h>

#include <vector>

// Explosionen, Funken und Trümmer
class effects
{
public:
	void Init();
	void Reset() { m_liste.clear(); }

	void Explosion(float x, float y, unsigned long start);
	void Sparks(float x, float y, unsigned long start);
	void Wreckage(float x, float y, unsigned long start);

	void Move(unsigned long time);
	void Draw(unsigned long time) const;

private:
	struct Effekt
	{
		LPIMAGE       img;
		float         x;
		float         y;
		float         dx;
		float         dy;
		unsigned long start;
		unsigned long step;		// Millisekunden pro Einzelbild
	};

	std::vector<Effekt> m_liste;
	std::vector<LPSND>  m_snd;
	size_t              m_naechsterSnd = 0;
	LPIMAGE m_explosion = nullptr;
	LPIMAGE m_funke     = nullptr;
	LPIMAGE m_truemmer  = nullptr;
};

#endif//EFFECTS_H
