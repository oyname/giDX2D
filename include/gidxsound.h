// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

/**********************************************************
	gidxsound.h - Header-Datei
-----------------------------------------------------------
	begin			: 9.10.2004
	last changed		: 25.12.2026
**********************************************************/
#ifndef GIDXSOUND_H
#define GIDXSOUND_H

#define DIRECTSOUND_VERSION  0x0700

#pragma comment(lib,"dsound.lib")
#pragma comment(lib,"winmm.lib")

#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <wrl/client.h>

#include <memory>
#include <vector>

struct SOUND
{
	Microsoft::WRL::ComPtr<IDirectSoundBuffer> snd;
};
using SND       = SOUND;
using LPSOUND   = SOUND*;
using LPLPSOUND = SOUND**;
using LPSND     = SOUND*;
using LPLPSND   = SOUND**;

namespace gdx
{
	class CGidxSound
	{
	public:
		void Init(HWND hwnd) { m_hwnd = hwnd; }
		int  InitSound();
		int  LoadSnd(const wchar_t* filename, LPLPSND sound);
		void FreeSound(LPSND sound);
		void PlaySnd(LPSND sound, long pan, long vol, long loop);
		void StopSnd(LPSND sound, bool reset);
		void Balance(LPSND sound, long pan);
		void Frequency(LPSND sound, long freq);

	private:
		HWND									m_hwnd = nullptr;
		Microsoft::WRL::ComPtr<IDirectSound>	m_sound;
		std::vector<std::unique_ptr<SND>>		m_sounds;	// nach m_sound: wird zuerst freigegeben
	};
	using LPGIDXSOUND = CGidxSound*;
}

extern std::unique_ptr<gdx::CGidxSound> pSound;

#endif//GIDXSOUND_H
