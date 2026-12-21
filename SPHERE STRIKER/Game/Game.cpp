#include "stdafx.h"
#include "Game.h"
#include "Player.h"
#include "Enemy.h"
#include "Bullet.h"
#include "Title.h"
#include "EnemyBullet.h"
#include "GameCamera.h"
#include "GameSound.h"

namespace {
	//ボスの出現位置。安全だと確認できた場所だけを書く。
	const Vector3 BOSS_SPAWN_POINTS[] = {
		Vector3(0.0f, 50.0f, 2000.0f),
	};
	const int BOSS_SPAWN_POINT_COUNT = sizeof(BOSS_SPAWN_POINTS) / sizeof(BOSS_SPAWN_POINTS[0]);
	const int PLAYER_LIFE = 3;	//プレイヤーのライフ。

	//開始の演出。
	const float INTRO_WAIT = 2.5f;			//ゲーム開始から、戦闘が始まる(「訓練開始」が出る)まで(秒)。
	const float START_BANNER_TIME = 1.0f;	//「訓練開始」を出しておく時間(秒)。

	//ライフのハートの、位置と大きさ。
	const float UI_LIFE_X = -560.0f;
	const float UI_LIFE_Y = -300.0f;
	const float UI_LIFE_SPACING = 74.0f;
	const float UI_LIFE_W = 64.0f;
	const float UI_LIFE_H = 58.0f;

	//ボスのHPバー(枠なし)の、位置と大きさ。
	const float UI_BAR_LEFT = 48.0f;		//赤い部分の、左端のx。
	const float UI_BAR_Y = 480.0f;			//バーの中心のy。
	const float UI_BAR_W = 560.0f;
	const float UI_BAR_H = 30.0f;

	//ターボゲージの、位置と大きさ。
	const float UI_TURBO_X = -552.0f;
	const float UI_TURBO_Y = -240.0f;
	const float UI_TURBO_W = 240.0f;
	const float UI_TURBO_H = 20.0f;

	//シールドゲージ(ターボゲージの上)の、位置と大きさ。
	const float UI_SHIELD_X = -552.0f;
	const float UI_SHIELD_Y = -205.0f;
	const float UI_SHIELD_W = 240.0f;
	const float UI_SHIELD_H = 20.0f;

	//ボタンの印(「B」「R」)の位置。
	const float UI_LABEL_X = -612.0f;

	//終了画面(クリア・ゲームオーバー)の、時間と、位置と、大きさ。
	const float END_BANNER_DELAY = 1.0f;	//終わってから、「訓練完了/失敗」を出すまで(秒)。
	const float END_MENU_DELAY = 2.2f;		//終わってから、選択肢を出すまで(秒)。
	const float END_CONFIRM_WAIT = 0.4f;	//選択肢が出てから、決定できるまで(誤操作を防ぐ)。
	const float UI_BANNER_Y = 150.0f;
	const float UI_BANNER_W = 640.0f;
	const float UI_BANNER_H = 160.0f;
	const float UI_MENU_W = 360.0f;
	const float UI_MENU_H = 72.0f;
	const float UI_MENU_RETRY_Y = -30.0f;
	const float UI_MENU_TITLE_Y = -120.0f;
	const float UI_CURSOR_X = -230.0f;
	const float UI_CURSOR_SIZE = 56.0f;
}

Game::Game()
{
}

Game::~Game()
{
}

