#include "stdafx.h"
#include "Enemy.h"
#include "Player.h"
#include "Bullet.h"
#include "Game.h"
#include "GameSound.h"

namespace {
	//ボスごとの設定。調整はここでできる。
	struct BossData {
		const char* modelPath;	//モデル。
		float scale;			//大きさの倍率。
		int hp;					//体力(弾が当たる回数)。
		float hitRadius;		//弾が当たる範囲(横)。
		float hitHeight;		//弾が当たる範囲(上下)。
		float touchRadius;		//触れるとやられる範囲。
		float ccRadius;			//壁との判定の半径。
		float ccHeight;			//壁との判定の高さ。
		bool useAnimation;		//アニメーション(tka)を使うか。
	};
	const BossData BOSS_DATA[3] = {
		//モデル                                倍率  HP  弾判定  高さ    触れる  壁半径 壁高さ アニメ
		{ "Assets/modelData/enemy/enemy.tkm",  1.0f, 25,  120.0f, 150.0f,  110.0f, 80.0f, 120.0f, false },	//1体目
		{ "Assets/modelData/enemy/enemy1.tkm", 1.0f, 25,  110.0f, 200.0f,  100.0f, 70.0f, 120.0f, false },	//2体目
		{ "Assets/modelData/enemy/boss.tkm",   5.0f, 25, 160.0f, 300.0f, 150.0f, 120.0f, 250.0f, true },	//3体目
	};

	const float ENEMY_SPAWN_WAIT = 1.5f;	//出てから動き出すまでの時間(秒)。
	const float BOSS_RAGE_RATE = 1.3f;		//怒りモード(HP半分以下)の、速さの倍率。

	//デスキューブ(1体目)の調整値。
	const float BOSS1_APPROACH_SPEED = 170.0f;	//近づく速さ。
	const float BOSS1_WINDUP_TIME = 0.5f;		//突撃前の予備動作(秒)。
	const float BOSS1_CHARGE_SPEED = 700.0f;	//突撃の速さ。
	const float BOSS1_CHARGE_TIME = 0.9f;		//突撃が続く時間(秒)。
	const float BOSS1_RECOVER_TIME = 1.0f;		//連続突撃のあとの隙(秒)。
	const float BOSS1_STUN_TIME = 2.5f;			//壁にぶつかった時の、動けない時間(秒)。
	const int BOSS1_CHAIN_COUNT = 3;			//何回連続で突撃するか。

	//バイオレイ(2体目)の調整値。
	const float BOSS2_KEEP_DIST_MIN = 450.0f;		//これより近いと離れる。
	const float BOSS2_KEEP_DIST_MAX = 750.0f;		//これより遠いと近づく。
	const float BOSS2_MOVE_SPEED = 110.0f;			//近づく・離れる速さ。
	const float BOSS2_STRAFE_SPEED = 300.0f;		//横に動く速さ。
	const float BOSS2_STRAFE_SWITCH = 3.0f;			//横に動く向きを変える間隔(秒)。
	const float BOSS2_SHOT_INTERVAL = 2.0f;			//弾を撃つ間隔(秒)。
	const float BOSS2_BULLET_SPEED = 700.0f;		//通常の弾の速さ。
	const float BOSS2_FAST_BULLET_SPEED = 1000.0f;	//速い弾の速さ。
	const int BOSS2_PATTERN_COUNT = 4;				//弾のパターンの数。
	const int BOSS2_RING_COUNT = 6;					//円形に撃つ弾の数。

