//
// Created by 22232 on 2025/10/21.
//

#include "player_manager.h"
#include "game_constants.h"
#include "attack_manager.h"
#include <QSet>
#include <QGraphicsScene>
#include <QStringList>
#include <QDir>
#include <QFileInfo>
// —— 静态工具：列目录里的 PNG（按文件名排序）——
static QStringList listPngs(const QString& folder) {
    QDir dir(folder);
    if (!dir.exists()) return {};
    // 资源系统里也能列出文件名
    QStringList names = dir.entryList({"*.png","*.PNG"}, QDir::Files, QDir::Name);
    for (QString &name : names) name = folder + "/" + name; // 拼回成 :/assets/... 路径
    return names;
}

// 取“目录里的第一张图”
static QPixmap oneFrame(const QString& dir) {
    const QStringList files = listPngs(dir);
    if (!files.isEmpty()) return QPixmap(files.first());
    return QPixmap(); // 没有就空
}
static void loadSpritesFor(class player* p, int charId) {
    // 和你的 qrc 对应：<qresource prefix="/assets/characters">
    const QString base = QStringLiteral(":/characters/%1").arg(charId);

    const QString idleDir    = base + "/idle";
    const QString runDir     = base + "/run";
    const QString attackDir  = base + "/attack";

    // 兼容两套命名：优先 jump/fall/air；没有就用 up/down/air
    const QString jumpA = base + "/jump";
    const QString fallA = base + "/fall";
    const QString airA  = base + "/air";

    const QString upB   = base + "/up";
    const QString downB = base + "/down";

    const QString jumpDir = QDir(jumpA).exists() ? jumpA : upB;
    const QString fallDir = QDir(fallA).exists() ? fallA : downB;
    const QString airDir  = QDir(airA ).exists() ? airA  : (base + "/air"); // air 就按 air

    p->load_sprite_sequence(
        listPngs(idleDir),
        listPngs(runDir),
        listPngs(attackDir)
    );
    // 这里你已经把 load_air_frames 改为 public 了
    p->load_air_frames(jumpDir, fallDir, airDir);
}

// 构造函数
PlayerManager::PlayerManager(QObject *parent)
    : QObject(parent) {
    // 初始化玩家控制键映射
    QSet<int> player1_keys;
    player1_keys << Qt::Key_W << Qt::Key_A << Qt::Key_S << Qt::Key_D << Qt::Key_J << Qt::Key_K << Qt::Key_N << Qt::Key_L << Qt::Key_S;
    player_control_keys_[PlayerId::Player1] = player1_keys;

    QSet<int> player2_keys;
    player2_keys << Qt::Key_Up << Qt::Key_Down << Qt::Key_Left << Qt::Key_Right << Qt::Key_1 << Qt::Key_2 << Qt::Key_0 << Qt::Key_3 << Qt::Key_Down;
    player_control_keys_[PlayerId::Player2] = player2_keys;
}

// 初始化玩家并在场景中添加玩家
void PlayerManager::initializePlayers(QGraphicsScene *scene) {
    if (!scene) return;

    // 如果玩家已经存在，先清理
    clearPlayers(scene);

    // 创建玩家1（使用选定的角色）
    player_1_ = new player(GameConstants::PLAYER1_START_X - GameConstants::PLAYER_WIDTH / 2,
                          GameConstants::PLAYER1_START_Y - GameConstants::PLAYER_HEIGHT / 2,
                          player1_character_);
    player_1_->set_initial_position(GameConstants::PLAYER1_START_X - GameConstants::PLAYER_WIDTH / 2,
                                   GameConstants::PLAYER1_START_Y - GameConstants::PLAYER_HEIGHT / 2);
    scene->addItem(player_1_);

    // 创建玩家2（使用选定的角色）
    player_2_ = new player(GameConstants::PLAYER2_START_X - GameConstants::PLAYER_WIDTH / 2,
                          GameConstants::PLAYER2_START_Y - GameConstants::PLAYER_HEIGHT / 2,
                          player2_character_);
    player_2_->set_initial_position(GameConstants::PLAYER2_START_X - GameConstants::PLAYER_WIDTH / 2,
                                   GameConstants::PLAYER2_START_Y - GameConstants::PLAYER_HEIGHT / 2);

    // 设置玩家2初始朝向为左侧
    player_2_->set_facing(false);

    scene->addItem(player_2_);
    // 自动为两名玩家按角色ID加载 PNG 序列（idle/run/attack）
    loadSpritesFor(player_1_, player1_character_);
    loadSpritesFor(player_2_, player2_character_);
}

