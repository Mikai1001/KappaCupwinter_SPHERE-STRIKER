#include "stdafx.h"
#include "Player.h"
#include "Bullet.h"
#include "GameSound.h"
#include "Game.h"

namespace {
	const float MOVE_SPEED = 450.0f;		//普通に動く速さ(スティック全開)。
	const float MOVE_ACCEL = 2200.0f;		//加速の強さ。大きいほど、すぐ最高速になる。
	const float MOVE_DECEL = 2600.0f;		//減速の強さ。大きいほど、すぐ止まる。

	const float CHARGE_TIME = 1.0f;			//満タンまでにかかる時間(秒)。
	const float CHARGE_MOVE_RATE = 0.6f;	//ためている間の、移動の速さの倍率。
	const float TURBO_SPEED = 800.0f;		//ターボの速さ。
	const float TURBO_ACCEL = 8000.0f;		//ターボを出した時の、加速の強さ。
	const float TURBO_TIME = 1.0f;			//ターボが続く時間(秒)。
	const float TURBO_COOLDOWN = 2.0f;		//ターボのあと、次のためができない時間(秒)。

	const float TILT_MOVE = 0.25f;			//動いている時の、前かがみの角度(ラジアン。約14度)。
	const float TILT_TURBO = 0.8f;			//ターボ中の、前かがみの角度(約34度)。
	const float TILT_FOLLOW = 10.0f;		//傾きが変わる速さ。

	const float INVINCIBLE_TIME = 1.5f;		//ダメージを受けたあとの無敵時間(秒)。

	const float SHIELD_TIME = 1.2f;			//シールドが続く時間(秒)。
	const float SHIELD_COOLDOWN = 6.0f;		//使ったあと、次に使えるまでの時間(秒)。
	const float SHIELD_MOVE_RATE = 0.5f;	//シールド中の、移動の速さの倍率。
	const float SHIELD_HEIGHT = 10.0f;		//シールドを出す高さ(足元から)。
	const float SHIELD_FRONT = 0.0f;		//シールドを、前に出す距離(0なら体の中心)。
	const float SHIELD_SCALE = 2.0f;		//シールドの大きさの倍率。

	const float KNOCK_SPEED = 2000.0f;		//はじかれる最初の速さ。
	const float KNOCK_TIME = 0.5f;			//はじかれている時間(秒)。

	const float DOWN_TILT = 1.5708f;		//倒れた時の傾き(約90度)。
	const float DOWN_SPEED = 6.0f;			//倒れる速さ。

	//スティックの向き(カメラから見た前後左右)と、倒し具合(0〜1)を取る。
	Vector3 GetStickDirection(float& tilt)
	{
		float x = g_pad[0]->GetLStickXF();
		float y = g_pad[0]->GetLStickYF();
		tilt = sqrtf(x * x + y * y);
		if (tilt < 0.1f) {
			tilt = 0.0f;
			return Vector3::Zero;
		}
		if (tilt > 1.0f) {
			tilt = 1.0f;
		}
		Vector3 forward = g_camera3D->GetForward();
		Vector3 right = g_camera3D->GetRight();
		forward.y = 0.0f;
		right.y = 0.0f;
		forward.Normalize();
		right.Normalize();
		Vector3 dir = right * x + forward * y;
		dir.Normalize();
		return dir;
	}
}

Player::Player()
{
	modelRender.Init("Assets/modelData/playMeka.tkm");

	//床より少し上から落とす(値は床の高さに合わせて調整)。
	position = Vector3(0.0f, 50.0f, 0.0f);
	modelRender.SetPosition(position);

	//キャラクターコントローラーの初期化。
	characterController.Init(25.0f, 75.0f, position);

	//シールドのモデル。ファイル名は、実際のものに合わせて直す。
	m_shieldRender.Init("Assets/modelData/shield.tkm");
	m_shieldRender.SetScale(Vector3(SHIELD_SCALE, SHIELD_SCALE, SHIELD_SCALE));
}

Player::~Player()
{
}

