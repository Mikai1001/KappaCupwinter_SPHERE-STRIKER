#pragma once
#include "sound/SoundEngine.h"
#include "sound/SoundSource.h"

//音の登録番号。
enum EnSound {
	enSound_TitleBGM,
	enSound_GameBGM,
	enSound_Shoot,
	enSound_BossHit,
	enSound_Damage,
	enSound_BossDown,
	enSound_Shield,
	enSound_Turbo,
	enSound_Decide,
	enSound_Clear,
	enSound_Fail,
};

//音のファイルを、全部読み込む。何回呼んでも、読み込むのは1回だけ。
inline void LoadSounds()
{
	static bool loaded = false;
	if (loaded) {
		return;
	}
	loaded = true;
	g_soundEngine->ResistWaveFileBank(enSound_TitleBGM, "Assets/sound/title_bgm.wav");
	g_soundEngine->ResistWaveFileBank(enSound_GameBGM, "Assets/sound/game_bgm.wav");
	g_soundEngine->ResistWaveFileBank(enSound_Shoot, "Assets/sound/se_shoot.wav");
	g_soundEngine->ResistWaveFileBank(enSound_BossHit, "Assets/sound/se_hit.wav");
	g_soundEngine->ResistWaveFileBank(enSound_Damage, "Assets/sound/se_damage.wav");
	g_soundEngine->ResistWaveFileBank(enSound_BossDown, "Assets/sound/se_down.wav");
	g_soundEngine->ResistWaveFileBank(enSound_Shield, "Assets/sound/se_shield.wav");
	g_soundEngine->ResistWaveFileBank(enSound_Turbo, "Assets/sound/se_turbo.wav");
	g_soundEngine->ResistWaveFileBank(enSound_Decide, "Assets/sound/se_decide.wav");
	g_soundEngine->ResistWaveFileBank(enSound_Clear, "Assets/sound/jingle_clear.wav");
	g_soundEngine->ResistWaveFileBank(enSound_Fail, "Assets/sound/jingle_fail.wav");
}

//効果音を、1回鳴らす。
inline void PlaySE(int id, float volume = 1.0f)
{
	auto* se = NewGO<nsK2EngineLow::SoundSource>(0);
	se->Init(id);
	se->Play(false);
	se->SetVolume(volume);
}
