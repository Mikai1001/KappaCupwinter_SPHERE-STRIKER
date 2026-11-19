#pragma once

class Player;

class EnemyBullet : public IGameObject
{
public:
	EnemyBullet();
	~EnemyBullet();
	bool Start();
	void Update();
	void Render(RenderContext& rc);
	const Vector3& GetPosition() const { return m_position;  }
	void Kill() { Deactivate();  }

	//撃つ(使い回し用)。
	void Fire(const Vector3& pos, const Vector3& dir, float speed = 500.0f);
	bool IsActive() const { return m_isActive; }

private:
	void Deactivate();	//使い終わった弾を隠す。

	ModelRender m_modelRender;
	CharacterController m_characterController;
	Vector3 m_position;
	Vector3 m_moveSpeed;
	float m_timer = 0.0f;
	bool m_isActive = false;
	Player* m_player = nullptr;
};

