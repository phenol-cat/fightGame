#include "player_system.h"
#include "../common/game_config.h"
#include "combat_system.h"
#include "skill_system.h"  // 包含 SkillManager 的头文件
#include <QSet>
#include <QGraphicsScene>
#include <QStringList>
#include <QDir>
#include <QFileInfo>
#include <QMap>

// 角色精灵资源缓存结构
struct CharacterSprites {
    QStringList idleFrames;
    QStringList runFrames;
    QStringList attackFrames;    // 本体攻击动作
    QStringList attackFxFrames;  // 攻击特效序列
    QStringList hitFrames;       // 受击动画帧
    QStringList skillHitFrames;  // 强化状态受击动画帧
    QString air1Frame;
    QString air2Frame;
    QString air3Frame;
    QString air4Frame;
    QString air5Frame;
    QString defendFrame;
    QStringList skillFrame;
    QStringList skillUseFrames;
    QStringList skillIdleFrames;
    QStringList skillRunFrames;
    QStringList skillAttackFrames;
    QString skillAir1Frame;
    QString skillAir2Frame;
    QString skillAir3Frame;
    QString skillAir4Frame;
    QString skillAir5Frame;
    QString skillDefendFrame;
};

// 全局缓存，避免重复加载
static QMap<int, CharacterSprites> s_characterSpriteCache;

// 资源加载辅助函数
static CharacterSprites loadCharacterSprites(int charId) {
    // 检查缓存
    if (s_characterSpriteCache.contains(charId)) {
        return s_characterSpriteCache[charId];
    }

    CharacterSprites sprites;
    const QString base = QStringLiteral(":/characters/%1").arg(charId);

    // 一次性加载所有目录的文件列表
    auto loadFrameList = [&](const QString& subDir) -> QStringList {
        QDir dir(base + "/" + subDir);
        if (!dir.exists()) return QStringList();

        QStringList files = dir.entryList({"*.png","*.PNG"}, QDir::Files, QDir::Name);
        for (QString &file : files) {
            file = dir.filePath(file); // 转换为完整路径
        }
        return files;
    };

    // 一次性获取单帧图片
    auto loadSingleFrame = [&](const QString& subDir) -> QString {
        QStringList frames = loadFrameList(subDir);
        return frames.isEmpty() ? QString() : frames.first();
    };

    // 加载所有序列帧
    sprites.idleFrames = loadFrameList("idle");
    sprites.runFrames = loadFrameList("run");
    sprites.attackFrames = loadFrameList("attack");
    sprites.attackFxFrames = loadFrameList("attackFx");
    sprites.hitFrames = loadFrameList("attacked");
    sprites.skillHitFrames = loadFrameList("skill_attacked");
    sprites.air1Frame = loadSingleFrame("air1");
    sprites.air2Frame = loadSingleFrame("air2");
    sprites.air3Frame = loadSingleFrame("air3");
    sprites.air4Frame = loadSingleFrame("air4");
    sprites.air5Frame = loadSingleFrame("air5");
    sprites.defendFrame = loadSingleFrame("defend");
    sprites.skillUseFrames = loadFrameList("skill");
    sprites.skillIdleFrames = loadFrameList("skill_idle");
    sprites.skillRunFrames = loadFrameList("skill_run");
    sprites.skillAttackFrames = loadFrameList("skill_attack");
    sprites.skillAir1Frame = loadSingleFrame("skill_air1");
    sprites.skillAir2Frame = loadSingleFrame("skill_air2");
    sprites.skillAir3Frame = loadSingleFrame("skill_air3");
    sprites.skillAir4Frame = loadSingleFrame("skill_air4");
    sprites.skillAir5Frame = loadSingleFrame("skill_air5");
    sprites.skillDefendFrame = loadSingleFrame("skill_defend");
    // 存入缓存
    s_characterSpriteCache[charId] = sprites;
    return sprites;
}

// 精灵加载辅助函数
static void loadSpritesFor(player_entity* p, int charId) {
    CharacterSprites sprites = loadCharacterSprites(charId);

    // 加载序列帧
    p->load_sprite_sequence(
        sprites.idleFrames,
        sprites.runFrames,
        sprites.attackFrames
    );
    if (!sprites.skillIdleFrames.isEmpty() ||
     !sprites.skillRunFrames.isEmpty() ||
     !sprites.skillAttackFrames.isEmpty()) {
        p->load_skill_animations(
            sprites.skillIdleFrames,
            sprites.skillRunFrames,
            sprites.skillAttackFrames
        );
     }

    // 加载防御
    if (!sprites.defendFrame.isEmpty()) {
        p->load_defend_frame(sprites.defendFrame);
    }
    if (!sprites.skillDefendFrame.isEmpty()) {
        p->load_skill_defend_frame(sprites.skillDefendFrame);
    }

    // 加载空中帧
    p->load_air_frames(
        QFileInfo(sprites.air1Frame).path(),
        QFileInfo(sprites.air2Frame).path(),
        QFileInfo(sprites.air3Frame).path(),
        QFileInfo(sprites.air4Frame).path(),
        QFileInfo(sprites.air5Frame).path()
    );
    p->load_skill_air_frames(
        QFileInfo(sprites.skillAir1Frame).path(),
        QFileInfo(sprites.skillAir2Frame).path(),
        QFileInfo(sprites.skillAir3Frame).path(),
        QFileInfo(sprites.skillAir4Frame).path(),
        QFileInfo(sprites.skillAir5Frame).path()
        );
    p->load_attack_fx_sequence(sprites.attackFxFrames);

    if (!sprites.hitFrames.isEmpty()) {
        p->load_hit_frames(sprites.hitFrames);
    }
    if (!sprites.skillHitFrames.isEmpty()) {
        p->load_skill_hit_frames(sprites.skillHitFrames);
    }
    if (!sprites.skillUseFrames.isEmpty()) {
        p->load_skill_use_frames(sprites.skillUseFrames);
    }
}

