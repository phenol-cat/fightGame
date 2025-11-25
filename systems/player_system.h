//
// Created by 22232 on 2025/10/21.
//

#ifndef PLAYER_MANAGER_H
#define PLAYER_MANAGER_H

#include "../entities/player_entity.h"
#include <QSet>
#include <QObject>
#include <QMap>

class SkillManager; // 前向声明

// 玩家管理类
// 负责管理游戏中的玩家对象，包括初始化、输入处理、物理更新、复活逻辑等
class PlayerManager : public QObject {
    Q_OBJECT

public:
    // 玩家标识枚举
    enum class PlayerId {
        Player1,
        Player2
    };

    // 构造函数
    explicit PlayerManager(QObject *parent = nullptr);

    // 玩家管理接口

    // 初始化玩家并在场景中添加玩家
    void initializePlayers(QGraphicsScene *scene);

    // 清理玩家对象
    void clearPlayers(QGraphicsScene *scene);

    // 更新所有玩家的物理状态
    void updatePhysics(qreal delta_time);

    // 处理玩家输入
    void processInput(const QSet<int> &pressed_keys);

    // 检查并处理玩家复活逻辑
    void checkRespawn(qreal delta_time);

    // 重置所有玩家状态
    void reset();

    // 玩家访问接口

    // 获取玩家1对象
    player_entity* player1() const { return player_1_; }

    // 获取玩家2对象
    player_entity* player2() const { return player_2_; }

    // 获取指定玩家
    player_entity* getPlayer(PlayerId player_id) const;

    // 状态查询接口

    //计分系统
    bool score_recorded = false;
    std::pair<int,int> getScore();
    void addScore(int type);

    // 检查是否有玩家死亡
    bool isAnyPlayerDead() const;

    // 检查是否两个玩家都存活
    bool areBothPlayersAlive() const;

    // 设置玩家角色
    void setPlayerCharacter(PlayerId player, int characterId);

    // 获取玩家角色
    int getPlayerCharacter(PlayerId player) const;

    // 清理精灵缓存（用于内存管理）
    static void clearSpriteCache();

    // 设置技能管理器
    void setSkillManager(SkillManager* manager) { skill_manager_ = manager; }

signals:
    void update_score();

private:
    // 处理单个玩家的输入
    void processSinglePlayerInput(player_entity *player, const QSet<int> &player_keys, const QSet<int> &pressed_keys);

    // 更新单个玩家的复活计时器
    void updateSinglePlayerRespawn(player_entity *player, player_entity *opponent , qreal delta_time, qreal &respawn_timer);

private:
    player_entity *player_1_ = nullptr;
    player_entity *player_2_ = nullptr;
    int score_1_ = 0;
    int score_2_ = 0;
    qreal respawn_timer_1_ = 0.0;
    qreal respawn_timer_2_ = 0.0;
    bool auto_respawn_ = true;

    // 玩家角色选择
    int player1_character_ = 0; // 默认角色
    int player2_character_ = 0; // 默认角色

    // 玩家控制键映射
    QMap<PlayerId, QSet<int>> player_control_keys_;

    // 技能管理器引用
    SkillManager* skill_manager_ = nullptr;

};

#endif