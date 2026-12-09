#include "stdafx.h"
#include "EnemyBullet.h"
#include "Player.h"
#include "Game.h"

EnemyBullet::EnemyBullet()
{
}

EnemyBullet::~EnemyBullet()
{
}

bool EnemyBullet::Start()
{
	//最初は、遠くの地面の下に隠しておく。
	m_position = Vector3(0.0f, -10000.0f, 0.0f);

	m_modelRender.Init("Assets/modelData/enemybullet.tkm");
	m_modelRender.SetPosition(m_position);
	m_modelRender.Update();

	m_characterController.Init(10.0f, 10.0f, m_position);

	m_player = FindGO<Player>("player");
	return true;
}

void EnemyBullet::Fire(const Vector3& pos, const Vector3& dir, float speed)
{
	m_position = pos;
	m_moveSpeed = dir * speed;
	m_timer = 0.0f;
	m_isActive = true;

	m_characterController.SetPosition(m_position);
	m_modelRender.SetPosition(m_position);
	m_modelRender.Update();
}

void EnemyBullet::Deactivate()
{
	m_isActive = false;
	m_position = Vector3(0.0f, -10000.0f, 0.0f);
	m_characterController.SetPosition(m_position);
	//物理の体も動かすため、速さ0で1回だけ動かす。
	Vector3 zeroSpeed = Vector3::Zero;
	m_characterController.Execute(zeroSpeed, g_gameTime->GetFrameDeltaTime());
}

void EnemyBullet::Update()
{
	Game* game = FindGO<Game>("game");

	if (game != nullptr && game->IsPaused())
	{
		return;
	}

	if (!m_isActive) {
		return;
	}

	if (m_player == nullptr || m_player->isStop) {
		return;
	}

		float deltaTime = g_gameTime->GetFrameDeltaTime();

		Vector3 expected = m_moveSpeed * deltaTime;
		Vector3 oldPos = m_position;
		Vector3 speed = m_moveSpeed;
		m_position = m_characterController.Execute(speed, deltaTime);
		Vector3 actual = m_position - oldPos;

		//プレイヤーに当たったら、やられた印を立てて隠す。
		Vector3 diff = m_player->position - m_position;
		diff.y = 0.0f;
		if (diff.Length() < 45.0f) {
			m_player->Damage();
			Deactivate();
			return;
		}

		m_modelRender.SetPosition(m_position);
		m_modelRender.Update();

		//5秒たったら隠す。
		m_timer += deltaTime;
		if (m_timer >= 5.0f) {
			Deactivate();
		}
	}


void EnemyBullet::Render(RenderContext& rc)
{
	//使っている弾だけ描く。
	if (m_isActive) {
		m_modelRender.Draw(rc);
	}
}