// 构造函数
PlayerManager::PlayerManager(QObject *parent)
    : QObject(parent) {
    // 初始化玩家控制键映射
    QSet<int> player1_keys;
    player1_keys << Qt::Key_W << Qt::Key_A << Qt::Key_S << Qt::Key_D << Qt::Key_J << Qt::Key_K << Qt::Key_N << Qt::Key_L;
    player_control_keys_[PlayerId::Player1] = player1_keys;

    QSet<int> player2_keys;
    player2_keys << Qt::Key_Up << Qt::Key_Down << Qt::Key_Left << Qt::Key_Right << Qt::Key_1 << Qt::Key_2 << Qt::Key_0 << Qt::Key_3;
    player_control_keys_[PlayerId::Player2] = player2_keys;
}

// 玩家管理接口实现
void PlayerManager::initializePlayers(QGraphicsScene *scene) {
    if (!scene) return;

    // 如果玩家已经存在，先清理
    clearPlayers(scene);

    // 创建玩家1（使用选定的角色）
    player_1_ = new player_entity(0, 0, player1_character_);

    // 使用玩家实际尺寸计算位置
    qreal player1_width = player_1_->get_width();

    player_1_->setPos(GameConstants::PLAYER1_START_X - player1_width / 2,
                     GameConstants::PLAYER1_START_Y);
    player_1_->set_initial_position(GameConstants::PLAYER1_START_X - player1_width / 2,
                                   GameConstants::PLAYER1_START_Y);
    scene->addItem(player_1_);

    // 创建玩家2（使用选定的角色）
    player_2_ = new player_entity(0, 0, player2_character_);

    // 使用玩家实际尺寸计算位置
    qreal player2_width = player_2_->get_width();

    player_2_->setPos(GameConstants::PLAYER2_START_X - player2_width / 2,
                     GameConstants::PLAYER2_START_Y);
    player_2_->set_initial_position(GameConstants::PLAYER2_START_X - player2_width / 2,
                                   GameConstants::PLAYER2_START_Y);

    // 设置玩家2初始朝向为左侧
    player_2_->set_facing(false);

    scene->addItem(player_2_);

    // 使用优化后的资源加载
    loadSpritesFor(player_1_, player1_character_);
    loadSpritesFor(player_2_, player2_character_);
}

void PlayerManager::clearPlayers(QGraphicsScene *scene) {
    if (!scene) return;

    // 只有在玩家对象存在时才进行清理
    if (player_1_) {
        // 重置玩家的大山相关状态
        player_1_->set_mountain_effect(false);
        player_1_->set_mountain_debuff(false, false, false, 0.0);

        // 确保玩家对象在场景中
        if (player_1_->scene() == scene) {
            scene->removeItem(player_1_);
        }
        delete player_1_;
        player_1_ = nullptr;
    }

    if (player_2_) {
        // 重置玩家的大山相关状态
        player_2_->set_mountain_effect(false);
        player_2_->set_mountain_debuff(false, false, false, 0.0);

        if (player_2_->scene() == scene) {
            scene->removeItem(player_2_);
        }
        delete player_2_;
        player_2_ = nullptr;
    }

    score_1_ = 0;
    score_2_ = 0;
    score_recorded = false;
    respawn_timer_1_ = 0.0;
    respawn_timer_2_ = 0.0;
}

void PlayerManager::updatePhysics(qreal delta_time) {
    if (player_1_) player_1_->update_physics(delta_time);
    if (player_2_) player_2_->update_physics(delta_time);
}

void PlayerManager::processInput(const QSet<int> &pressed_keys) {
    if (player_1_) processSinglePlayerInput(player_1_, player_control_keys_[PlayerId::Player1], pressed_keys);
    if (player_2_) processSinglePlayerInput(player_2_, player_control_keys_[PlayerId::Player2], pressed_keys);
}

void PlayerManager::checkRespawn(qreal delta_time) {
    if (!auto_respawn_) return;

    if (player_1_) updateSinglePlayerRespawn(player_1_,player_2_,delta_time, respawn_timer_1_);
    if (player_2_) updateSinglePlayerRespawn(player_2_,player_1_,delta_time, respawn_timer_2_);
}

