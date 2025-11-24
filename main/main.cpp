#include <QApplication>
#include <QPushButton>
#include "mainwindow.h"
#include "../common/settings_manager.h"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

    // Load custom Minecraft-style font
    ConfigManager::loadCustomFont();

    main_window window;
    window.show();
    return QApplication::exec();
}
