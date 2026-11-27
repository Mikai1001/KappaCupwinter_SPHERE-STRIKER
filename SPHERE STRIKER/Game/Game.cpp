#include "stdafx.h"
#include "Game.h"
#include "Player.h"
#include "Enemy.h"
#include "Bullet.h"
#include "Title.h"
#include "EnemyBullet.h"
#include "GameCamera.h"

namespace {
	//ボスの出現位置。安全だと確認できた場所だけを書く。
	const Vector3 BOSS_SPAWN_POINTS[] = {
		Vector3(0.0f, 50.0f, 800.0f),
	};
	const int BOSS_SPAWN_POINT_COUNT = sizeof(BOSS_SPAWN_POINTS) / sizeof(BOSS_SPAWN_POINTS[0]);
	const int PLAYER_LIFE = 3;	//プレイヤーのライフ。

	//ライフのハートの、位置と大きさ。画面を見ながら調整する。
	const float UI_LIFE_X = -560.0f;			//最初のハートの中心のx。
	const float UI_LIFE_Y = -300.0f;			//ハートのy。
	const float UI_LIFE_SPACING = 74.0f;		//ハートどうしの間隔。
	const float UI_LIFE_W = 64.0f;				//ハートの幅。
	const float UI_LIFE_H = 58.0f;				//ハートの高さ。

	//ボスのHPバー(枠なし)の、位置と大きさ。
	const float UI_BAR_LEFT = 68.0f;			//赤い部分の、左端のx。
	const float UI_BAR_Y = 267.0f;				//バーの中心のy。
	const float UI_BAR_W = 560.0f;				//バーの幅。
	const float UI_BAR_H = 30.0f;				//バーの高さ。

	//ターボゲージの、位置と大きさ。
	const float UI_TURBO_X = -592.0f;			//左端のx。
	const float UI_TURBO_Y = -240.0f;			//中心のy。
	const float UI_TURBO_W = 240.0f;			//幅。
	const float UI_TURBO_H = 20.0f;				//高さ。
}

Game::Game()
{
}

Game::~Game()
{
}

bool Game::Start()
{
	//ステージ。
	m_modelRender.Init("Assets/modelData/stage/stage.tkm");
	m_modelRender.Update();
	m_physicsStaticObject.CreateFromModel(
		m_modelRender.GetModel(),
		m_modelRender.GetModel().GetWorldMatrix()
	);

	//プレイヤー。
	player = NewGO<Player>(0, "player");
	player->SetMaxLife(PLAYER_LIFE);

	//ライフのハート。
	m_lifeIconCount = player->GetMaxLife();
	if (m_lifeIconCount > LIFE_ICON_MAX) {
		m_lifeIconCount = LIFE_ICON_MAX;
	}
	for (int i = 0; i < m_lifeIconCount; i++) {
		Vector3 pos(UI_LIFE_X + i * UI_LIFE_SPACING, UI_LIFE_Y, 0.0f);
		m_lifeFull[i].Init("Assets/sprite/heart_full.DDS", UI_LIFE_W, UI_LIFE_H);
		m_lifeFull[i].SetPosition(pos);
		m_lifeFull[i].Update();
		m_lifeEmpty[i].Init("Assets/sprite/heart_empty.DDS", UI_LIFE_W, UI_LIFE_H);
		m_lifeEmpty[i].SetPosition(pos);
		m_lifeEmpty[i].Update();
	}

	//ターボゲージ。暗い四角の上に、区切りを並べる。
	const float turboCellW = UI_TURBO_W / TURBO_CELL_COUNT;
	m_turboBack.Init("Assets/sprite/bar_dark.DDS", UI_TURBO_W, UI_TURBO_H);
	m_turboBack.SetPosition(Vector3(UI_TURBO_X + UI_TURBO_W * 0.5f, UI_TURBO_Y, 0.0f));
	m_turboBack.Update();
	for (int i = 0; i < TURBO_CELL_COUNT; i++) {
		//すき間が見えるように、少しだけ小さくする。
		m_turboCells[i].Init("Assets/sprite/bar_fill.DDS", turboCellW - 2.0f, UI_TURBO_H - 4.0f);
		m_turboCells[i].SetPosition(Vector3(UI_TURBO_X + turboCellW * (i + 0.5f), UI_TURBO_Y, 0.0f));
		m_turboCells[i].Update();
	}

	//ボスのHPバー。暗い四角の上に、赤い区切りを並べる。
	const float barCellW = UI_BAR_W / BOSS_CELL_COUNT;
	m_bossBarBack.Init("Assets/sprite/bar_dark.DDS", UI_BAR_W, UI_BAR_H);
	m_bossBarBack.SetPosition(Vector3(UI_BAR_LEFT + UI_BAR_W * 0.5f, UI_BAR_Y, 0.0f));
	m_bossBarBack.Update();
	for (int i = 0; i < BOSS_CELL_COUNT; i++) {
		m_bossCells[i].Init("Assets/sprite/bar_fill.DDS", barCellW, UI_BAR_H);
		m_bossCells[i].SetPosition(Vector3(UI_BAR_LEFT + barCellW * (i + 0.5f), UI_BAR_Y, 0.0f));
		m_bossCells[i].Update();
	}

	//文字の表示(ボスの番号と、シールド)。
	m_infoFont.SetPosition(Vector3(-300.0f, 250.0f, 0.0f));
	m_infoFont.SetScale(1.0f);
	m_shieldFont.SetPosition(Vector3(-600.0f, -170.0f, 0.0f));
	m_shieldFont.SetScale(1.0f);

	//カメラ、敵の弾、最初のボス。
	m_gameCamera = NewGO<GameCamera>(0, "gamecamera");
	for (int i = 0; i < ENEMY_BULLET_MAX; i++) {
		m_enemyBullets[i] = NewGO<EnemyBullet>(0, "enemybullet");
	}
	SpawnBoss(0);

	//クリアとゲームオーバーの画像。
	m_clearSprite.Init("Assets/sprite/Gameclear.DDS", 1920.0f, 1080.0f);
	m_clearSprite.Update();
	m_gameOverSprite.Init("Assets/sprite/Gameover.DDS", 1920.0f, 1080.0f);
	m_gameOverSprite.Update();

	//当たり判定を線で表示する(確認用)。
	//PhysicsWorld::GetInstance()->EnableDrawDebugWireFrame();

	m_skycube = NewGO<SkyCube>(0);
	m_skycube->SetType(enSkyCubeType_SpaceToon_2);
	m_skycube->SetScale(800.0f);
	return true;
}

