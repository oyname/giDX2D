#ifndef POWERUP_H
#define POWERUP_H

#include <gidx.h>

#include "player.h"

class powerup
{
public:
	void Init();
	void Start(float x, float y);	// Nur, wenn gerade keines unterwegs ist
	bool Update(unsigned long time, const player& ply);	// true: eingesammelt
	void Stop() { m_active = false; }
	void Draw() const;

private:
	LPIMAGE m_img = nullptr;
	LPSND   m_snd = nullptr;
	bool    m_active = false;
	int     m_x = 0;
	int     m_y = 0;
	int     m_frame = 1;
	unsigned long m_time = 0;
};

#endif//POWERUP_H
