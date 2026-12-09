#include "stdafx.h"
#include "Bullet.h"
#include "Game.h"

namespace {
	const float BULLET_SPEED = 600.0f;		//弾の速さ。
	const float BULLET_CLASH_RADIUS = 70.0f;		//敵の弾と当たったとみなす距離(横)。
	const float BULLET_LIFE_TIME = 3.0f;	//弾が消えるまでの時間(秒)。
	const float BULLET_CLASH_RADIUS_WIDE = 120.0f;	//壁にぶつかった時に、一緒に消す敵の弾の範囲。
}

Bullet::Bullet()
{
}

Bullet::~Bullet()
{
}

bool Bullet::Start()
{
	m_modelRender.Init("Assets/modelData/bullet.tkm");
	m_modelRender.SetPosition(m_position);
	m_characterController.Init(30.0f, 20.0f, m_position);
	m_started = true;
	return true;
}

void Bullet::Fire(const Vector3& pos, const Vector3& dir)
{
	m_position = pos;
	m_moveSpeed = dir * BULLET_SPEED;
	m_timer = 0.0f;
	m_isActive = true;

	//Start()の前に撃った時は、Start()が位置を使うので、ここでは何もしない。
	if (m_started) {
		m_characterController.SetPosition(m_position);
		m_modelRender.SetPosition(m_position);
		m_modelRender.Update();
	}
}

void Bullet::Kill()
{
	m_isActive = false;
	m_position = Vector3(0.0f, -10000.0f, 0.0f);	//遠くの地面の下に隠す。
	if (m_started) {
		m_characterController.SetPosition(m_position);
		//物理の体も動かすため、速さ0で1回だけ動かす。
		Vector3 zeroSpeed = Vector3::Zero;
		m_characterController.Execute(zeroSpeed, g_gameTime->GetFrameDeltaTime());
	}
}

void Bullet::Update()
{
	Game* game = FindGO<Game>("game");

	if (game != nullptr && game->IsPaused())
	{
		return;
	}

	if (!m_isActive) {
		return;
	}
	float deltaTime = g_gameTime->GetFrameDeltaTime();

	//敵の弾と当たったら、お互いに消える(動く前に調べる)。
	if (game != nullptr && game->KillEnemyBulletNear(m_position, BULLET_CLASH_RADIUS)) {
		Kill();
		return;
	}

	//動かして、進めたかどうかを調べる。
	Vector3 expected = m_moveSpeed * deltaTime;
	Vector3 oldPos = m_position;
	Vector3 speed = m_moveSpeed;
	m_position = m_characterController.Execute(speed, deltaTime);
	Vector3 actual = m_position - oldPos;

	//壁などにぶつかったら、消える。
	if (fabsf(actual.x) < fabsf(expected.x) * 0.5f ||
		fabsf(actual.z) < fabsf(expected.z) * 0.5f) {
		//ぶつかった相手が敵の弾かもしれないので、近くの敵の弾も一緒に消す。
		if (game != nullptr) {
			game->KillEnemyBulletNear(m_position, BULLET_CLASH_RADIUS_WIDE);
		}
		Kill();
		return;
	}

	m_modelRender.SetPosition(m_position);
	m_modelRender.Update();

	m_timer += deltaTime;
	if (m_timer >= BULLET_LIFE_TIME) {
		Kill();
	}
}

void Bullet::Render(RenderContext& rc)
{
	//使っている弾だけ描く。
	if (m_isActive) {
		m_modelRender.Draw(rc);
	}
}