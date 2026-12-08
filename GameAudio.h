#pragma once
#include <Novice.h>

namespace GameAudio
{
	inline int title = -1;
	inline int dragon = -1;
	inline int defeat = -1;
	inline int start = -1;
	inline int magnum = -1;
	inline int shell = -1;
	inline int armorBreak = -1;
	inline int hammerSwing = -1;
	inline int armorHit = -1;
	inline int fleshHit = -1;
	inline int slamLand = -1;
	inline int victory = -1;
	inline int trainingBgm = -1;
	inline int bossStep = -1;
	inline int rockRoll = -1;

	inline int bgmVoice = -1;

	inline void Load()
	{
		title = Novice::LoadAudio("./Resources/Audio/title.wav");
		dragon = Novice::LoadAudio("./Resources/Audio/dragon.wav");
		defeat = Novice::LoadAudio("./Resources/Audio/defeat.wav");
		start = Novice::LoadAudio("./Resources/Audio/start.wav");
		magnum = Novice::LoadAudio("./Resources/Audio/magnum.wav");
		shell = Novice::LoadAudio("./Resources/Audio/shell.wav");
		armorBreak = Novice::LoadAudio("./Resources/Audio/armor_break.wav");
		hammerSwing = Novice::LoadAudio("./Resources/Audio/hammer_swing.wav");
		armorHit = Novice::LoadAudio("./Resources/Audio/armor_hit.wav");
		fleshHit = Novice::LoadAudio("./Resources/Audio/flesh_hit.wav");
		slamLand = Novice::LoadAudio("./Resources/Audio/slam_land.wav");
		victory = Novice::LoadAudio("./Resources/Audio/victory.wav");
		trainingBgm = Novice::LoadAudio("./Resources/Audio/training_bgm.wav");
		bossStep = Novice::LoadAudio("./Resources/Audio/boss_step.wav");
		rockRoll = Novice::LoadAudio("./Resources/Audio/rock_roll.wav");

	}

	inline void StopBgm()
	{
		if (bgmVoice >= 0)
		{
			Novice::StopAudio(bgmVoice);
			bgmVoice = -1;
		}
	}

	inline void PlayBgm(int sound, float volume)
	{
		StopBgm();
		bgmVoice = Novice::PlayAudio(sound, 1, volume);
	}
}