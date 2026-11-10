#include "stdafx.h"
#include "Title.h"
#include "Howto.h"

Title::Title()
{
}

Title::~Title()
{
}

bool Title::Start()
{
	m_spriteRender.Init("Assets/sprite/Title.DDS", 1920.0f, 1080.0f);
	m_spriteRender.Update();
	return true;
}

void Title::Update()
{
	if (g_pad[0]->IsTrigger(enButtonA)) {
		NewGO<HowTo>(0, "howto");
		DeleteGO(this);
	}
}

void Title::Render(RenderContext& rc)
{
	m_spriteRender.Draw(rc);
}