	//ブラッドコング(3体目)の調整値。
	const float BOSS3_RUN_SPEED = 700.0f;			//走る速さ。
	const float BOSS3_MELEE_START = 300.0f;			//この距離まで近づいたら殴る。
	const float BOSS3_MELEE_HIT_RANGE = 330.0f;		//殴った瞬間に、この距離内ならやられる。
	const float BOSS3_APPROACH_LIMIT = 4.0f;		//近づけないときは、この秒数で弾に切り替える。
	const float BOSS3_MELEE_WINDUP = 0.6f;			//殴る前の予備動作(秒)。
	const float BOSS3_MELEE_TIME = 1.2f;			//殴る行動の全体の長さ(秒)。
	const float BOSS3_GAP_TIME = 2.0f;				//殴ったあと、弾を投げるまでの間(秒)。
	const float BOSS3_SHOT_WINDUP = 0.6f;			//弾を投げる前の予備動作(秒)。
	const float BOSS3_SHOT_TIME = 1.4f;				//弾を投げる行動の全体の長さ(秒)。
	const float BOSS3_SHOT_SPREAD = 20.0f;			//弾の広がる角度。
	const float BOSS3_RECOVER_TIME = 1.0f;			//最後の隙(秒)。
	const int BOSS3_JUMP_EVERY = 3;					//何回に1回、ジャンプ攻撃にするか。
	const float BOSS3_JUMP_START_DIST = 700.0f;		//この距離まで近づいたら、ジャンプする。
	const float BOSS3_JUMP_UP_SPEED = 1200.0f;		//ジャンプで上がる速さ。
	const float BOSS3_JUMP_GRAVITY = 2400.0f;		//ジャンプ中に、上がる速さが落ちていく強さ。
	const float BOSS3_JUMP_H_SPEED = 700.0f;		//ジャンプ中に、プレイヤーへ近づく速さ。
	const float BOSS3_SLAM_FALL_SPEED = 1800.0f;	//急降下の速さ。
	const float BOSS3_SLAM_H_SPEED = 1500.0f;		//急降下の時に、前へ進む速さ。
	const float BOSS3_SLAM_HIT_RANGE = 300.0f;		//着地した時に、この距離内ならダメージ。
	const float BOSS3_SLAM_TIMEOUT = 2.0f;			//急降下が着地しない時の、打ち切り時間(秒)。
	const float BOSS3_SLAM_RECOVER_TIME = 1.8f;		//急降下のあとの隙(反撃のチャンス)。

	//Y軸まわりにベクトルを回す。
	Vector3 RotateY(const Vector3& v, float rad)
	{
		float c = cosf(rad);
		float s = sinf(rad);
		return Vector3(v.x * c + v.z * s, v.y, -v.x * s + v.z * c);
	}
}

int Enemy::s_aliveCount = 0;

Enemy::Enemy()
{
	s_aliveCount++;
}

Enemy::~Enemy()
{
	s_aliveCount--;
}

bool Enemy::IsReady() const
{
	return m_timer >= ENEMY_SPAWN_WAIT;
}

bool Enemy::Start()
{
	const BossData& data = BOSS_DATA[static_cast<int>(m_type)];

	if (data.useAnimation) {
		m_animationClips[enAnimationClip_Idle].Load("Assets/bossanimData/boss_idel.tka");
		m_animationClips[enAnimationClip_Idle].SetLoopFlag(true);
		m_animationClips[enAnimationClip_Attack].Load("Assets/bossanimData/boss_attack.tka");
		m_animationClips[enAnimationClip_Attack].SetLoopFlag(true);
		m_animationClips[enAnimationClip_Run].Load("Assets/bossanimData/boss_run.tka");
		m_animationClips[enAnimationClip_Run].SetLoopFlag(true);
		m_modelRender.Init(data.modelPath, m_animationClips, enAnimationClip_Num, enModelUpAxisZ);
		m_hasAnimation = true;
	}
	else {
		m_modelRender.Init(data.modelPath);
	}
	m_modelRender.SetScale(Vector3(data.scale, data.scale, data.scale));
	m_modelRender.SetPosition(m_position);

	m_hp = data.hp;
	m_maxhp = data.hp;
	m_hitRadius = data.hitRadius;
	m_hitHeight = data.hitHeight;
	m_touchRadius = data.touchRadius;
	m_ccRadius = data.ccRadius;
	m_characterController.Init(data.ccRadius, data.ccHeight, m_position);

	m_game = FindGO<Game>("game");
	m_player = FindGO<Player>("player");
	return true;
}

void Enemy::Update()
{
	Game* game = FindGO<Game>("game");

	if (game != nullptr && game->IsPaused())
	{
		return;
	}

	if (m_player == nullptr || m_player->isStop) {
		return;
	}
	float deltaTime = g_gameTime->GetFrameDeltaTime();

	//開始の演出中は、動かず、攻撃もしない(重力だけ効かせる)。タイマーも進めない。
	if (m_game != nullptr && m_game->IsIntro()) {
		m_moveSpeed.x = 0.0f;
		m_moveSpeed.z = 0.0f;
		ApplyMove();
		m_modelRender.Update();
		return;
	}

	//HPが半分以下になったら、怒りモード(動きも、攻撃の間隔も速くなる)。
	if (m_rage == 1.0f && m_hp * 2 <= m_maxhp) {
		m_rage = BOSS_RAGE_RATE;
	}
	m_timer += deltaTime;
	m_stateTimer += deltaTime * m_rage;

	//プレイヤーまでの距離と、向き(XZ平面)。
	Vector3 toPlayer = m_player->position - m_position;
	toPlayer.y = 0.0f;
	float dist = toPlayer.Length();
	if (toPlayer.LengthSq() > 0.0001f) {
		toPlayer.Normalize();
	}

	//横方向の速度はいったん0にして、行動ごとに決める(縦は重力で保つ)。
	m_moveSpeed.x = 0.0f;
	m_moveSpeed.z = 0.0f;

	//出現してしばらくは、動かず、攻撃も当たらない。
	if (m_timer < ENEMY_SPAWN_WAIT) {
		ApplyMove();
		m_modelRender.Update();
		return;
	}

	switch (m_type) {
	case enEnemyType_Boss1: ThinkBoss1(toPlayer, dist); break;
	case enEnemyType_Boss2: ThinkBoss2(toPlayer, dist); break;
	case enEnemyType_Boss3: ThinkBoss3(toPlayer, dist); break;
	}

	ApplyMove();
	PlayAnimation();
	m_modelRender.Update();

	//プレイヤーに触れたら、ダメージ。(ジャンプで上がっている間は、触れても当たらない。)
	Vector3 diff = m_player->position - m_position;
	diff.y = 0.0f;
	if (m_state != enState_Jump && diff.Length() < m_touchRadius) {
		HitPlayer();
	}

	CheckHit();	//倒されると自分を消すので、最後に呼ぶ。
}