// 清理玩家对象
void PlayerManager::clearPlayers(QGraphicsScene *scene) {
    if (scene) {
        if (player_1_) {
            scene->removeItem(player_1_);
            delete player_1_;
            player_1_ = nullptr;
        }
        if (player_2_) {
            scene->removeItem(player_2_);
            delete player_2_;
            player_2_ = nullptr;
        }
    }

    respawn_timer_1_ = 0.0;
    respawn_timer_2_ = 0.0;
}

// 更新所有玩家的物理状态
void PlayerManager::updatePhysics(qreal delta_time) {
    if (player_1_) player_1_->update_physics(delta_time);
    if (player_2_) player_2_->update_physics(delta_time);
}

// 处理玩家输入
void PlayerManager::processInput(const QSet<int> &pressed_keys) {
    if (player_1_) processSinglePlayerInput(player_1_, player_control_keys_[PlayerId::Player1], pressed_keys);
    if (player_2_) processSinglePlayerInput(player_2_, player_control_keys_[PlayerId::Player2], pressed_keys);
}

// 处理单个玩家的输入
void PlayerManager::processSinglePlayerInput(player *player, const QSet<int> &player_keys, const QSet<int> &pressed_keys) {
    if (!player || player->is_dead()) return;

    // 处理防御按键释放（先处理释放）
    bool defend_pressed = false;

    // 处理按键按下
    for (int key : player_keys) {
        if (pressed_keys.contains(key)) {
            switch (key) {
                case Qt::Key_K:
                case Qt::Key_2:
                    player->move_up();
                    break;
                case Qt::Key_N:
                case Qt::Key_0:
                    player->move_down();
                    break;
                case Qt::Key_A:
                case Qt::Key_Left:
                    player->move_left();
                    break;
                case Qt::Key_D:
                case Qt::Key_Right:
                    player->move_right();
                    break;
                case Qt::Key_J:
                case Qt::Key_1:
                    player->set_attack_key(true);
                    break;
                case Qt::Key_L:      // 玩家1冲刺
                case Qt::Key_3:      // 玩家2冲刺
                    player->set_dash_key(true);
                    break;
                case Qt::Key_S:      // 玩家1防御
                case Qt::Key_Down:   // 玩家2防御
                    defend_pressed = true;
                    break;
                default:
                    break;
            }
        }
    }

    // 设置防御状态
    player->set_defend(defend_pressed);
}

// 检查并处理玩家复活逻辑
void PlayerManager::checkRespawn(qreal delta_time) {
    if (!auto_respawn_) return;

    if (player_1_) updateSinglePlayerRespawn(player_1_, delta_time, respawn_timer_1_);
    if (player_2_) updateSinglePlayerRespawn(player_2_, delta_time, respawn_timer_2_);
}

// 更新单个玩家的复活计时器
void PlayerManager::updateSinglePlayerRespawn(player *player, qreal delta_time, qreal &respawn_timer) {
    if (!player) return;

    if (player->is_dead()) {
        respawn_timer += delta_time;
        if (respawn_timer >= GameConstants::RESPAWN_DELAY) {
            player->respawn();
            respawn_timer = 0.0;
        }
    } else {
        respawn_timer = 0.0;
    }
}

// 重置所有玩家状态
void PlayerManager::reset() {
    if (player_1_) player_1_->respawn();
    if (player_2_) player_2_->respawn();

    respawn_timer_1_ = 0.0;
    respawn_timer_2_ = 0.0;
}

// 获取指定玩家
player* PlayerManager::getPlayer(PlayerId player_id) const {
    return (player_id == PlayerId::Player1) ? player_1_ : player_2_;
}

// 检查是否有玩家死亡
bool PlayerManager::isAnyPlayerDead() const {
    return (player_1_ && player_1_->is_dead()) ||
           (player_2_ && player_2_->is_dead());
}

// 检查是否两个玩家都存活
bool PlayerManager::areBothPlayersAlive() const {
    return (player_1_ && !player_1_->is_dead()) &&
           (player_2_ && !player_2_->is_dead());
}

// 设置玩家角色
void PlayerManager::setPlayerCharacter(PlayerId player, int characterId) {
    if (player == PlayerId::Player1) {
        player1_character_ = characterId;
    } else {
        player2_character_ = characterId;
    }
}

// 获取玩家角色
int PlayerManager::getPlayerCharacter(PlayerId player) const {
    return (player == PlayerId::Player1) ? player1_character_ : player2_character_;
}