bool Game::KillEnemyBulletNear(const Vector3& pos, float radius)
{
	for (int i = 0; i < ENEMY_BULLET_MAX; i++) {
		if (m_enemyBullets[i] == nullptr || !m_enemyBullets[i]->IsActive()) {
			continue;
		}
		Vector3 d = m_enemyBullets[i]->GetPosition() - pos;
		float dy = fabsf(d.y);
		d.y = 0.0f;
		//横の距離と、高さの差を、別々に見る。
		if (d.Length() < radius && dy < 100.0f) {
			m_enemyBullets[i]->Kill();
			return true;
		}
	}
	return false;
}

void Game::SpawnBoss(int index)
{
	m_displayedBossHp = -1;	//新しいボスなので、表示を作り直す。

	//出現位置の候補のうち、プレイヤーから一番遠い場所を選ぶ。
	Vector3 bestPos = BOSS_SPAWN_POINTS[0];
	float bestDistSq = -1.0f;
	for (int i = 0; i < BOSS_SPAWN_POINT_COUNT; i++) {
		Vector3 diff = BOSS_SPAWN_POINTS[i] - player->position;
		diff.y = 0.0f;
		float distSq = diff.LengthSq();
		if (distSq > bestDistSq) {
			bestDistSq = distSq;
			bestPos = BOSS_SPAWN_POINTS[i];
		}
	}

	Enemy* boss = NewGO<Enemy>(0, "enemy");
	boss->SetPosition(bestPos);
	boss->SetType(static_cast<Enemy::EnEnemyType>(index));

	wchar_t text[32];
	swprintf_s(text, L"BOSS %d / %d", index + 1, BOSS_MAX);
	m_infoFont.SetText(text);
}

void Game::FireEnemyBullet(const Vector3& pos, const Vector3& dir, float speed)
{
	for (int i = 0; i < ENEMY_BULLET_MAX; i++) {
		if (!m_enemyBullets[i]->IsActive()) {
			m_enemyBullets[i]->Fire(pos, dir, speed);
			return;
		}
	}
}

