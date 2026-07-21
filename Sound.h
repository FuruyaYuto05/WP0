#pragma once

#include <Windows.h>
#include <string>
#include <vector>
#include <xaudio2.h>
#include <wrl.h>

struct SoundData {
	WAVEFORMATEX wfex{};
	std::vector<BYTE> buffer;
};

class Sound {
public:
	void Initialize();
	void Finalize();

	SoundData LoadFile(const std::string& filename);
	void PlayWave(const SoundData& soundData);
	void Unload(SoundData* soundData);

private:
	Microsoft::WRL::ComPtr<IXAudio2> xAudio2_;
	IXAudio2MasteringVoice* masterVoice_ = nullptr;
};