void PlayerManager::reset() {
    if (player_1_) player_1_->respawn();
    if (player_2_) player_2_->respawn();

    respawn_timer_1_ = 0.0;
    respawn_timer_2_ = 0.0;
}

// 玩家访问接口实现
player_entity* PlayerManager::getPlayer(PlayerId player_id) const {
    return (player_id == PlayerId::Player1) ? player_1_ : player_2_;
}

// 状态查询接口实现
bool PlayerManager::isAnyPlayerDead() const {
    return (player_1_ && player_1_->is_dead()) ||
           (player_2_ && player_2_->is_dead());
}

bool PlayerManager::areBothPlayersAlive() const {
    return (player_1_ && !player_1_->is_dead()) &&
           (player_2_ && !player_2_->is_dead());
}

// 计分系统实现
std::pair<int,int> PlayerManager::getScore() {
    return std::make_pair(score_1_,score_2_);
}

void PlayerManager::addScore(int type) {
    switch (type) {
        case 1:
            score_1_++;
            break;
        case 2:
            score_2_++;
            break;
        default:
            break;
    }
}

// 角色管理接口实现
void PlayerManager::setPlayerCharacter(PlayerId player, int characterId) {
    if (player == PlayerId::Player1) {
        player1_character_ = characterId;
    } else {
        player2_character_ = characterId;
    }
}

int PlayerManager::getPlayerCharacter(PlayerId player) const {
    return (player == PlayerId::Player1) ? player1_character_ : player2_character_;
}

// 资源管理接口实现
void PlayerManager::clearSpriteCache() {
    s_characterSpriteCache.clear();
}

// 输入处理辅助方法实现
void PlayerManager::processSinglePlayerInput(player_entity *player, const QSet<int> &player_keys, const QSet<int> &pressed_keys) {
    if (!player || player->is_dead()) return;

    // 检查控制倒置状态
    bool control_inverted = false;
    if (skill_manager_) {
        control_inverted = skill_manager_->isControlInverted(player);
    }

    // 处理防御按键释放（先处理释放）
    bool defend_pressed = false;
    bool attack_pressed = false;

    // 处理按键按下
    for (int key : player_keys) {
        if (pressed_keys.contains(key)) {
            // 应用控制倒置映射
            int processed_key = key;
            if (control_inverted) {
                // 左右移动键倒置
                if (key == Qt::Key_A) processed_key = Qt::Key_D;
                else if (key == Qt::Key_D) processed_key = Qt::Key_A;
                else if (key == Qt::Key_Left) processed_key = Qt::Key_Right;
                else if (key == Qt::Key_Right) processed_key = Qt::Key_Left;
                // 跳跃键和下落键倒置
                else if (key == Qt::Key_K) processed_key = Qt::Key_N;
                else if (key == Qt::Key_N) processed_key = Qt::Key_K;
                else if (key == Qt::Key_2) processed_key = Qt::Key_0;
                else if (key == Qt::Key_0) processed_key = Qt::Key_2;
                // 攻击键和防御键倒置
                else if (key == Qt::Key_J) processed_key = Qt::Key_S;
                else if (key == Qt::Key_1) processed_key = Qt::Key_Down;
                else if (key == Qt::Key_S) processed_key = Qt::Key_J;
                else if (key == Qt::Key_Down) processed_key = Qt::Key_1;
            }

            switch (processed_key) {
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
                    attack_pressed = true; // 标记攻击键按下
                    break;
                case Qt::Key_L:      // 玩家1冲刺
                case Qt::Key_3:      // 玩家2冲刺
                    // 检查是否是藏狐嘤嘤且在技能期间，如果是则触发瞬移
                    if (skill_manager_ && player->get_character_id() == 0) {
                        if (skill_manager_->canFoxShadowDash(player)) {
                            skill_manager_->triggerFoxShadowDash(player);
                            break;
                        }
                    }
                    // 其他情况执行正常冲刺
                    player->set_dash_key(true);
                    break;
                case Qt::Key_S:      // 玩家1防御
                case Qt::Key_Down:   // 玩家2防御
                    defend_pressed = true;
                    break;
                case Qt::Key_W:      //玩家1技能
                case Qt::Key_Up:     //玩家2技能
                    player->set_skill_key(true);
                    player->use_skill();
                    break;
                default:
                    break;
            }
        }
    }

    // 设置攻击状态（处理向日葵女皇的蓄力逻辑）
    player->set_attack_key(attack_pressed);

    // 设置防御状态
    player->set_defend(defend_pressed);
}

// 复活逻辑辅助方法实现
void PlayerManager::updateSinglePlayerRespawn(player_entity *player, player_entity *opponent,qreal delta_time, qreal &respawn_timer) {
    if (!player) return;

    if (player->is_dead()) {
        if (!score_recorded) {
            if (opponent == player_1_) addScore(1);
            else addScore(2);
            emit(update_score());
        }
        score_recorded = true;
        respawn_timer += delta_time;
        if (respawn_timer >= GameConstants::RESPAWN_DELAY) {
            player->respawn();
            score_recorded = false;
            respawn_timer = 0.0;
        }
    } else {
        respawn_timer = 0.0;
    }
}