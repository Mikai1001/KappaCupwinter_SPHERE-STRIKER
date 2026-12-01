#include "stdafx.h"
#include "GameCamera.h"
#include "Player.h"
#include "Enemy.h"

namespace {
	const float TWO_PI = 6.2831853f;
	const float CAMERA_TARGET_HEIGHT = 80.0f;	//プレイヤーの何cm上を見るか。
	const float CAMERA_YAW_SPEED = 2.5f;		//自由カメラの、横の回る速さ。
	const float CAMERA_PITCH_SPEED = 1.5f;		//上下の動く速さ。
	const float CAMERA_PITCH_MIN = -0.05f;		//一番低い角度(マイナスで見上げる)。
	const float CAMERA_PITCH_MAX = 1.2f;
	const float LOCKON_MAX_TURN = 1.6f;			//ロックオンで回る速さの上限(ラジアン/秒)。
	const float LOCKON_LOOKUP = 0.6f;			//ボスの顔の方へ、視線を上げる割合(0〜1)。

	//クリア時のカメラ。
	const float CLEAR_DISTANCE = 260.0f;		//プレイヤーに近づく距離。
	const float CLEAR_PITCH = 0.12f;			//低い位置から、少し見上げる。
	const float CLEAR_MAX_TURN = 2.0f;			//回り込む速さの上限(ラジアン/秒)。
	const float CLEAR_FOLLOW = 3.0f;			//近づく・変わる速さ。
}

bool GameCamera::Start()
{
	g_camera3D->SetNear(1.0f);
	g_camera3D->SetFar(10000.0f);
	m_player = FindGO<Player>("player");
	return true;
}

void GameCamera::Update()
{
	if (m_player == nullptr) {
		return;
	}
	const float dt = g_gameTime->GetFrameDeltaTime();

	Vector3 target = m_player->position;
	target.y += CAMERA_TARGET_HEIGHT;
	Vector3 lookTarget = target;

	if (m_isClearView) {
		//プレイヤーが向いている方向の、正面へ回り込んで、近づく。
		Vector3 front = Vector3::AxisZ;
		m_player->rotation.Apply(front);
		float diff = remainderf(atan2f(front.x, -front.z) - m_yaw, TWO_PI);
		float maxStep = CLEAR_MAX_TURN * dt;
		m_yaw += fmaxf(-maxStep, fminf(maxStep, diff * CLEAR_FOLLOW * dt));
		float follow = fminf(1.0f, CLEAR_FOLLOW * dt);
		m_pitch += (CLEAR_PITCH - m_pitch) * follow;
		m_distance += (CLEAR_DISTANCE - m_distance) * follow;
	}
	else {
		//右スティックを押し込むと、ロックオンの入り切り。
		if (g_pad[0]->IsTrigger(enButtonRB3)) {
			m_isLockOn = !m_isLockOn;
		}

		//上下の角度は、どちらのモードでも、右スティックで変える。
		m_pitch -= g_pad[0]->GetRStickYF() * CAMERA_PITCH_SPEED * dt;
		m_pitch = fmaxf(CAMERA_PITCH_MIN, fminf(CAMERA_PITCH_MAX, m_pitch));

		//ロックオン中だけ、ボスを探す(オフの間は、探さない)。
		Enemy* boss = m_isLockOn ? FindGO<Enemy>("enemy") : nullptr;
		if (boss != nullptr) {
			//プレイヤーの後ろへ回り込む。回る速さには上限をつける。
			Vector3 toBoss = boss->GetPosition() - m_player->position;
			if (fabsf(toBoss.x) + fabsf(toBoss.z) > 1.0f) {
				float diff = remainderf(atan2f(-toBoss.x, toBoss.z) - m_yaw, TWO_PI);
				float maxStep = LOCKON_MAX_TURN * dt;
				m_yaw += fmaxf(-maxStep, fminf(maxStep, diff * 5.0f * dt));
			}
			//視線だけ、ボスの顔の高さへ上げる(カメラの位置は変えない)。
			float faceY = boss->GetPosition().y + boss->GetHitHeight() * 0.6f;
			if (faceY > target.y) {
				lookTarget.y += (faceY - target.y) * LOCKON_LOOKUP;
			}
		}
		else {
			//自由カメラ: 右スティックで横に回す。
			m_yaw -= g_pad[0]->GetRStickXF() * CAMERA_YAW_SPEED * dt;
		}
	}

	float cosPitch = cosf(m_pitch);
	Vector3 offset(m_distance * cosPitch * sinf(m_yaw),
		m_distance * sinf(m_pitch),
		-m_distance * cosPitch * cosf(m_yaw));

	g_camera3D->SetTarget(lookTarget);
	g_camera3D->SetPosition(target + offset);
	g_camera3D->Update();
}