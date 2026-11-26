#pragma once
#include "Level3DRender/LevelRender.h"

enum EnGameState {
	enGameState_Play,
	enGameState_Clear,
	enGameState_GameOver,
};
class Player;
class EnemyBullet;
class GameCamera;

class Game : public IGameObject
{
public:
	Game();
	~Game();
	bool Start();
	void Update();
	void SpawnBoss(int index);
	void Render(RenderContext& rc);
	void Cleanup();
	void FireEnemyBullet(const Vector3& pos, const Vector3& dir, float speed = 500.0f);
	bool KillEnemyBulletNear(const Vector3& pos, float radius);

	Player* player = nullptr;

private:
	//ステージ、空、カメラ。
	ModelRender m_modelRender;
	PhysicsStaticObject m_physicsStaticObject;
	SkyCube* m_skycube = nullptr;
	GameCamera* m_gameCamera = nullptr;
	EnGameState m_state = enGameState_Play;

	//敵の弾(使い回し)。
	static const int ENEMY_BULLET_MAX = 16;
	EnemyBullet* m_enemyBullets[ENEMY_BULLET_MAX] = {};

	//ボスの進み方。
	static const int BOSS_MAX = 3;
	int m_bossIndex = 0;			//今、何体目か(0〜2)。
	bool m_isWaitingNext = false;	//次のボスを待っているか。
	float m_nextTimer = 0.0f;

	//画面の表示: ボスの番号と、シールド(文字)。
	FontRender m_infoFont;
	FontRender m_shieldFont;
	int m_displayedShield = -1;		//今表示しているシールドの状態。

	//画面の表示: ライフのハート(画像)。
	static const int LIFE_ICON_MAX = 5;
	SpriteRender m_lifeFull[LIFE_ICON_MAX];		//残っているライフ。
	SpriteRender m_lifeEmpty[LIFE_ICON_MAX];	//なくなったライフ。
	int m_lifeIconCount = 0;					//使うハートの数。
	int m_displayedLife = -1;					//今のライフ。

	//画面の表示: ターボゲージ(画像)。
	static const int TURBO_CELL_COUNT = 8;
	SpriteRender m_turboBack;						//背景の暗い四角。
	SpriteRender m_turboCells[TURBO_CELL_COUNT];	//区切り。
	int m_turboCellsDrawn = 0;						//描く区切りの数。

	//画面の表示: ボスのHPバー(画像、枠なし)。
	static const int BOSS_CELL_COUNT = 20;
	SpriteRender m_bossBarBack;						//背景の暗い四角。
	SpriteRender m_bossCells[BOSS_CELL_COUNT];		//赤い区切り。
	int m_bossCellsDrawn = 0;						//描く区切りの数。
	int m_displayedBossHp = -1;						//ボスのHP。-1ならボスがいない(バーを描かない)。

	//クリアとゲームオーバーの画像。
	SpriteRender m_clearSprite;
	SpriteRender m_gameOverSprite;
};