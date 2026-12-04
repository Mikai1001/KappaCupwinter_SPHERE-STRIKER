#include "stdafx.h"
#include "Title.h"
#include "Howto.h"
#include "GameSound.h"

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

	//音のファイルの読み込みを、ここで始める。BGMは、読み込みが終わるのを待って、Updateで始める。
	LoadSounds();
	return true;
}

void Title::Update()
{
	//読み込みが終わるのを、少し待ってから、BGMを始める。
	if (!m_bgmStarted) {
		m_bgmTimer += g_gameTime->GetFrameDeltaTime();
		if (m_bgmTimer >= 1.0f) {
			m_bgmStarted = true;

			m_bgm = NewGO<SoundSource>(0, "titlebgm");
			m_bgm->Init(enSound_TitleBGM);
			m_bgm->SetVolume(0.5f);
			m_bgm->Play(true);
		}
	}

	if (g_pad[0]->IsTrigger(enButtonA)) {

		if (m_bgm != nullptr) {
			DeleteGO(m_bgm);
			m_bgm = nullptr;
		}

		PlaySE(enSound_Decide);

		NewGO<HowTo>(0, "howto");

		DeleteGO(this);
	}
}

void Title::Render(RenderContext& rc)
{
	m_spriteRender.Draw(rc);
}