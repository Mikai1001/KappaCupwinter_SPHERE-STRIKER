#pragma once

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
	void Move(float dt);
	//向きと、前かがみの処理。
	void Rotation(float dt);
	//ターボ(ためてダッシュ)の処理。
	void UpdateTurbo(float dt);
	//弾を撃つ。
	void Shoot();
	void Fall();							//倒れる(ゲームオーバーの時に呼ぶ)。
	void UpdateDown(float dt);				//倒れている最中の動き。

	bool m_isDown = false;				//倒れているか。
	bool isDead = false;
	bool isStop = false;
	bool isLocked = false;	//操作できない状態(開始の演出中など)。重力だけは効く。

	//ライフ関係。
	void Damage();						//ダメージを受ける(無敵中は無視)。
	void SetMaxLife(int life) { m_maxLife = life; m_life = life; }
	int GetLife() const { return m_life; }
	int GetMaxLife() const { return m_maxLife; }
	bool IsInvincible() const { return m_invincibleTimer > 0.0f; }

	//ターボ関係(画面の表示用)。
	float GetChargeRatio() const { return m_chargeRatio; }			//ためた割合(0〜1)。
	bool IsTurbo() const { return m_turboTimer > 0.0f; }			//ターボ中か。
	float GetTurboCooldown() const { return m_turboCooldown; }		//次のためまでの残り時間(秒)。
	float GetTurboRemainRatio() const;		//ターボの残り(0〜1)。
	//はじかれる動き。
	void Knockback(const Vector3& fromPos);		//fromPos(敵の位置)から、離れる向きにはじかれる。
	bool IsKnockback() const { return m_knockTimer > 0.0f; }

	//シールド関係。
	void UpdateShield(float dt);
	bool IsShielding() const { return m_shieldTimer > 0.0f; }
	float GetShieldReadyRatio() const;			
	float GetShieldRemainRatio() const;		//シールドの残り(0〜1)。

	//メンバ変数。
	Bullet* m_bullets[3] = { nullptr, nullptr, nullptr };
	ModelRender modelRender;	//モデルレンダ―。
	Vector3 position;			//座標。
	CharacterController characterController;  //キャラクターコントローラー。
	Vector3 moveSpeed;			//移動速度。
	Quaternion rotation;		//向き(横方向だけ。弾を撃つ向きにも使う)。

	int m_life = 3;
	int m_maxLife = 3;
	float m_invincibleTimer = 0.0f;		//無敵の残り時間(秒)。

	Vector3 m_velocityXZ;				//今の、横方向の速度(少しずつ変化させる)。
	Vector3 m_dashDir;					//ターボで進む方向。
	float m_turboTimer = 0.0f;			//ターボの残り時間。
	float m_turboCooldown = 0.0f;		//次にためられるまでの時間。
	float m_chargeTimer = 0.0f;			//ためている時間。
	float m_chargeRatio = 0.0f;			//ためた割合(0〜1)。
	bool m_isCharging = false;			//ためている最中か。
	float m_tilt = 0.0f;				//前かがみの角度(ラジアン)。
	ModelRender m_shieldRender;			//シールドのモデル。
	float m_shieldTimer = 0.0f;			//シールドの残り時間(秒)。
	float m_shieldCooldown = 0.0f;		//次に使えるまでの時間(秒)。
	Vector3 m_knockDir;					//はじかれる向き。
	float m_knockTimer = 0.0f;			//はじかれている残り時間(秒)。
};