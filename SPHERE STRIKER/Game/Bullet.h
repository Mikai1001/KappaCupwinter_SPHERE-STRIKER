#pragma once

class Bullet : public IGameObject
{
public:
	Bullet();
	~Bullet();
	bool Start();
	void Update();
	void Render(RenderContext& rc);

	//撃つ(使い回し用)。
	void Fire(const Vector3& pos, const Vector3& dir);
	//当たったり、役目が終わった弾を隠す。
	void Kill();
	bool IsActive() const { return m_isActive; }
	const Vector3& GetPosition() const { return m_position; }

private:
	ModelRender m_modelRender;
	CharacterController m_characterController;
	Vector3 m_position;
	Vector3 m_moveSpeed;
	float m_timer = 0.0f;
	bool m_isActive = false;
	bool m_started = false;		//Start()が終わったか。
};

