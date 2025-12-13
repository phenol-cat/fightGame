# ⚔️ OUR FIGHT GAME (我们的格斗游戏)

![C++](https://img.shields.io/badge/Language-C++-blue)
![Qt](https://img.shields.io/badge/Framework-Qt-green)
![Status](https://img.shields.io/badge/Status-In%20Development-yellow)

> 一个基于 C++ 和 Qt 图形库开发的双人对战格斗游戏。

## 📖 项目简介 (Introduction)

**Our Fight Game** 是我和同学共同开发的一款 2D 格斗游戏。在这个项目中，我们探索了面向对象编程（OOP）在游戏开发中的应用，并使用 Qt 框架实现了游戏的图形渲染、通过信号与槽机制处理输入响应。

主要特点包括：
* **流畅的动画系统**：基于 Qt 的绘图事件实现。
* **双人同屏对战**：支持两名玩家在同一键盘上进行竞技。
* **判定机制**：包含攻击判定、受击反馈和血条扣除逻辑。

## 🎮 游戏截图 (Screenshots)

![游戏主界面](./screenshots/menu.png)
*游戏主菜单界面*

![战斗场景](./screenshots/gameplay.gif)
*激烈的战斗场景演示*

## 🛠️ 技术栈 (Tech Stack)

| 类别 | 技术/工具 | 说明 |
| :--- | :--- | :--- |
| **编程语言** | C++ 11/17 | 核心逻辑编写 |
| **图形库** | Qt 5 / Qt 6 | 窗口管理、绘图、事件处理 |
| **开发环境** | Qt Creator / VS Code | IDE |
| **构建工具** | QMake / CMake | 项目构建 |

## 🕹️ 操作说明 (Controls)

| 玩家 | 移动 (Move) | 攻击 (Attack) | 技能 (Skill) | 防御 (Defend) |
| :---: | :---: | :---: | :---: | :---: |
| **玩家 1** | W A S D | J | K | L |
| **玩家 2** | ↑ ↓ ← → | 1 (Num) | 2 (Num) | 3 (Num) |

## 🚀 如何运行 (Getting Started)

### 前置要求
确保你的电脑上已安装 **Qt** 开发环境和 C++ 编译器 (MinGW 或 MSVC)。

### 编译步骤

1. 克隆本项目到本地：
   ```bash
   git clone [https://github.com/your-username/our-fight-game.git](https://github.com/your-username/our-fight-game.git)
