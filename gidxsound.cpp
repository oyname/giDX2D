// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#define NOMINMAX
#include "gidxsound.h"

#include <algorithm>
#include <cstring>

using namespace gdx;

namespace
{
	struct WaveFile
	{
		std::vector<BYTE> format;	// WAVEFORMATEX, je nach Format mit Anhang
		std::vector<BYTE> data;
	};

	// Sucht einen Abschnitt der WAVE-Datei und liest ihn ganz ein.
	bool ReadChunk(HMMIO file, FOURCC id, std::vector<BYTE>& out)
	{
		MMCKINFO wave{};
		MMCKINFO chunk{};
		wave.fccType = mmioFOURCC('W', 'A', 'V', 'E');
		chunk.ckid   = id;

		if (mmioSeek(file, 0, SEEK_SET) == -1 ||
			mmioDescend(file, &wave, nullptr, MMIO_FINDRIFF) != MMSYSERR_NOERROR ||
			mmioDescend(file, &chunk, &wave, MMIO_FINDCHUNK) != MMSYSERR_NOERROR)
			return false;

		// Eine kaputte Datei darf keine größere Länge angeben, als sie hat
		const LONG start = mmioSeek(file, 0, SEEK_CUR);
		const LONG end   = mmioSeek(file, 0, SEEK_END);
		if (start < 0 || end <= start || chunk.cksize == 0 || chunk.cksize > static_cast<DWORD>(end - start))
			return false;
		mmioSeek(file, start, SEEK_SET);

		out.resize(chunk.cksize);
		return mmioRead(file, reinterpret_cast<HPSTR>(out.data()), static_cast<LONG>(out.size())) == static_cast<LONG>(out.size());
	}

	bool LoadWave(const wchar_t* filename, WaveFile& wave)
	{
		const HMMIO file = mmioOpenW(const_cast<wchar_t*>(filename), nullptr, MMIO_READ);
		if (file == nullptr)
			return false;
		const bool loaded = ReadChunk(file, mmioFOURCC('f', 'm', 't', ' '), wave.format) &&
							ReadChunk(file, mmioFOURCC('d', 'a', 't', 'a'), wave.data);
		mmioClose(file, 0);
		if (!loaded || wave.format.size() < sizeof(PCMWAVEFORMAT))
			return false;

		// Bei PCM fehlt cbSize in der Datei, dann ist der Anhang 0 Bytes groß
		if (wave.format.size() < sizeof(WAVEFORMATEX))
			wave.format.resize(sizeof(WAVEFORMATEX), 0);
		const auto* format = reinterpret_cast<const WAVEFORMATEX*>(wave.format.data());
		return sizeof(WAVEFORMATEX) + format->cbSize <= wave.format.size();
	}

	long CheckPan(long pan)
	{
		return pan < -10000 || pan > 10000 ? 0 : pan;
	}
}

int CGidxSound::InitSound()
{
	if (FAILED(DirectSoundCreate(nullptr, &m_sound, nullptr)))
		return 1;
	if (FAILED(m_sound->SetCooperativeLevel(m_hwnd, DSSCL_NORMAL)))
	{
		m_sound.Reset();
		return 2;
	}
	return 0;
}

int CGidxSound::LoadSnd(const wchar_t* filename, LPLPSND sound)
{
	m_sounds.push_back(std::make_unique<SND>());
	*sound = m_sounds.back().get();

	WaveFile wave;
	if (!LoadWave(filename, wave))
		return 1;
	if (!m_sound)
		return 2;

	DSBUFFERDESC desc{};
	desc.dwSize        = sizeof(desc);
	desc.dwFlags       = DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY | DSBCAPS_STATIC;
	desc.dwBufferBytes = static_cast<DWORD>(wave.data.size());
	desc.lpwfxFormat   = reinterpret_cast<WAVEFORMATEX*>(wave.format.data());

	Microsoft::WRL::ComPtr<IDirectSoundBuffer> buffer;
	if (FAILED(m_sound->CreateSoundBuffer(&desc, &buffer, nullptr)))
		return 2;

	void* target = nullptr;
	DWORD size = 0;
	if (FAILED(buffer->Lock(0, desc.dwBufferBytes, &target, &size, nullptr, nullptr, 0)))
		return 3;
	std::memcpy(target, wave.data.data(), std::min<size_t>(size, wave.data.size()));
	if (FAILED(buffer->Unlock(target, size, nullptr, 0)))
		return 4;

	(*sound)->snd = buffer;
	return 0;
}

void CGidxSound::FreeSound(LPSND sound)
{
	m_sounds.erase(std::remove_if(m_sounds.begin(), m_sounds.end(),
		[sound](const std::unique_ptr<SND>& entry) { return entry.get() == sound; }), m_sounds.end());
}

void CGidxSound::PlaySnd(LPSND sound, long pan, long vol, long loop)
{
	if (sound == nullptr || !sound->snd)
		return;
	sound->snd->SetPan(CheckPan(pan));
	sound->snd->SetVolume(vol);
	sound->snd->Play(0, 0, loop);
}

void CGidxSound::StopSnd(LPSND sound, bool reset)
{
	if (sound == nullptr || !sound->snd)
		return;
	sound->snd->Stop();
	if (reset)
		sound->snd->SetCurrentPosition(0);
}

void CGidxSound::Balance(LPSND sound, long pan)
{
	if (sound != nullptr && sound->snd)
		sound->snd->SetPan(CheckPan(pan));
}

void CGidxSound::Frequency(LPSND sound, long freq)
{
	if (sound != nullptr && sound->snd)
		sound->snd->SetFrequency(freq);
}
