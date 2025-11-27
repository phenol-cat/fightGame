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
    void initializePlayers(QGraphicsScene *scene);
    void clearPlayers(QGraphicsScene *scene);
    void updatePhysics(qreal delta_time);
    void processInput(const QSet<int> &pressed_keys);
    void checkRespawn(qreal delta_time);
    void reset();

    // 玩家访问接口
    player_entity* player1() const { return player_1_; }
    player_entity* player2() const { return player_2_; }
    player_entity* getPlayer(PlayerId player_id) const;

    // 状态查询接口
    bool isAnyPlayerDead() const;
    bool areBothPlayersAlive() const;

    // 计分系统
    bool score_recorded = false;
    std::pair<int,int> getScore();
    void addScore(int type);

    // 角色管理接口
    void setPlayerCharacter(PlayerId player, int characterId);
    int getPlayerCharacter(PlayerId player) const;

    // 资源管理接口
    static void clearSpriteCache();

    // 依赖注入接口
    void setSkillManager(SkillManager* manager) { skill_manager_ = manager; }

signals:
    void update_score();

private:
    // 输入处理辅助方法
    void processSinglePlayerInput(player_entity *player, const QSet<int> &player_keys, const QSet<int> &pressed_keys);

    // 复活逻辑辅助方法
    void updateSinglePlayerRespawn(player_entity *player, player_entity *opponent , qreal delta_time, qreal &respawn_timer);

private:
    // 玩家对象
    player_entity *player_1_ = nullptr;
    player_entity *player_2_ = nullptr;

    // 游戏状态
    int score_1_ = 0;
    int score_2_ = 0;
    qreal respawn_timer_1_ = 0.0;
    qreal respawn_timer_2_ = 0.0;
    bool auto_respawn_ = true;

    // 角色配置
    int player1_character_ = 0; // 默认角色
    int player2_character_ = 0; // 默认角色

    // 控制配置
    QMap<PlayerId, QSet<int>> player_control_keys_;

    // 系统依赖
    SkillManager* skill_manager_ = nullptr;
};

#endif