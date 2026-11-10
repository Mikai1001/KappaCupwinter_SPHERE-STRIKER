#include "stdafx.h"
#include "Howto.h"
#include "Game.h"

HowTo::HowTo()
{
}

HowTo::~HowTo()
{
}

bool HowTo::Start()
{
	m_spriteRender.Init("Assets/sprite/howto.DDS", 1920.0f, 1080.0f);
	m_spriteRender.Update();
	return true;
}

void HowTo::Update()
{
	if (g_pad[0]->IsTrigger(enButtonA)) {
		NewGO<Game>(0, "game");
		DeleteGO(this);
	}
}

void HowTo::Render(RenderContext& rc)
{
	m_spriteRender.Draw(rc);
}