#pragma once

class Player;

class GameCamera : public IGameObject
{
public:
	bool Start();
	void Update();

private:
	Player* m_player = nullptr;
	float m_yaw = 0.0f;			//横の回転(ラジアン)。
	float m_pitch = 0.45f;		//上下の角度(ラジアン)。
	bool m_isLockOn = true;		//ボスにロックオンするか(falseなら、自由に回せる)。
};