//更新処理。
void Player::Update()
{
	Game* game = FindGO<Game>("game");

	if (game != nullptr && game->IsPaused())
	{
		return;
	}

	const float dt = g_gameTime->GetFrameDeltaTime();

	//無敵時間を減らす。
	if (m_invincibleTimer > 0.0f) {
		m_invincibleTimer -= dt;
	}
	//開始の演出中などは、操作できない(重力だけ効かせる)。
	if (isLocked) {
		moveSpeed.x = 0.0f;
		moveSpeed.z = 0.0f;
		if (characterController.IsOnGround()) {
			moveSpeed.y = 0.0f;
		}
		else {
			moveSpeed.y -= 5.0f;
		}
		position = characterController.Execute(moveSpeed, dt);
		modelRender.SetPosition(position);
		modelRender.Update();
		return;
	}
	if (isStop) {
		return;
	}
	UpdateShield(dt);
	if (m_shieldTimer <= 0.0f) {
		Shoot();	//シールド中は、弾が撃てない。
	}
	UpdateTurbo(dt);
	Move(dt);
	Rotation(dt);
	modelRender.Update();

	//シールド中は、ダメージを受けない(弾も、体当たりも、殴りも防ぐ)。
	if (m_shieldTimer > 0.0f) {
		return;
	}

	//はじかれている時間を減らす。
	if (m_knockTimer > 0.0f) {
		m_knockTimer -= dt;
	}

	//倒れている最中は、倒れる動きだけを行う。
	if (m_isDown) {
		UpdateDown(dt);
		return;
	}
}

void Player::Damage()
{
	//開始の演出中は、ダメージを受けない。
	if (isLocked) {
		return;
	}
	//シールド中は、ダメージを受けない(弾も、体当たりも、殴りも防ぐ)。
	if (m_shieldTimer > 0.0f) {
		return;
	}
	//無敵中、またはすでにやられているときは、何もしない。
	if (m_invincibleTimer > 0.0f || isDead) {
		return;
	}
	m_life--;
	PlaySE(enSound_Damage);
	if (m_life <= 0) {
		m_life = 0;
		isDead = true;	//ゲームオーバー(Gameがこれを見て判定する)。
	}
	else {
		m_invincibleTimer = INVINCIBLE_TIME;
	}
}

void Player::Shoot()
{
	if (!g_pad[0]->IsTrigger(enButtonA)) {
		return;
	}

	//プレイヤーの向いている方向を取る(横方向の向きだけを使う)。
	Vector3 forward = Vector3::AxisZ;
	rotation.Apply(forward);
	Vector3 startPos = position + Vector3(0.0f, 60.0f, 0.0f) + forward * 40.0f;

	for (int i = 0; i < 3; i++) {
		if (m_bullets[i] == nullptr) {
			//まだ作っていない弾は、ここで1回だけ作って、あとは使い回す。
			m_bullets[i] = NewGO<Bullet>(0, "bullet");
			m_bullets[i]->Fire(startPos, forward);
			PlaySE(enSound_Shoot, 0.6f);
			return;
		}
		if (!m_bullets[i]->IsActive()) {
			m_bullets[i]->Fire(startPos, forward);
			PlaySE(enSound_Shoot, 0.6f);
			return;
		}
	}
}

