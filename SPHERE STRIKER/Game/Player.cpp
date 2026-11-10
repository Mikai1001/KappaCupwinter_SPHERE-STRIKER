#include "stdafx.h"
#include "Player.h"
#include "Bullet.h"
namespace {
	const float WALK_SPEED = 140.0f;	//歩く速さ。
	const float RUN_SPEED = 500.0f;		//走る速さ。
	const float Move_ACCEL = 1400.0f;		//加速の強さ。大きいほど、すぐ最高速になる。
	const float DECEL = 1800.0f;		//減速の強さ。大きいほど、すぐ止まる。
	const float TURN_SPEED = 12.0f;		//向きを変える速さ(ラジアン/秒)。
	const float DASH_SPEED = 700.0f;	//ダッシュの速さ。
	const float DASH_TIME = 0.25f;		//ダッシュが続く時間(秒)。
	const float DASH_COOLDOWN = 0.8f;	//ダッシュのあとの待ち時間(秒)。
	const float PI = 3.14159265f;
	const float INVINCIBLE_TIME = 1.5f;	//ダメージを受けたあとの無敵時間(秒)。
}

Player::Player()
{
	animationClips[enAnimationClip_Idle].Load("Assets/animData/player_idel.tka");
	animationClips[enAnimationClip_Idle].SetLoopFlag(true);
	animationClips[enAnimationClip_Walk].Load("Assets/animData/player_walk.tka");
	animationClips[enAnimationClip_Walk].SetLoopFlag(true);
	animationClips[enAnimationClip_run].Load("Assets/animData/player_run.tka");
	animationClips[enAnimationClip_run].SetLoopFlag(true);
	modelRender.Init("Assets/modelData/player.tkm",animationClips, enAnimationClip_Num, enModelUpAxisZ);

	//床より少し上から落とす(値は床の高さに合わせて調整)。
	position = Vector3(0.0f, 50.0f, 0.0f);
	modelRender.SetPosition(position);

	//キャラクターコントローラーの初期化。
	characterController.Init(25.0f, 75.0f, position);
}

Player::~Player()
{
}

//更新処理。
void Player::Update()
{
	//無敵時間を減らす。
	if (m_invincibleTimer > 0.0f) {
		m_invincibleTimer -= g_gameTime->GetFrameDeltaTime();
	}
	if (isStop) {
		return;
	}
	Shoot();
	UpdateBullets();
	Move();
	Rotation();
	ManageState();
	PlayAnimation();
	modelRender.Update();
}

void Player::Damage()
{
	//無敵中、またはすでにやられているときは、何もしない。
	if (m_invincibleTimer > 0.0f || isDead) {
		return;
	}
	m_life--;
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

	//プレイヤーの向いている方向を取る。
	Vector3 forward = Vector3::AxisZ;
	rotation.Apply(forward);
	Vector3 startPos = position + Vector3(0.0f, 60.0f, 0.0f) + forward * 40.0f;

	for (int i = 0; i < 3; i++) {
		if (m_bullets[i] == nullptr) {
			//まだ作っていない弾は、ここで1回だけ作って、あとは使い回す。
			m_bullets[i] = NewGO<Bullet>(0, "bullet");
			m_bullets[i]->Fire(startPos, forward);
			return;
		}
		if (!m_bullets[i]->IsActive()) {
			m_bullets[i]->Fire(startPos, forward);
			return;
		}
	}
}

void Player::UpdateBullets()
{
	for (int i = 0; i < 3; i++) {
		if (m_bullets[i] != nullptr && m_bullets[i]->IsDead()) {
			DeleteGO(m_bullets[i]);
			m_bullets[i] = nullptr;
		}
	}
}
void Player::Move()
{
	const float dt = g_gameTime->GetFrameDeltaTime();

	Vector3 stickL;
	stickL.x = g_pad[0]->GetLStickXF();
	stickL.y = g_pad[0]->GetLStickYF();

	Vector3 forward = g_camera3D->GetForward();
	Vector3 right = g_camera3D->GetRight();
	forward.y = 0.0f;
	right.y = 0.0f;
	forward.Normalize();
	right.Normalize();

	// スティックの倒し具合で、目標の速さを決める。
	float tiltSq = stickL.LengthSq();
	float targetSpeed = 0.0f;
	Vector3 dir = Vector3::Zero;
	if (tiltSq > 0.1f * 0.1f) {
		dir = right * stickL.x + forward * stickL.y;
		dir.Normalize();
		targetSpeed = (tiltSq > 0.8f * 0.8f) ? RUN_SPEED : WALK_SPEED;
	}

	// 目標の速度に向かって、少しずつ近づける(加速・減速)。
	Vector3 target = dir * targetSpeed;
	Vector3 diff = target - m_velocityXZ;
	float diffLen = diff.Length();
	float rate = (targetSpeed > 0.0f) ? Move_ACCEL : DECEL;
	float maxStep = rate * dt;
	if (diffLen <= maxStep) {
		m_velocityXZ = target;
	}
	else {
		diff *= maxStep / diffLen;
		m_velocityXZ += diff;
	}

	moveSpeed.x = m_velocityXZ.x;
	moveSpeed.z = m_velocityXZ.z;

	// 重力(今のままでOK)。
	if (characterController.IsOnGround()) {
		moveSpeed.y = 0.0f;
	}
	else {
		moveSpeed.y -= 5.0f;
	}

	position = characterController.Execute(moveSpeed, dt);
	modelRender.SetPosition(position);
}

void Player::Rotation()
{
	// 動いているときだけ、進行方向を向く。
	if (m_velocityXZ.LengthSq() > 1.0f) {
		rotation.SetRotationYFromDirectionXZ(m_velocityXZ);
		modelRender.SetRotation(rotation);
	}
}

void Player::ManageState()
{
	float speedSq = m_velocityXZ.LengthSq();
	const float runBorder = (WALK_SPEED + RUN_SPEED) * 0.5f;   // 歩きと走りの中間。

	if (speedSq > runBorder * runBorder) {
		playerState = enPlayerState_Run;
	}
	else if (speedSq > 10.0f * 10.0f) {
		playerState = enPlayerState_Walk;
	}
	else {
		playerState = enPlayerState_Idle;
	}
}

void Player::PlayAnimation()
{
	// 状態が変わった時だけ切り替える。
	if (playerState == m_prevState) {
		return;
	}
	m_prevState = playerState;

	switch (playerState) {
	case enPlayerState_Idle: modelRender.PlayAnimation(enAnimationClip_Idle, 0.2f); break;
	case enPlayerState_Walk: modelRender.PlayAnimation(enAnimationClip_Walk, 0.2f); break;
	case enPlayerState_Run:  modelRender.PlayAnimation(enAnimationClip_run, 0.2f); break;
	}
}

void Player::Render(RenderContext& rc)
{
	//無敵中は、0.1秒ごとに消えたり出たりする。
	if (m_invincibleTimer > 0.0f && static_cast<int>(m_invincibleTimer * 10.0f) % 2 == 0) {
		return;
	}
	modelRender.Draw(rc);
}