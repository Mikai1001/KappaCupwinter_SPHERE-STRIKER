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

	Player* player;
private:
	ModelRender m_modelRender;
	PhysicsStaticObject m_physicsStaticObject;
	EnGameState m_state = enGameState_Play;
	FontRender m_fontRender;
	SpriteRender m_clearSprite;
	SpriteRender m_gameOverSprite;
	static const int ENEMY_BULLET_MAX = 16;
	EnemyBullet* m_enemyBullets[ENEMY_BULLET_MAX] = {};
	static const int BOSS_MAX = 3;
	int m_bossIndex = 0;			//今、何体目か(0〜2)。
	bool m_isWaitingNext = false;	//次のボスを待っているか。
	float m_nextTimer = 0.0f;
	FontRender m_infoFont;
	FontRender m_lifeFont;
	FontRender m_bossHpFont;
	FontRender m_turboFont;
	FontRender m_shieldFont;
	int m_displayedShield = -1;	//今表示しているシールドの状態(変わった時だけ作り直す)。
	int m_displayedTurbo = -1;	//今表示しているターボの状態(変わった時だけ作り直す)。
	int m_displayedBossHp = -1;	//今表示しているボスのHP(変わった時だけ作り直す)。
	int m_displayedLife = -1;	//今、表示しているライフ(変わった時だけ作り直す)。
	GameCamera* m_gameCamera = nullptr;
	//SkyCube* m_skycube = nullptr;
};