void Player::UpdateTurbo(float dt)
{
	if (m_turboCooldown > 0.0f) {
		m_turboCooldown -= dt;
	}

	//ターボ中: 時間を減らして、終わったらクールダウンへ。
	if (m_turboTimer > 0.0f) {
		m_turboTimer -= dt;
		if (m_turboTimer <= 0.0f) {
			m_turboTimer = 0.0f;
			m_turboCooldown = TURBO_COOLDOWN;
		}
		m_chargeRatio = 0.0f;
		return;
	}

	const bool pressed = g_pad[0]->IsPress(enButtonB) && m_shieldTimer <= 0.0f && m_knockTimer <= 0.0f;
	if (pressed && m_turboCooldown <= 0.0f) {
		//ボタンを押している間、ためる。
		m_isCharging = true;
		m_chargeTimer += dt;
		if (m_chargeTimer > CHARGE_TIME) {
			m_chargeTimer = CHARGE_TIME;
		}
	}
	else {
		//ボタンを離した時に、満タンならターボを始める。
		if (m_isCharging && m_chargeTimer >= CHARGE_TIME) {
			float tilt = 0.0f;
			Vector3 dir = GetStickDirection(tilt);
			if (tilt <= 0.0f) {
				//スティックを倒していなければ、向いている方向へ。
				dir = Vector3::AxisZ;
				rotation.Apply(dir);
				dir.y = 0.0f;
				dir.Normalize();
			}
			m_dashDir = dir;
			m_turboTimer = TURBO_TIME;
			PlaySE(enSound_Turbo);
		}
		m_isCharging = false;
		m_chargeTimer = 0.0f;
	}
	m_chargeRatio = m_chargeTimer / CHARGE_TIME;
}

void Player::UpdateShield(float dt)
{
	if (m_shieldCooldown > 0.0f) {
		m_shieldCooldown -= dt;
	}

	//シールド中: 時間を減らして、終わったら待ち時間へ。
	if (m_shieldTimer > 0.0f) {
		m_shieldTimer -= dt;
		if (m_shieldTimer <= 0.0f) {
			m_shieldTimer = 0.0f;
			m_shieldCooldown = SHIELD_COOLDOWN;
			return;
		}
		//シールドを、プレイヤーの位置に合わせる。
		Vector3 forward = Vector3::AxisZ;
		rotation.Apply(forward);
		Vector3 pos = position + forward * SHIELD_FRONT;
		pos.y += SHIELD_HEIGHT;
		m_shieldRender.SetPosition(pos);
		m_shieldRender.SetRotation(rotation);
		m_shieldRender.Update();
		return;
	}

	//Rボタンで、シールドを張る(ターボ中、待ち時間中、はじかれている間は使えない)。
	if (g_pad[0]->IsTrigger(enButtonRB1) && m_shieldCooldown <= 0.0f
		&& m_turboTimer <= 0.0f && m_knockTimer <= 0.0f) {
		m_shieldTimer = SHIELD_TIME;
		PlaySE(enSound_Shield);
		//ためている途中なら、やめる(離した時に、ターボが出ないように)。
		m_isCharging = false;
		m_chargeTimer = 0.0f;
	}
}

float Player::GetTurboRemainRatio() const
{
	return m_turboTimer / TURBO_TIME;
}

void Player::Move(float dt)
{
	if (m_knockTimer > 0.0f) {
		//はじかれている間は、スティックが効かない。だんだん遅くなる。
		m_velocityXZ = m_knockDir * (KNOCK_SPEED * (m_knockTimer / KNOCK_TIME));
	}
	else {
		float tilt = 0.0f;
		Vector3 dir = GetStickDirection(tilt);

		//目標の速度と、加速の強さを決める。
		Vector3 target;
		float rate;
		if (m_turboTimer > 0.0f) {
			target = m_dashDir * TURBO_SPEED;
			rate = TURBO_ACCEL;
		}
		else {
			float speed = MOVE_SPEED * tilt;
			if (m_isCharging) {
				speed *= CHARGE_MOVE_RATE;
			}
			if (m_shieldTimer > 0.0f) {
				speed *= SHIELD_MOVE_RATE;
			}
			target = dir * speed;
			rate = (tilt > 0.0f) ? MOVE_ACCEL : MOVE_DECEL;
		}

		//目標の速度に向かって、少しずつ近づける(加速・減速)。
		Vector3 diff = target - m_velocityXZ;
		float diffLen = diff.Length();
		float maxStep = rate * dt;
		if (diffLen <= maxStep) {
			m_velocityXZ = target;
		}
		else {
			diff *= maxStep / diffLen;
			m_velocityXZ += diff;
		}
	}

	moveSpeed.x = m_velocityXZ.x;
	moveSpeed.z = m_velocityXZ.z;

	//地面にいるときは落下速度を0に、空中なら重力を加える。
	if (characterController.IsOnGround()) {
		moveSpeed.y = 0.0f;
	}
	else {
		moveSpeed.y -= 5.0f;
	}

	position = characterController.Execute(moveSpeed, dt);
	modelRender.SetPosition(position);
}