void Enemy::ChangeState(EnState state)
{
	m_state = state;
	m_stateTimer = 0.0f;
	m_actionDone = false;
	m_hitWall = false;
}

//1体目(デスキューブ): 突撃。壁にぶつかると、長く動けない。
void Enemy::ThinkBoss1(const Vector3& toPlayer, float dist)
{
	switch (m_state) {
	case enState_Approach:
		m_facing = toPlayer;
		m_moveSpeed += toPlayer * BOSS1_APPROACH_SPEED;
		if (m_stateTimer > 1.5f || dist < 500.0f) {
			ChangeState(enState_Windup);
		}
		break;
	case enState_Windup:
		//止まって、こちらに狙いをつける。
		m_facing = toPlayer;
		if (m_stateTimer > BOSS1_WINDUP_TIME) {
			m_chargeDir = toPlayer;
			ChangeState(enState_Charge);
		}
		break;
	case enState_Charge:
		m_facing = m_chargeDir;
		m_moveSpeed += m_chargeDir * BOSS1_CHARGE_SPEED;
		if (m_hitWall) {
			//壁にぶつかったら、長く動けない(反撃のチャンス)。
			m_actionCount = 0;
			ChangeState(enState_Recover);
			m_actionDone = true;	//Recoverで「長い隙」の目印に使う。
		}
		else if (m_stateTimer > BOSS1_CHARGE_TIME) {
			m_actionCount++;
			if (m_actionCount % BOSS1_CHAIN_COUNT == 0) {
				ChangeState(enState_Recover);	//連続突撃のあとは、隙ができる。
			}
			else {
				ChangeState(enState_Windup);	//すぐ次の突撃へ。
			}
		}
		break;
	case enState_Recover:
		if (m_stateTimer > (m_actionDone ? BOSS1_STUN_TIME : BOSS1_RECOVER_TIME)) {
			ChangeState(enState_Approach);
		}
		break;
	default:
		ChangeState(enState_Approach);
		break;
	}
}

//2体目(バイオレイ): 距離をとって、パターンを変えながら弾を撃つ。
void Enemy::ThinkBoss2(const Vector3& toPlayer, float dist)
{
	m_facing = toPlayer;

	//距離が離れすぎなら近づき、近すぎるなら離れる。
	if (dist > BOSS2_KEEP_DIST_MAX) {
		m_moveSpeed += toPlayer * BOSS2_MOVE_SPEED;
	}
	else if (dist < BOSS2_KEEP_DIST_MIN) {
		m_moveSpeed += toPlayer * -BOSS2_MOVE_SPEED;
	}

	//横にも動く(壁際に追い詰められにくくなる)。向きは一定時間ごとに入れ替える。
	Vector3 side(toPlayer.z, 0.0f, -toPlayer.x);
	float sideDir = (static_cast<int>(m_timer / BOSS2_STRAFE_SWITCH) % 2 == 0) ? 1.0f : -1.0f;
	m_moveSpeed += side * (BOSS2_STRAFE_SPEED * sideDir);

	//一定間隔で、パターンを順番に変えながら撃つ。
	m_shotTimer += g_gameTime->GetFrameDeltaTime() * m_rage;
	if (m_shotTimer >= BOSS2_SHOT_INTERVAL) {
		m_shotTimer = 0.0f;
		switch (m_actionCount % BOSS2_PATTERN_COUNT) {
		case 0:	//通常の弾(怒りモードでは3発)。
			FireBullets(m_rage > 1.0f ? 3 : 1, 15.0f, BOSS2_BULLET_SPEED);
			break;
		case 1:	//速い弾。
			FireBullets(1, 0.0f, BOSS2_FAST_BULLET_SPEED);
			break;
		case 2:	//3方向。
			FireBullets(3, 20.0f, BOSS2_BULLET_SPEED);
			break;
		}
		m_actionCount++;
	}
}

