#pragma once

class Title : public IGameObject
{
public:
	Title();
	~Title();
	bool Start();
	void Update();
	void Render(RenderContext& rc);

private:
	SoundSource* m_bgm = nullptr;
	SpriteRender m_spriteRender;
	float m_bgmTimer = 0.0f;		//画面が出てからの時間(BGMを始めるまでの待ち)。
	bool m_bgmStarted = false;		//BGMを始めたか。

};

