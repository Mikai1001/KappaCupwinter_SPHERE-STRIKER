#include "stdafx.h"
#include "GameCamera.h"
#include "Player.h"
#include "Enemy.h"

namespace {
	const float CAMERA_PI = 3.14159265f;
	const float CAMERA_DISTANCE = 380.0f;		//注視点からカメラまでの距離。
	const float CAMERA_TARGET_HEIGHT = 80.0f;	//プレイヤーの何cm上を見るか。
	const float CAMERA_YAW_SPEED = 2.5f;		//自由カメラの、横の回る速さ。
	const float CAMERA_PITCH_SPEED = 1.5f;		//上下の動く速さ。
	const float CAMERA_PITCH_MIN = -0.05f;
	const float CAMERA_PITCH_MAX = 1.2f;
	const float LOCKON_FOLLOW_SPEED = 5.0f;		//ロックオン時、向きに追いつく速さ。
	const float LOCKON_TARGET_BLEND = 0.25f;	//注視点を、ボス側へ寄せる割合(0〜1)。
	const float LOCKON_FACE_RATIO = 0.6f;		//ボスの高さの何割を「顔」とみなすか。
	const float LOCKON_LOOKUP_BLEND = 0.6f;		//顔の高さへ、どれだけ視線を上げるか(0〜1)。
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
	const float deltaTime = g_gameTime->GetFrameDeltaTime();

	//ボタンで、ロックオンの入り切りをする(右スティックを押し込む)。
	if (g_pad[0]->IsTrigger(enButtonRB3)) {
		m_isLockOn = !m_isLockOn;
	}

	//上下の角度は、どちらのモードでも右スティックで変える。
	m_pitch -= g_pad[0]->GetRStickYF() * CAMERA_PITCH_SPEED * deltaTime;
	if (m_pitch < CAMERA_PITCH_MIN) {
		m_pitch = CAMERA_PITCH_MIN;
	}
	if (m_pitch > CAMERA_PITCH_MAX) {
		m_pitch = CAMERA_PITCH_MAX;
	}

	Vector3 target = m_player->position;
	target.y += CAMERA_TARGET_HEIGHT;
	float lookUp = 0.0f;	//視線だけ上げる量(カメラの位置は変えない)。

	Enemy* boss = FindGO<Enemy>("enemy");
	if (m_isLockOn && boss != nullptr) {
		//ボスへの向き(横方向のみ)。
		Vector3 toBoss = boss->GetPosition() - m_player->position;
		toBoss.y = 0.0f;
		if (toBoss.LengthSq() > 1.0f) {
			//プレイヤーの後ろに回り込む角度を求めて、なめらかに近づける。
			float targetYaw = atan2f(-toBoss.x, toBoss.z);
			float diff = targetYaw - m_yaw;
			while (diff > CAMERA_PI) {
				diff -= CAMERA_PI * 2.0f;
			}
			while (diff < -CAMERA_PI) {
				diff += CAMERA_PI * 2.0f;
			}
			float rate = LOCKON_FOLLOW_SPEED * deltaTime;
			if (rate > 1.0f) {
				rate = 1.0f;
			}
			m_yaw += diff * rate;

			//注視点を、少しボス側に寄せる。
			target += toBoss * LOCKON_TARGET_BLEND;

			//ボスの顔の高さへ、視線を上げる。
			float faceY = boss->GetPosition().y + boss->GetHitHeight() * LOCKON_FACE_RATIO;
			if (faceY > target.y) {
				lookUp = (faceY - target.y) * LOCKON_LOOKUP_BLEND;
			}
		}
	}
	else {
		//自由カメラ: 右スティックで横に回す。
		m_yaw -= g_pad[0]->GetRStickXF() * CAMERA_YAW_SPEED * deltaTime;
	}

	float cosPitch = cosf(m_pitch);
	Vector3 offset;
	offset.x = CAMERA_DISTANCE * cosPitch * sinf(m_yaw);
	offset.y = CAMERA_DISTANCE * sinf(m_pitch);
	offset.z = -CAMERA_DISTANCE * cosPitch * cosf(m_yaw);

	Vector3 lookTarget = target;
	lookTarget.y += lookUp;
	g_camera3D->SetTarget(lookTarget);
	g_camera3D->SetPosition(target + offset);
	g_camera3D->Update();
}