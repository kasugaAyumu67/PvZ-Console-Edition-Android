// Sound manager that plays nothing. The port has no audio backend for the framework yet (SDL3_mixer is not used),
// so the framework gets this one. Same interface as SDLSoundManager, so the rest of the framework does not change.
#ifndef PVZ_SEXYAPPFRAMEWORK_SOUND_NULLSOUNDMANAGER_H
#define PVZ_SEXYAPPFRAMEWORK_SOUND_NULLSOUNDMANAGER_H

#include "SoundInstance.h"
#include "SoundManager.h"

namespace Sexy
{

class NullSoundInstance : public SoundInstance
{
public:
	void Release() override {}
	void SetBaseVolume(double) override {}
	void SetBasePan(int) override {}
	void AdjustPitch(double) override {}
	void SetVolume(double) override {}
	void SetPan(int) override {}
	bool Play(bool, bool) override { return false; }
	void Stop() override {}
	bool IsPlaying() override { return false; }
	bool IsReleased() override { return true; }
	double GetVolume() override { return 0.0; }
};

class NullSoundManager : public SoundManager
{
public:
	bool Initialized() override { return true; }
	bool LoadSound(intptr_t, const std::string&) override { return true; }
	intptr_t LoadSound(const std::string&) override { return ++mNextId; }
	void ReleaseSound(intptr_t) override {}
	void SetVolume(double theVolume) override { mMasterVolume = theVolume; }
	bool SetBaseVolume(intptr_t, double) override { return true; }
	bool SetBasePan(intptr_t, int) override { return true; }
	SoundInstance* GetSoundInstance(intptr_t) override { return &mInstance; }
	void ReleaseSounds() override {}
	void ReleaseChannels() override {}
	double GetMasterVolume() override { return mMasterVolume; }
	void SetMasterVolume(double theVolume) override { mMasterVolume = theVolume; }
	void Flush() override {}
	void StopAllSounds() override {}
	intptr_t GetFreeSoundId() override { return ++mNextId; }
	int GetNumSounds() override { return 0; }

private:
	double mMasterVolume = 1.0;
	intptr_t mNextId = 0;
	NullSoundInstance mInstance;
};

}  // namespace Sexy

#endif  // PVZ_SEXYAPPFRAMEWORK_SOUND_NULLSOUNDMANAGER_H
