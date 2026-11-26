#pragma once

class Player;
class Game;

class Enemy : public IGameObject
{
public:
	//ボスの種類(数字は、何体目かと対応)。
	enum EnEnemyType {
		enEnemyType_Boss1,	//1体目: 突撃だけ。
		enEnemyType_Boss2,	//2体目: 距離をとって弾を撃つ。
		enEnemyType_Boss3,	//3体目: 殴る、弾、ジャンプ急降下。
	};
	//行動の状態。
	enum EnState {
		enState_Approach,	//近づく。
		enState_Windup,		//予備動作(1体目)、殴ったあとの間(3体目)。
		enState_Charge,		//突撃(1体目)。
		enState_Shoot,		//弾を撃つ(3体目)。
		enState_Melee,		//直接攻撃(3体目)。
		enState_Recover,	//攻撃のあとの隙。
		enState_Jump,		//ジャンプで上がる(3体目)。
		enState_Slam,		//こぶしで急降下(3体目)。
	};
	//アニメーション。
	enum EnAnimationClip {
		enAnimationClip_Idle,
		enAnimationClip_Attack,
		enAnimationClip_Run,
		enAnimationClip_Num,
	};

	Enemy();
	~Enemy();
	bool Start();
	void Update();
	void Render(RenderContext& rc);

	void SetPosition(const Vector3& pos) { m_position = pos; }
	const Vector3& GetPosition() const { return m_position; }
	float GetHitHeight() const { return m_hitHeight; }
	int GetHp() const { return m_hp; }
	int GetMaxHp() const { return m_maxhp; }
	bool IsReady() const;	//出現して、動き出す状態になったか。
	void SetType(EnEnemyType type) { m_type = type; }

	//生きている敵の数。
	static int GetAliveCount() { return s_aliveCount; }

private:
	void ThinkBoss1(const Vector3& toPlayer, float dist);
	void ThinkBoss2(const Vector3& toPlayer, float dist);
	void ThinkBoss3(const Vector3& toPlayer, float dist);
	void ChangeState(EnState state);
	void ApplyMove();
	void FireBullets(int numWays, float spreadDeg, float speed = 500.0f);	//プレイヤーを狙って撃つ。
	void FireRing(int count, float speed = 500.0f);							//全方向に円形に撃つ。
	void PlayAnimation();
	void CheckHit();
	void HitPlayer();	//プレイヤーに、ダメージを与えて、はじく。

	static int s_aliveCount;

	ModelRender m_modelRender;
	CharacterController m_characterController;
	AnimationClip m_animationClips[enAnimationClip_Num];
	bool m_hasAnimation = false;

	Vector3 m_position;
	Vector3 m_moveSpeed;
	Vector3 m_facing = Vector3(0.0f, 0.0f, 1.0f);	//向いている方向。
	Vector3 m_chargeDir;							//突撃・急降下する方向。
	Quaternion m_rotation;
	EnEnemyType m_type = enEnemyType_Boss1;
	EnState m_state = enState_Approach;

	int m_hp = 1;
	int m_maxhp = 1;
	float m_hitRadius = 80.0f;
	float m_hitHeight = 150.0f;
	float m_touchRadius = 60.0f;
	float m_ccRadius = 25.0f;

	float m_timer = 0.0f;
	float m_stateTimer = 0.0f;
	float m_shotTimer = 0.0f;
	float m_rage = 1.0f;		//怒りモードの倍率(1なら通常)。
	int m_actionCount = 0;
	bool m_actionDone = false;	//今の行動の「攻撃の瞬間」を済ませたか(Recoverでは「長い隙」の目印にも使う)。
	bool m_hitWall = false;		//壁にぶつかったか。

	Player* m_player = nullptr;
	Game* m_game = nullptr;
};