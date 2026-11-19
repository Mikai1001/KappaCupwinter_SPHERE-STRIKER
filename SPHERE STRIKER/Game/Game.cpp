#include "stdafx.h"
#include "Game.h"
#include "Player.h"
#include "Enemy.h"
#include "Bullet.h"
#include "Title.h"
#include "EnemyBullet.h"
#include "GameCamera.h"

namespace {
	//安全だと確認できた、ボスの出現位置だけを書く。
	const Vector3 BOSS_SPAWN_POINTS[] = {
		Vector3(0.0f, 50.0f, 800.0f),
	};
	const int BOSS_SPAWN_POINT_COUNT = sizeof(BOSS_SPAWN_POINTS) / sizeof(BOSS_SPAWN_POINTS[0]);
	const int PLAYER_LIFE = 3;	//プレイヤーのライフ
}

Game::Game()
{
}

Game::~Game()
{
}

bool Game::Start()
{
	m_modelRender.Init("Assets/modelData/stage/stage.tkm");
	m_modelRender.Update();

	m_physicsStaticObject.CreateFromModel(
		m_modelRender.GetModel(),
		m_modelRender.GetModel().GetWorldMatrix()
	);

	player = NewGO<Player>(0, "player");
	player->SetMaxLife(PLAYER_LIFE);
	m_lifeFont.SetPosition(Vector3(-600.0f, -300.0f, 0.0f));
	m_lifeFont.SetScale(1.0f);

	m_bossHpFont.SetPosition(Vector3(250.0f, 270.0f, 0.0f));
	m_bossHpFont.SetScale(1.0f);

	m_turboFont.SetPosition(Vector3(-600.0f, -250.0f, 0.0f));
	m_turboFont.SetScale(1.0f);

	m_gameCamera = NewGO<GameCamera>(0, "gamecamera");

	for (int i = 0; i < ENEMY_BULLET_MAX; i++) {
		m_enemyBullets[i] = NewGO<EnemyBullet>(0, "enemybullet");
	}

	m_infoFont.SetPosition(Vector3(250.0f, 320.0f, 0.0f));	
	m_infoFont.SetScale(1.0f);
	SpawnBoss(0);

	m_fontRender.SetPosition(Vector3(-200.0f, 0.0f, 0.0f));
	m_fontRender.SetScale(2.0f);

	m_shieldFont.SetPosition(Vector3(-600.0f, -200.0f, 0.0f));
	m_shieldFont.SetScale(1.0f);

	m_clearSprite.Init("Assets/sprite/Gameclear.DDS", 1920.0f, 1080.0f);
	m_clearSprite.Update();
	m_gameOverSprite.Init("Assets/sprite/Gameover.DDS", 1920.0f, 1080.0f);
	m_gameOverSprite.Update();

	//当たり判定を線で表示する(確認用)。
	//PhysicsWorld::GetInstance()->EnableDrawDebugWireFrame();
	//m_skycube = NewGO<SkyCube>(0);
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

	//ゲームの状態を決める。
	if (m_state == enGameState_Play) {
		if (player->isDead) {
			m_state = enGameState_GameOver;
			player->isStop = true;
			m_fontRender.SetText(L"GAME OVER");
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
				m_fontRender.SetText(L"GAME CLEAR");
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

	//ライフの表示。変わった時だけ作り直す。
	if (player != nullptr && m_displayedLife != player->GetLife()) {
		m_displayedLife = player->GetLife();
		wchar_t text[32] = L"LIFE ";
		int len = 5;
		for (int i = 0; i < player->GetMaxLife(); i++) {
			text[len++] = (i < m_displayedLife) ? L'O' : L'-';
		}
		text[len] = L'\0';
		m_lifeFont.SetText(text);
	}

	//ターボの表示。状態が変わった時だけ作り直す。
	if (player != nullptr) {
		int code;	//100=ターボ中、101=待ち時間、0〜8=たまっている量。
		if (player->IsTurbo()) {
			code = 100;
		}
		else if (player->GetTurboCooldown() > 0.0f) {
			code = 101;
		}
		else {
			code = static_cast<int>(player->GetChargeRatio() * 8.0f);
		}
		if (code != m_displayedTurbo) {
			m_displayedTurbo = code;
			if (code == 100) {
				m_turboFont.SetText(L"TURBO !!");
			}
			else if (code == 101) {
				m_turboFont.SetText(L"TURBO ...");
			}
			else {
				wchar_t text[32] = L"TURBO [";
				int len = 7;
				for (int i = 0; i < 8; i++) {
					text[len++] = (i < code) ? L'#' : L'-';
				}
				text[len++] = L']';
				text[len] = L'\0';
				m_turboFont.SetText(text);
			}
		}

		//シールドの表示。状態が変わった時だけ作り直す。
		if (player != nullptr) {
			int code;	//100=シールド中、0〜8=使えるようになるまでの進み具合(8で使える)。
			if (player->IsShielding()) {
				code = 100;
			}
			else {
				code = static_cast<int>(player->GetShieldReadyRatio() * 8.0f);
			}
			if (code != m_displayedShield) {
				m_displayedShield = code;
				if (code == 100) {
					m_shieldFont.SetText(L"SHIELD !!");
				}
				else if (code >= 8) {
					m_shieldFont.SetText(L"SHIELD READY");
				}
				else {
					wchar_t text[32] = L"SHIELD [";
					int len = 8;
					for (int i = 0; i < 8; i++) {
						text[len++] = (i < code) ? L'#' : L'-';
					}
					text[len++] = L']';
					text[len] = L'\0';
					m_shieldFont.SetText(text);
				}
			}
		}
	}

	//ボスのHPの表示。変わった時だけ作り直す。
	Enemy* boss = FindGO<Enemy>("enemy");
	if (boss != nullptr) {
		if (m_displayedBossHp != boss->GetHp()) {
			m_displayedBossHp = boss->GetHp();
			wchar_t text[48] = L"HP ";
			int len = 3;
			for (int i = 0; i < boss->GetMaxHp() && len < 46; i++) {
				text[len++] = (i < m_displayedBossHp) ? L'#' : L'-';
			}
			text[len] = L'\0';
			m_bossHpFont.SetText(text);
		}
	}
	else if (m_displayedBossHp != -1) {
		m_displayedBossHp = -1;
		m_bossHpFont.SetText(L"");	//ボスがいない間は、消す。
	}

	m_modelRender.Update();
}

void Game::Cleanup()
{
	//プレイヤー、ボス、弾を全部片付ける。
	DeleteGO(player);

	DeleteGO(m_gameCamera);
	m_gameCamera = nullptr;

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

	m_lifeFont.Draw(rc);		//プレイヤーのライフ。

	m_bossHpFont.Draw(rc);		//ボスのHP。

	m_turboFont.Draw(rc);		//ターボのゲージ。

	m_shieldFont.Draw(rc);		//シールドの状態。

    if (m_state == enGameState_GameOver) {
		m_gameOverSprite.Draw(rc);
	}
	else if (m_state == enGameState_Clear) {
		m_clearSprite.Draw(rc);
	}
}