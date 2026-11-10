#pragma once

#pragma once

class HowTo : public IGameObject
{
public:
	HowTo();
	~HowTo();
	bool Start();
	void Update();
	void Render(RenderContext& rc);

private:
	SpriteRender m_spriteRender;
};