void Game::Update()
{
	m_skycube->SetPosition(player->position);
	//ゲームの状態を決める。
	if (m_state == enGameState_Play) {
		if (player->isDead) {
			m_state = enGameState_GameOver;
			player->isStop = true;
		}
		else if (m_isWaitingNext) {
			//次のボスが出るまで、2秒待つ。
			m_nextTimer -= g_gameTime->GetFrameDeltaTime();
			if (m_nextTimer <= 0.0f) {
				m_isWaitingNext = false;
				SpawnBoss(m_bossIndex);
			}
		}
		else if (Enemy::GetAliveCount() <= 0) {
			//ボスを倒した。
			m_bossIndex++;
			if (m_bossIndex >= BOSS_MAX) {
				m_state = enGameState_Clear;
				player->isStop = true;
			}
			else {
				m_isWaitingNext = true;
				m_nextTimer = 2.0f;
			}
		}
	}

	//クリアかゲームオーバーのあと、Aボタンでタイトルに戻る。
	if (m_state != enGameState_Play && g_pad[0]->IsTrigger(enButtonA)) {
		Cleanup();
		DeleteGO(this);
		NewGO<Title>(0, "title");
		return;
	}

	//ライフの表示。
	if (player != nullptr) {
		m_displayedLife = player->GetLife();
	}

	//ターボのゲージ。ためている間は増え、ターボ中は減る。
	if (player != nullptr) {
		float turboRatio = 0.0f;
		if (player->IsTurbo()) {
			turboRatio = player->GetTurboRemainRatio();
		}
		else if (player->GetTurboCooldown() <= 0.0f) {
			turboRatio = player->GetChargeRatio();
		}
		m_turboCellsDrawn = static_cast<int>(turboRatio * TURBO_CELL_COUNT + 0.001f);
		if (m_turboCellsDrawn > TURBO_CELL_COUNT) {
			m_turboCellsDrawn = TURBO_CELL_COUNT;
		}
	}

	//シールドの表示。状態が変わった時だけ作り直す。
	if (player != nullptr) {
		int shieldCode;	//100=シールド中、0〜8=使えるようになるまでの進み具合(8で使える)。
		if (player->IsShielding()) {
			shieldCode = 100;
		}
		else {
			shieldCode = static_cast<int>(player->GetShieldReadyRatio() * 8.0f);
		}
		if (shieldCode != m_displayedShield) {
			m_displayedShield = shieldCode;
			if (shieldCode == 100) {
				m_shieldFont.SetText(L"SHIELD !!");
			}
			else if (shieldCode >= 8) {
				m_shieldFont.SetText(L"SHIELD READY");
			}
			else {
				wchar_t text[32] = L"SHIELD [";
				int len = 8;
				for (int i = 0; i < 8; i++) {
					text[len++] = (i < shieldCode) ? L'#' : L'-';
				}
				text[len++] = L']';
				text[len] = L'\0';
				m_shieldFont.SetText(text);
			}
		}
	}

	//ボスのHPバー。ボスがいる間は、描く区切りの数を合わせる。
	Enemy* boss = FindGO<Enemy>("enemy");
	if (boss != nullptr) {
		m_displayedBossHp = boss->GetHp();
		//HPの割合を、区切りの数にする(1でも残っていれば、1つは描く)。
		m_bossCellsDrawn = (boss->GetHp() * BOSS_CELL_COUNT + boss->GetMaxHp() - 1) / boss->GetMaxHp();
		if (m_bossCellsDrawn > BOSS_CELL_COUNT) {
			m_bossCellsDrawn = BOSS_CELL_COUNT;
		}
		if (m_bossCellsDrawn < 0) {
			m_bossCellsDrawn = 0;
		}
	}
	else {
		m_displayedBossHp = -1;		//ボスがいない間は、バーを消す。
		m_bossCellsDrawn = 0;
	}

	m_modelRender.Update();
}

void Game::Cleanup()
{
	//プレイヤー、ボス、弾、カメラ、空を、全部片付ける。
	DeleteGO(player);

	DeleteGO(m_gameCamera);
	m_gameCamera = nullptr;

	DeleteGO(m_skycube);
	m_skycube = nullptr;

	QueryGOs<Enemy>("enemy", [](Enemy* enemy) {
		DeleteGO(enemy);
		return true;
		});

	QueryGOs<Bullet>("bullet", [](Bullet* bullet) {
		DeleteGO(bullet);
		return true;
		});

	for (int i = 0; i < ENEMY_BULLET_MAX; i++) {
		DeleteGO(m_enemyBullets[i]);
		m_enemyBullets[i] = nullptr;
	}
}

void Game::Render(RenderContext& rc)
{
	m_modelRender.Draw(rc);		//ステージ。

	m_infoFont.Draw(rc);		//「BOSS 1 / 3」。

	m_shieldFont.Draw(rc);		//シールドの状態。

	//ターボゲージ。
	m_turboBack.Draw(rc);
	for (int i = 0; i < m_turboCellsDrawn; i++) {
		m_turboCells[i].Draw(rc);
	}

	//ボスがいる間だけ、HPバーを描く。
	if (m_displayedBossHp >= 0) {
		m_bossBarBack.Draw(rc);
		for (int i = 0; i < m_bossCellsDrawn; i++) {
			m_bossCells[i].Draw(rc);
		}
	}

	//ライフのハート。残っているものは満タン、なくなったものはからっぽ。
	for (int i = 0; i < m_lifeIconCount; i++) {
		if (i < m_displayedLife) {
			m_lifeFull[i].Draw(rc);
		}
		else {
			m_lifeEmpty[i].Draw(rc);
		}
	}

	//ゲームオーバー、クリアの画像は、いちばん上に描く。
	if (m_state == enGameState_GameOver) {
		m_gameOverSprite.Draw(rc);
	}
	else if (m_state == enGameState_Clear) {
		m_clearSprite.Draw(rc);
	}
}