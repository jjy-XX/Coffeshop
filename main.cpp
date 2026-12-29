// 程序入口：创建 QApplication 与主窗口，进入 Qt 事件循环。
// 业务逻辑全部在类中，main() 只负责装配与启动（对应实验要求：
// 不把所有逻辑堆在 main() 里）。
// 启动时读取「一键同步到 bat」写入的状态文件，把 HTML 中修改后的
// 定价规则、库存与订单信息应用到桌面程序。
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QMessageBox>
#include <QStatusBar>
#include <QTimer>

#include "models/catalog_config.h"
#include "models/order_manager.h"
#include "ui/main_window.h"
#include "ui/styles.h"

namespace {

QString resolveDataDir(const QString& exeDir) {
    const QStringList candidates = {
        QDir(exeDir).filePath(QStringLiteral("data")),
        QDir(exeDir).filePath(QStringLiteral("../../data")),
        QDir(exeDir).filePath(QStringLiteral("../data")),
        QDir(QDir::currentPath()).filePath(QStringLiteral("data")),
    };
    for (const QString& c : candidates) {
        if (QFileInfo::exists(c)) return QDir::cleanPath(c);
    }
    return QDir::cleanPath(QDir(exeDir).filePath(QStringLiteral("../../data")));
}

QString resolveLogoPath(const QString& dataDir) {
    const QString projectRoot = QDir(dataDir).filePath(QStringLiteral(".."));
    const QString p = QDir(projectRoot).filePath(QStringLiteral("screenshots/logo.PNG"));
    return QFileInfo::exists(p) ? QDir::cleanPath(p) : QString();
}

QString resolveBgPath(const QString& dataDir) {
    const QString projectRoot = QDir(dataDir).filePath(QStringLiteral(".."));
    const QString p = QDir(projectRoot).filePath(QStringLiteral("screenshots/bg.jpg"));
    return QFileInfo::exists(p) ? QDir::cleanPath(p) : QString();
}

QString startupNotice() {
    const QStringList keys = {"ORDER_MODE", "ORDER_TABLE", "ORDER_PAY", "ORDER_NOTE",
                              "ORDER_STRATEGY", "ORDER_SAVING", "ORDER_TOTAL"};
    const QStringList labels = {QStringLiteral("就餐方式"), QStringLiteral("桌号"),
                                QStringLiteral("支付"), QStringLiteral("备注"),
                                QStringLiteral("优惠策略"), QStringLiteral("已减"),
                                QStringLiteral("合计")};
    QStringList parts;
    for (int i = 0; i < keys.size(); ++i) {
        const QString value = QString::fromLocal8Bit(qgetenv(keys[i].toUtf8().constData())).trimmed();
        if (!value.isEmpty()) {
            parts << (labels[i] + QStringLiteral("：") +
                      (i == 5 ? QStringLiteral("¥") : QString()) + value);
        }
    }
    if (parts.isEmpty()) return QString();
    parts.prepend(QStringLiteral("订单信息已同步"));
    return parts.join(QStringLiteral(" · "));
}

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("猫咖小栈·点单系统"));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei"), 10));
    app.setStyleSheet(coffee::QSS);

    const QString dataDir = resolveDataDir(QCoreApplication::applicationDirPath());
    std::unique_ptr<coffee::OrderManager> manager;
    try {
        manager = std::make_unique<coffee::OrderManager>(dataDir);
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, QStringLiteral("初始化失败"),
                              QStringLiteral("无法初始化订单数据：\n%1").arg(QString::fromStdString(e.what())));
        return 1;
    }

    coffee::SyncState first = coffee::readSyncState(dataDir);
    if (first.hasConfig) {
        coffee::applySyncedConfig(first.config, first.inventory, dataDir);
    }

    coffee::MainWindow win(manager.get(), resolveLogoPath(dataDir), resolveBgPath(dataDir));
    QString lastSignature = first.signature;
    QString lastNotice;

    auto refreshState = [&]() {
        const coffee::SyncState state = coffee::readSyncState(dataDir);
        if (!state.signature.isEmpty() && state.signature != lastSignature) {
            lastSignature = state.signature;
            if (state.hasConfig) {
                coffee::applySyncedConfig(state.config, state.inventory, dataDir);
                win.reloadCategoriesFromCatalog();
            } else if (!state.inventory.empty()) {
                coffee::writeInventoryFile(dataDir, state.inventory);
            }
        }
        const QString notice = state.notice.isEmpty() ? startupNotice() : state.notice;
        if (!notice.isEmpty() && notice != lastNotice) {
            lastNotice = notice;
            win.statusBar()->showMessage(notice);
        }
    };

    refreshState();
    QTimer poller(&win);
    QObject::connect(&poller, &QTimer::timeout, refreshState);
    poller.start(1500);
    win.show();
    return app.exec();
}