bool Game::Start()
{
	m_pauseSprite.Init(
		"Assets/sprite/pause.DDS",
		500.0f,
		150.0f
	);

	m_pauseSprite.SetPosition(
		Vector3(0.0f, 100.0f, 0.0f)
	);

	m_pauseSprite.Update();

	//ステージ。
	m_modelRender.Init("Assets/modelData/stage/stage.tkm");
	m_modelRender.Update();
	m_physicsStaticObject.CreateFromModel(
		m_modelRender.GetModel(),
		m_modelRender.GetModel().GetWorldMatrix()
	);

	//プレイヤー。開始の演出が終わるまで、操作できない。
	player = NewGO<Player>(0, "player");
	player->SetMaxLife(PLAYER_LIFE);
	player->isLocked = true;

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

	//文字の表示(ボスの番号)。
	m_infoFont.SetPosition(Vector3(-300.0f, 250.0f, 0.0f));
	m_infoFont.SetScale(1.0f);

	//シールドゲージ。水色の区切りを並べる。
	const float shieldCellW = UI_SHIELD_W / SHIELD_CELL_COUNT;
	m_shieldBack.Init("Assets/sprite/bar_dark.DDS", UI_SHIELD_W, UI_SHIELD_H);
	m_shieldBack.SetPosition(Vector3(UI_SHIELD_X + UI_SHIELD_W * 0.5f, UI_SHIELD_Y, 0.0f));
	m_shieldBack.Update();
	for (int i = 0; i < SHIELD_CELL_COUNT; i++) {
		m_shieldCells[i].Init("Assets/sprite/bar_fill_blue.DDS", shieldCellW - 2.0f, UI_SHIELD_H - 4.0f);
		m_shieldCells[i].SetPosition(Vector3(UI_SHIELD_X + shieldCellW * (i + 0.5f), UI_SHIELD_Y, 0.0f));
		m_shieldCells[i].Update();
	}

	//ボタンの印。使える時だけ、ゲージの左に出す。
	m_turboLabel.SetText(L"B");
	m_turboLabel.SetPosition(Vector3(UI_LABEL_X, UI_TURBO_Y + 12.0f, 0.0f));
	m_turboLabel.SetScale(1.0f);
	m_shieldLabel.SetText(L"R");
	m_shieldLabel.SetPosition(Vector3(UI_LABEL_X, UI_SHIELD_Y + 12.0f, 0.0f));
	m_shieldLabel.SetScale(1.0f);

	//「訓練開始」の画像。
	m_startBanner.Init("Assets/sprite/result_start.DDS", UI_BANNER_W, UI_BANNER_H);
	m_startBanner.SetPosition(Vector3(0.0f, UI_BANNER_Y, 0.0f));
	m_startBanner.Update();

	//終了画面の画像。「訓練完了」「訓練失敗」、選択肢、選んでいる印。
	m_clearBanner.Init("Assets/sprite/result_clear.DDS", UI_BANNER_W, UI_BANNER_H);
	m_clearBanner.SetPosition(Vector3(0.0f, UI_BANNER_Y, 0.0f));
	m_clearBanner.Update();
	m_failBanner.Init("Assets/sprite/result_fail.DDS", UI_BANNER_W, UI_BANNER_H);
	m_failBanner.SetPosition(Vector3(0.0f, UI_BANNER_Y, 0.0f));
	m_failBanner.Update();
	m_menuRetry.Init("Assets/sprite/menu_retry.DDS", UI_MENU_W, UI_MENU_H);
	m_menuRetry.SetPosition(Vector3(0.0f, UI_MENU_RETRY_Y, 0.0f));
	m_menuRetry.Update();
	m_menuTitle.Init("Assets/sprite/menu_title.DDS", UI_MENU_W, UI_MENU_H);
	m_menuTitle.SetPosition(Vector3(0.0f, UI_MENU_TITLE_Y, 0.0f));
	m_menuTitle.Update();
	m_menuCursor.Init("Assets/sprite/menu_cursor.DDS", UI_CURSOR_SIZE, UI_CURSOR_SIZE);
	m_menuCursor.SetPosition(Vector3(UI_CURSOR_X, UI_MENU_RETRY_Y, 0.0f));
	m_menuCursor.Update();

	//カメラ、敵の弾、最初のボス。
	m_gameCamera = NewGO<GameCamera>(0, "gamecamera");
	for (int i = 0; i < ENEMY_BULLET_MAX; i++) {
		m_enemyBullets[i] = NewGO<EnemyBullet>(0, "enemybullet");
	}
	SpawnBoss(0);

	//ポーズメニューの画像。
	m_pauseResume.Init("Assets/sprite/menu_resume.DDS", 360.0f, 72.0f);
	m_pauseResume.SetPosition(Vector3(0.0f, 50.0f, 0.0f));
	m_pauseResume.Update();

	m_pauseTitle.Init("Assets/sprite/menu_title.DDS", 360.0f, 72.0f);
	m_pauseTitle.SetPosition(Vector3(0.0f, -50.0f, 0.0f));
	m_pauseTitle.Update();

	m_pauseCursor.Init("Assets/sprite/menu_cursor.DDS", 56.0f, 56.0f);
	m_pauseCursor.SetPosition(Vector3(-230.0f, 50.0f, 0.0f));
	m_pauseCursor.Update();

	//当たり判定を線で表示する(確認用)。
	//PhysicsWorld::GetInstance()->EnableDrawDebugWireFrame();

	//戦闘中のBGM。
	LoadSounds();
	m_bgm = NewGO<nsK2EngineLow::SoundSource>(0);
	m_bgm->Init(enSound_GameBGM);
	m_bgm->Play(true);
	m_bgm->SetVolume(0.5f);

	m_skycube = NewGO<SkyCube>(0);
	m_skycube->SetType(enSkyCubeType_Night);
	m_skycube->SetScale(500.0f);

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
	// STARTボタンでポーズ・再開。
	if (g_pad[0]->IsTrigger(enButtonStart))
	{
		m_isPaused = !m_isPaused;

		if (m_isPaused)
		{
			m_pauseIndex = 0;
		}
	}

	// ポーズ中のメニュー操作。
	if (m_isPaused)
	{
		// 十字キー上下で選択。
		if (g_pad[0]->IsTrigger(enButtonUp) ||
			g_pad[0]->IsTrigger(enButtonDown))
		{
			m_pauseIndex = 1 - m_pauseIndex;
		}

		// カーソル位置を更新。
		float cursorY = (m_pauseIndex == 0) ? 50.0f : -50.0f;

		m_pauseCursor.SetPosition(
			Vector3(-230.0f, cursorY, 0.0f)
		);
		m_pauseCursor.Update();

		// Aボタンで決定。
		if (g_pad[0]->IsTrigger(enButtonA))
		{
			if (m_pauseIndex == 0)
			{
				// ゲーム再開。
				m_isPaused = false;
			}
			else
			{
				// タイトルへ戻る。
				Cleanup();
				DeleteGO(this);
				NewGO<Title>(0, "title");
				return;
			}
		}

		return;
	}

	const float dt = g_gameTime->GetFrameDeltaTime();

	if (m_state == enGameState_Intro) {
		//開始の演出。この間は、プレイヤーも敵も、動けず、ダメージも受けない。
		m_introTimer += dt;
		if (m_introTimer >= INTRO_WAIT) {
			//「訓練開始」と出て、戦闘が始まる。
			m_state = enGameState_Play;
			m_startBannerTimer = START_BANNER_TIME;
			player->isLocked = false;
		}
	}
	else if (m_state == enGameState_Play) {
		if (m_startBannerTimer > 0.0f) {
			m_startBannerTimer -= dt;
		}

		//ゲームの状態を決める。
		if (player->isDead) {
			//ゲームオーバー: プレイヤーが倒れる。
			m_state = enGameState_GameOver;
			m_endTimer = 0.0f;
			player->isStop = true;
			player->Fall();
			//BGMを止めて、失敗の音を鳴らす。
			if (m_bgm != nullptr) {
				DeleteGO(m_bgm);
				m_bgm = nullptr;
			}
			//PlaySE(enSound_Fail);
		}
		else if (m_isWaitingNext) {
			//次のボスが出るまで、2秒待つ。
			m_nextTimer -= dt;
			if (m_nextTimer <= 0.0f) {
				m_isWaitingNext = false;
				SpawnBoss(m_bossIndex);
			}
		}
		else if (Enemy::GetAliveCount() <= 0) {
			//ボスを倒した。
			m_bossIndex++;
			if (m_bossIndex >= BOSS_MAX) {
				//クリア: カメラが、プレイヤーの正面へ回り込む。
				m_state = enGameState_Clear;
				m_endTimer = 0.0f;
				player->isStop = true;
				if (m_gameCamera != nullptr) {
					m_gameCamera->StartClearView();
				}
				//BGMを止めて、クリアの音を鳴らす。
				if (m_bgm != nullptr) {
					DeleteGO(m_bgm);
					m_bgm = nullptr;
				}
				//PlaySE(enSound_Clear);
			}
			else {
				m_isWaitingNext = true;
				m_nextTimer = 2.0f;
			}
		}
	}
	else {
		//終了画面。少し間をおいて、選択肢を出す。
		m_endTimer += dt;
		if (m_endTimer >= END_MENU_DELAY) {
			//上下(十字キー、またはスティック)で選ぶ。
			float stickY = g_pad[0]->GetLStickYF();
			bool up = g_pad[0]->IsTrigger(enButtonUp) || (stickY > 0.6f && m_prevStickY <= 0.6f);
			bool down = g_pad[0]->IsTrigger(enButtonDown) || (stickY < -0.6f && m_prevStickY >= -0.6f);
			m_prevStickY = stickY;
			if (up || down) {
				m_menuIndex = 1 - m_menuIndex;	//選択肢は2つなので、入れ替えるだけ。
				//PlaySE(enSound_Decide, 0.6f);	//選ぶ音。
			}
			m_menuCursor.SetPosition(Vector3(UI_CURSOR_X,
				(m_menuIndex == 0) ? UI_MENU_RETRY_Y : UI_MENU_TITLE_Y, 0.0f));
			m_menuCursor.Update();

			//Aで決定(出た直後は、誤操作を防ぐため、少しだけ受け付けない)。
			if (m_endTimer >= END_MENU_DELAY + END_CONFIRM_WAIT && g_pad[0]->IsTrigger(enButtonA)) {
				
				//古いゲームオブジェクトを片付ける。
				const int selectedMenu = m_menuIndex;

				Cleanup();
				DeleteGO(this);
				if (m_menuIndex == 0) {
					NewGO<Game>(0, "game");		//再戦。
				}
				else {
					NewGO<Title>(0, "title");	//タイトルへ。
				}
				return;
			}
		}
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

	//シールドのゲージ。使っている間は減り、使えるようになるまでは増える。
	if (player != nullptr) {
		float shieldRatio = player->IsShielding()
			? player->GetShieldRemainRatio()
			: player->GetShieldReadyRatio();
		m_shieldCellsDrawn = static_cast<int>(shieldRatio * SHIELD_CELL_COUNT + 0.001f);
		if (m_shieldCellsDrawn > SHIELD_CELL_COUNT) {
			m_shieldCellsDrawn = SHIELD_CELL_COUNT;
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
	//プレイヤー、ボス、弾、カメラ、空、BGMを、全部片付ける。
	if(player != nullptr)
	{
		DeleteGO(player);
		player = nullptr;
	}

	DeleteGO(m_gameCamera);
	m_gameCamera = nullptr;

	DeleteGO(m_skycube);
	m_skycube = nullptr;

	if (m_bgm != nullptr) {
		DeleteGO(m_bgm);
		m_bgm = nullptr;
	}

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

	// ポーズメニューを表示。
	if (m_isPaused)
	{
		m_pauseResume.Draw(rc);
		m_pauseTitle.Draw(rc);
		m_pauseCursor.Draw(rc);
	}

	//ターボゲージ。
	m_turboBack.Draw(rc);
	for (int i = 0; i < m_turboCellsDrawn; i++) {
		m_turboCells[i].Draw(rc);
	}

	//シールドゲージ。
	m_shieldBack.Draw(rc);
	for (int i = 0; i < m_shieldCellsDrawn; i++) {
		m_shieldCells[i].Draw(rc);
	}

	//ボタンの印。使える時だけ出す。
	if (player != nullptr) {
		if (!player->IsTurbo() && player->GetTurboCooldown() <= 0.0f) {
			m_turboLabel.Draw(rc);
		}
		if (!player->IsShielding() && player->GetShieldReadyRatio() >= 1.0f) {
			m_shieldLabel.Draw(rc);
		}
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

	//戦闘が始まった直後は、「訓練開始」を出す。
	if ((m_state == enGameState_Intro && m_introTimer >= 0.5f) ||
		(m_state == enGameState_Play && m_startBannerTimer > 0.0f)) {
		m_startBanner.Draw(rc);
	}

	//終了画面。「訓練完了」「訓練失敗」のあとに、選択肢を出す。
	if (m_state == enGameState_Clear || m_state == enGameState_GameOver) {
		if (m_endTimer >= END_BANNER_DELAY) {
			if (m_state == enGameState_Clear) {
				m_clearBanner.Draw(rc);
			}
			else {
				m_failBanner.Draw(rc);
			}
		}
		if (m_endTimer >= END_MENU_DELAY) {
			m_menuRetry.Draw(rc);
			m_menuTitle.Draw(rc);
			m_menuCursor.Draw(rc);
		}
	}
}