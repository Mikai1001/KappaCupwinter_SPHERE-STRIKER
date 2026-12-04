#include "stdafx.h"
#include "Howto.h"
#include "Game.h"
#include "GameSound.h"

HowTo::HowTo()
{
}

HowTo::~HowTo()
{
}

bool HowTo::Start()
{
	PlaySE(enSound_Decide);
	m_spriteRender.Init("Assets/sprite/howto.DDS",1920.0f,1080.0f);
	m_spriteRender.Update();

	auto* titleBgm =FindGO<nsK2EngineLow::SoundSource>("titlebgm");

	if (titleBgm != nullptr) 
	{
		DeleteGO(titleBgm);
	}

	return true;
}

void HowTo::Update()
{
	//タイトルのBGMを止める。
	auto* titleBgm =
		FindGO<nsK2EngineLow::SoundSource>("titlebgm");
	if (titleBgm != nullptr) {
		DeleteGO(titleBgm);
	}
	if (g_pad[0]->IsTrigger(enButtonA)) {
		NewGO<Game>(0, "game");
		DeleteGO(this);
	}
}

void HowTo::Render(RenderContext& rc)
{
	m_spriteRender.Draw(rc);
}