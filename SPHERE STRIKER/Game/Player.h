#pragma once
#include "Player.h"    

class Bullet;
class Player : public IGameObject
{
public:
	Player();
	~Player();
	//更新処理。
	void Update();
	//描画処理。
	void Render(RenderContext& rc);
	//移動処理。
	void Move();
	//回転処理。
	void Rotation();
	//ステート管理。
	void ManageState();
	//アニメーションの再生。
	void PlayAnimation();
	void Shoot();
	void UpdateBullets();
	bool isDead = false;
	bool isStop = false;

	//ライフ関係。
	void Damage();						//ダメージを受ける(無敵中は無視)。
	void SetMaxLife(int life) { m_maxLife = life; m_life = life; }
	int GetLife() const { return m_life; }
	int GetMaxLife() const { return m_maxLife; }
	bool IsInvincible() const { return m_invincibleTimer > 0.0f; }

	//メンバ変数。
	Bullet* m_bullets[3] = { nullptr, nullptr, nullptr };
	ModelRender modelRender;	//モデルレンダ―。
	Vector3 position;			//座標。
	enum EnAnimationClip {		//アニメーション。
		enAnimationClip_Idle,
		enAnimationClip_Walk,
		enAnimationClip_run,
		enAnimationClip_Num,
	};
	enum EnPlayerState {        //プレイヤーの状態
		enPlayerState_Idle,
		enPlayerState_Walk,
		enPlayerState_Run,
	};
	int m_prevState = -1;		//前のフレームの状態。

	int m_life = 3;
	int m_maxLife = 3;
	float m_invincibleTimer = 0.0f;		//無敵の残り時間(秒)。

	Vector3 m_velocityXZ;			//今の、横方向の速度(少しずつ変化させる)。
	float m_yaw = 0.0f;				//向いている角度(ラジアン)。
	Vector3 m_dashDir;				//ダッシュする方向。
	float m_dashTimer = 0.0f;		//ダッシュの残り時間。
	float m_dashCooldown = 0.0f;	//次にダッシュできるまでの時間。
	AnimationClip animationClips[enAnimationClip_Num];		//アニメーションクリップ。
	CharacterController characterController;  //キャラクターコントローラー。
	Vector3 moveSpeed;		//移動速度。
	Quaternion rotation;  //クォータニオン。
	int playerState = 0;
};