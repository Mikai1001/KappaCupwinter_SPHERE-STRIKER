#pragma once
#include "Level3DRender/LevelRender.h"

enum EnGameState {
	enGameState_Intro,		//開始の演出(動けない、ダメージも受けない)。
	enGameState_Play,
	enGameState_Clear,
	enGameState_GameOver,
};
class Player;
class EnemyBullet;
class GameCamera;

namespace nsK2EngineLow {
	class SoundSource;
}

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
	bool IsIntro() const { return m_state == enGameState_Intro; }	//開始の演出中か。

	bool IsPaused() const
	{
		return m_isPaused;
	}

	Player* player = nullptr;

private:
	bool m_isPaused = false;

	//ステージ、空、カメラ。
	ModelRender m_modelRender;
	PhysicsStaticObject m_physicsStaticObject;
	SkyCube* m_skycube = nullptr;
	GameCamera* m_gameCamera = nullptr;
	nsK2EngineLow::SoundSource* m_bgm = nullptr;	//戦闘中のBGM。
	EnGameState m_state = enGameState_Intro;

	//開始の演出。
	float m_introTimer = 0.0f;			//ゲームが始まってからの時間(秒)。
	float m_startBannerTimer = 0.0f;	//「訓練開始」を出しておく残り時間(秒)。
	SpriteRender m_startBanner;			//「訓練開始」。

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

	//画面の表示: ライフのハート(画像)。
	static const int LIFE_ICON_MAX = 5;
	SpriteRender m_lifeFull[LIFE_ICON_MAX];
	SpriteRender m_lifeEmpty[LIFE_ICON_MAX];
	int m_lifeIconCount = 0;
	int m_displayedLife = -1;

	//画面の表示: ターボゲージ(画像)。
	static const int TURBO_CELL_COUNT = 8;
	SpriteRender m_turboBack;
	SpriteRender m_turboCells[TURBO_CELL_COUNT];
	int m_turboCellsDrawn = 0;
	FontRender m_turboLabel;		//ターボのボタンの印「B」。

	//画面の表示: シールドゲージ(画像)。
	static const int SHIELD_CELL_COUNT = 8;
	SpriteRender m_shieldBack;
	SpriteRender m_shieldCells[SHIELD_CELL_COUNT];
	int m_shieldCellsDrawn = 0;
	FontRender m_shieldLabel;		//シールドのボタンの印「R」。

	//画面の表示: ボスのHPバー(画像、枠なし)。
	static const int BOSS_CELL_COUNT = 20;
	SpriteRender m_bossBarBack;
	SpriteRender m_bossCells[BOSS_CELL_COUNT];
	int m_bossCellsDrawn = 0;
	int m_displayedBossHp = -1;		//-1ならボスがいない(バーを描かない)。

	//ポーズメニュー。
	int m_pauseIndex = 0;
	SpriteRender m_pauseResume;
	SpriteRender m_pauseTitle;
	SpriteRender m_pauseCursor;

	//終了画面(クリア・ゲームオーバー)。
	float m_endTimer = 0.0f;			//終わってからの経過時間(秒)。
	int m_menuIndex = 0;				//選んでいる項目(0=再戦、1=タイトルへ)。
	float m_prevStickY = 0.0f;			//前のフレームの、スティックの上下。
	SpriteRender m_clearBanner;			//「訓練完了」。
	SpriteRender m_failBanner;			//「訓練失敗」。
	SpriteRender m_menuRetry;			//「再戦」。
	SpriteRender m_menuTitle;			//「タイトルへ」。
	SpriteRender m_menuCursor;			//選んでいる項目の印。

	SpriteRender m_pauseSprite;
};