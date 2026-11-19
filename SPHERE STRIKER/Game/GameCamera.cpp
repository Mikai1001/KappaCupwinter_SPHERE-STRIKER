#include "stdafx.h"
#include "GameCamera.h"
#include "Player.h"
#include "Enemy.h"

namespace {
	const float TWO_PI = 6.2831853f;
	const float CAMERA_DISTANCE = 380.0f;		//注視点からカメラまでの距離。
	const float CAMERA_TARGET_HEIGHT = 80.0f;	//プレイヤーの何cm上を見るか。
	const float CAMERA_YAW_SPEED = 2.5f;		//自由カメラの、横の回る速さ。
	const float CAMERA_PITCH_SPEED = 1.5f;		//上下の動く速さ。
	const float CAMERA_PITCH_MIN = -0.05f;		//一番低い角度(マイナスで見上げる)。
	const float CAMERA_PITCH_MAX = 1.2f;
	const float LOCKON_MAX_TURN = 1.6f;			//ロックオンで回る速さの上限(ラジアン/秒。約90度)。
	const float LOCKON_LOOKUP = 0.6f;			//ボスの顔の方へ、視線を上げる割合(0〜1)。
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

	//右スティックを押し込むと、ロックオンの入り切り。
	if (g_pad[0]->IsTrigger(enButtonY)) {
		m_isLockOn = !m_isLockOn;
	}

	//上下の角度は、どちらのモードでも、右スティックで変える。
	m_pitch -= g_pad[0]->GetRStickYF() * CAMERA_PITCH_SPEED * dt;
	m_pitch = fmaxf(CAMERA_PITCH_MIN, fminf(CAMERA_PITCH_MAX, m_pitch));

	Vector3 target = m_player->position;
	target.y += CAMERA_TARGET_HEIGHT;
	Vector3 lookTarget = target;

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

	float cosPitch = cosf(m_pitch);
	Vector3 offset(CAMERA_DISTANCE * cosPitch * sinf(m_yaw),
		CAMERA_DISTANCE * sinf(m_pitch),
		-CAMERA_DISTANCE * cosPitch * cosf(m_yaw));

	g_camera3D->SetTarget(lookTarget);
	g_camera3D->SetPosition(target + offset);
	g_camera3D->Update();
}