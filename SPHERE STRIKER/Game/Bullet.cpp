#include "stdafx.h"
#include "Bullet.h"

namespace {
	const float BULLET_SPEED = 600.0f;		//弾の速さ。
	const float BULLET_BOUNCE = -1.0f;		//壁に当たった時の、速さの倍率(元のコードのまま)。
	const float BULLET_LIFE_TIME = 3.0f;	//弾が消えるまでの時間(秒)。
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
	m_characterController.Init(30.0f, 30.0f, m_position);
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
	}
}

void Bullet::Update()
{
	if (!m_isActive) {
		return;
	}
	float deltaTime = g_gameTime->GetFrameDeltaTime();

	Vector3 expected = m_moveSpeed * deltaTime;
	Vector3 oldPos = m_position;

	Vector3 speed = m_moveSpeed;
	m_position = m_characterController.Execute(speed, deltaTime);

	Vector3 actual = m_position - oldPos;

	if (fabsf(actual.x) < fabsf(expected.x) * 0.5f) {
		m_moveSpeed.x *= BULLET_BOUNCE;
	}
	if (fabsf(actual.z) < fabsf(expected.z) * 0.5f) {
		m_moveSpeed.z *= BULLET_BOUNCE;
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