#pragma once

class Player;

class GameCamera : public IGameObject
{
public:
	bool Start();
	void Update();
	void StartClearView() { m_isClearView = true; }	//クリア時の、プレイヤーを正面から映すカメラにする。

private:
	Player* m_player = nullptr;
	float m_yaw = 0.0f;				//横の回転(ラジアン)。
	float m_pitch = 0.45f;			//上下の角度(ラジアン)。
	float m_distance = 380.0f;		//注視点からカメラまでの距離。
	bool m_isLockOn = true;			//ボスにロックオンするか(falseなら、自由に回せる)。
	bool m_isClearView = false;		//クリア時のカメラか。
};