void Player::Knockback(const Vector3& fromPos)
{
	//すでにはじかれている最中や、やられたあとは、何もしない。
	if (m_knockTimer > 0.0f || isDead) {
		return;
	}
	//敵から離れる向き(横方向だけ)。
	Vector3 dir = position - fromPos;
	dir.y = 0.0f;
	if (dir.LengthSq() < 0.0001f) {
		//ぴったり重なっている時は、向いている方向の、後ろへ。
		dir = Vector3::AxisZ;
		rotation.Apply(dir);
		dir *= -1.0f;
	}
	dir.Normalize();
	m_knockDir = dir;
	m_knockTimer = KNOCK_TIME;

	//ためとターボは、中断する。
	m_isCharging = false;
	m_chargeTimer = 0.0f;
	if (m_turboTimer > 0.0f) {
		m_turboTimer = 0.0f;
		m_turboCooldown = TURBO_COOLDOWN;
	}
}

float Player::GetShieldReadyRatio() const
{
	if (m_shieldCooldown <= 0.0f) {
		return 1.0f;
	}
	return 1.0f - m_shieldCooldown / SHIELD_COOLDOWN;
}

float Player::GetShieldRemainRatio() const
{
	return m_shieldTimer / SHIELD_TIME;
}

void Player::Rotation(float dt)
{
	//動いているときだけ、進行方向を向く。
	if (m_velocityXZ.LengthSq() > 1.0f && m_knockTimer <= 0.0f) {
		rotation.SetRotationYFromDirectionXZ(m_velocityXZ);
	}

	//動きの速さに合わせて、前かがみになる。
	float targetTilt = 0.0f;
	if (m_turboTimer > 0.0f) {
		targetTilt = TILT_TURBO;
	}
	else {
		float ratio = m_velocityXZ.Length() / MOVE_SPEED;
		if (ratio > 1.0f) {
			ratio = 1.0f;
		}
		targetTilt = TILT_MOVE * ratio;
	}
	float follow = TILT_FOLLOW * dt;
	if (follow > 1.0f) {
		follow = 1.0f;
	}
	m_tilt += (targetTilt - m_tilt) * follow;

	//見た目の向き = 前かがみ + 横の向き。(弾を撃つ向きには、横の向きだけを使う。)
	Quaternion tiltRot;
	tiltRot.SetRotationX(m_tilt);
	Quaternion drawRot;
	drawRot.Multiply(tiltRot, rotation);
	modelRender.SetRotation(drawRot);
}

void Player::Fall()
{
	m_isDown = true;
	m_shieldTimer = 0.0f;
	m_velocityXZ = Vector3::Zero;
}

void Player::UpdateDown(float dt)
{
	//前に倒れる(90度まで、だんだん傾く)。
	float follow = DOWN_SPEED * dt;
	if (follow > 1.0f) {
		follow = 1.0f;
	}
	m_tilt += (DOWN_TILT - m_tilt) * follow;

	Quaternion tiltRot;
	tiltRot.SetRotationX(m_tilt);
	Quaternion drawRot;
	drawRot.Multiply(tiltRot, rotation);
	modelRender.SetRotation(drawRot);
	modelRender.Update();
}

void Player::Render(RenderContext& rc)
{
	//シールド中は、モデルを出す。終わる直前は、点滅して知らせる。
	if (m_shieldTimer > 0.0f) {
		bool blink = (m_shieldTimer < 0.4f) && (static_cast<int>(m_shieldTimer * 15.0f) % 2 == 0);
		if (!blink) {
			m_shieldRender.Draw(rc);
		}
	}

	//無敵中は、0.1秒ごとに消えたり出たりする。
	if (m_invincibleTimer > 0.0f && static_cast<int>(m_invincibleTimer * 10.0f) % 2 == 0) {
		return;
	}
	modelRender.Draw(rc);
}