//3体目(ブラッドコング): 近づく → 殴る → 間 → 弾。何回かに1回は、ジャンプ急降下。
void Enemy::ThinkBoss3(const Vector3& toPlayer, float dist)
{
	switch (m_state) {
	case enState_Approach:
		m_facing = toPlayer;
		m_moveSpeed += toPlayer * BOSS3_RUN_SPEED;
		if (m_actionCount % BOSS3_JUMP_EVERY == BOSS3_JUMP_EVERY - 1 && dist < BOSS3_JUMP_START_DIST) {
			ChangeState(enState_Jump);	//何回かに1回は、ジャンプ攻撃。
		}
		else if (dist < BOSS3_MELEE_START) {
			ChangeState(enState_Melee);
		}
		else if (m_stateTimer > BOSS3_APPROACH_LIMIT) {
			ChangeState(enState_Shoot);	//逃げ回られても、弾で攻める。
		}
		break;
	case enState_Melee:
		//構えてから、近くにいればダメージ。
		m_facing = toPlayer;
		if (!m_actionDone && m_stateTimer > BOSS3_MELEE_WINDUP) {
			m_actionDone = true;
			if (dist < BOSS3_MELEE_HIT_RANGE) {
				HitPlayer();
			}
		}
		if (m_stateTimer > BOSS3_MELEE_TIME) {
			ChangeState(enState_Windup);	//殴ったあとの間へ。
		}
		break;
	case enState_Windup:
		//殴ったあとの間。止まって、プレイヤーを見ているだけ。
		m_facing = toPlayer;
		if (m_stateTimer > BOSS3_GAP_TIME) {
			ChangeState(enState_Shoot);
		}
		break;
	case enState_Shoot:
		//構えてから、弾を投げる(怒りモードでは5方向)。
		m_facing = toPlayer;
		if (!m_actionDone && m_stateTimer > BOSS3_SHOT_WINDUP) {
			m_actionDone = true;
			FireBullets(m_rage > 1.0f ? 5 : 3, BOSS3_SHOT_SPREAD);
		}
		if (m_stateTimer > BOSS3_SHOT_TIME) {
			ChangeState(enState_Recover);
		}
		break;
	case enState_Jump:
		//飛び上がりながら、プレイヤーへ近づく。
		m_facing = toPlayer;
		m_moveSpeed += toPlayer * BOSS3_JUMP_H_SPEED;
		if (!m_actionDone) {
			m_actionDone = true;
			m_moveSpeed.y = BOSS3_JUMP_UP_SPEED;	//飛び上がる。
		}
		else {
			m_moveSpeed.y -= BOSS3_JUMP_GRAVITY * g_gameTime->GetFrameDeltaTime();
		}
		//一番高いところに来たら、その時のプレイヤーの方向へ、急降下する。
		if (m_stateTimer > 0.1f && (m_moveSpeed.y <= 0.0f || m_stateTimer > 1.5f)) {
			m_chargeDir = toPlayer;
			ChangeState(enState_Slam);
		}
		break;
	case enState_Slam:
		//こぶしを下にして、急降下。着地した瞬間に、近くにいればダメージ。
		m_facing = m_chargeDir;
		m_moveSpeed += m_chargeDir * BOSS3_SLAM_H_SPEED;
		m_moveSpeed.y = -BOSS3_SLAM_FALL_SPEED;
		if (m_stateTimer > 0.1f && m_characterController.IsOnGround()) {
			if (dist < BOSS3_SLAM_HIT_RANGE) {
				HitPlayer();
			}
			ChangeState(enState_Recover);
			m_actionDone = true;	//Recoverで「長い隙」の目印に使う。
		}
		else if (m_stateTimer > BOSS3_SLAM_TIMEOUT) {
			ChangeState(enState_Recover);
		}
		break;
	case enState_Recover:
		if (m_stateTimer > (m_actionDone ? BOSS3_SLAM_RECOVER_TIME : BOSS3_RECOVER_TIME)) {
			m_actionCount++;	//1回の流れが終わった数。ジャンプの回数を決めるために使う。
			ChangeState(enState_Approach);
		}
		break;
	default:
		ChangeState(enState_Approach);
		break;
	}
}

void Enemy::ApplyMove()
{
	float deltaTime = g_gameTime->GetFrameDeltaTime();

	//怒りモードの間は、横の動きが速くなる。
	m_moveSpeed.x *= m_rage;
	m_moveSpeed.z *= m_rage;

	//重力。ジャンプ・急降下の最中は、行動側で縦の速さを決めるので、ここでは触らない。
	const bool inJump = (m_state == enState_Jump || m_state == enState_Slam);
	if (!inJump) {
		if (m_characterController.IsOnGround()) {
			m_moveSpeed.y = 0.0f;
		}
		else {
			m_moveSpeed.y -= 5.0f;
		}
	}

	//進むはずだった距離と、実際に進んだ距離を比べて、壁にぶつかったか調べる。
	Vector3 oldPos = m_position;
	Vector3 expected = m_moveSpeed * deltaTime;
	expected.y = 0.0f;

	Vector3 speed = m_moveSpeed;
	m_position = m_characterController.Execute(speed, deltaTime);
	m_moveSpeed.y = speed.y;

	Vector3 moved = m_position - oldPos;
	moved.y = 0.0f;
	m_hitWall = (expected.Length() > 1.0f && moved.Length() < expected.Length() * 0.3f);

	//位置と向きをモデルに反映する。
	m_modelRender.SetPosition(m_position);
	if (m_facing.LengthSq() > 0.0001f) {
		m_rotation.SetRotationYFromDirectionXZ(m_facing);
		m_modelRender.SetRotation(m_rotation);
	}
}

//numWays方向に、プレイヤーを狙って弾を撃つ。
void Enemy::FireBullets(int numWays, float spreadDeg, float speed)
{
	if (m_game == nullptr) {
		return;
	}
	Vector3 dir = m_player->position - m_position;
	dir.y = 0.0f;
	if (dir.LengthSq() < 0.0001f) {
		return;
	}
	dir.Normalize();

	//弾の高さは、プレイヤーの胸の高さに合わせる。
	Vector3 startPos(m_position.x, m_player->position.y + 80.0f, m_position.z);
	for (int i = 0; i < numWays; i++) {
		//中央を基準に、左右に振り分ける。
		float angleDeg = (i - (numWays - 1) * 0.5f) * spreadDeg;
		Vector3 d = RotateY(dir, angleDeg * 3.14159265f / 180.0f);
		//自分の体に当たらないよう、体の外側から出す。
		m_game->FireEnemyBullet(startPos + d * (m_ccRadius + 40.0f), d, speed);
	}
}

//全方向に、円形に弾を撃つ。
void Enemy::FireRing(int count, float speed)
{
	if (m_game == nullptr || count <= 0) {
		return;
	}
	Vector3 startPos(m_position.x, m_player->position.y + 80.0f, m_position.z);
	const float step = 6.2831853f / count;
	for (int i = 0; i < count; i++) {
		Vector3 d = RotateY(Vector3(0.0f, 0.0f, 1.0f), step * i);
		m_game->FireEnemyBullet(startPos + d * (m_ccRadius + 40.0f), d, speed);
	}
}

void Enemy::PlayAnimation()
{
	if (!m_hasAnimation) {
		return;
	}
	switch (m_state) {
	case enState_Approach:
		m_modelRender.PlayAnimation(enAnimationClip_Run);
		break;
	case enState_Windup:
	case enState_Recover:
		m_modelRender.PlayAnimation(enAnimationClip_Idle);
		break;
	default:
		m_modelRender.PlayAnimation(enAnimationClip_Attack);
		break;
	}
}

//プレイヤーに、ダメージを与えて、後ろへはじく。
void Enemy::HitPlayer()
{
	m_player->Damage();				//シールド中や無敵中は、ダメージは入らない。
	m_player->Knockback(m_position);	//でも、はじくのは、どの場合も行う。
}

void Enemy::CheckHit()
{
	//プレイヤーの弾3発と、距離で当たり判定する。
	for (int i = 0; i < 3; i++) {
		Bullet* bullet = m_player->m_bullets[i];
		if (bullet == nullptr || !bullet->IsActive()) {
			continue;
		}
		Vector3 diff = bullet->GetPosition() - m_position;
		float diffY = diff.y;
		diff.y = 0.0f;
		if (diff.Length() < m_hitRadius && fabsf(diffY) < m_hitHeight) {
			bullet->Kill();
			m_hp--;
			PlaySE(enSound_BossHit, 0.8f);
			if (m_hp <= 0) {
				PlaySE(enSound_BossDown);
				DeleteGO(this);
			}
			return;
		}
	}
}

void Enemy::Render(RenderContext& rc)
{
	m_modelRender.Draw(rc);
}