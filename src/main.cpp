#include "infra/FileRepository.h"
#include "infra/AccountService.h"
#include "ui/LoginDialog.h"
#include "ui/LightPalette.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QStyleFactory>

#include <exception>

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("CraftFlow"));
    QApplication::setApplicationDisplayName(QStringLiteral("CraftFlow — AI 订单协同"));
    QApplication::setOrganizationName(QStringLiteral("CraftFlow Team"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    craftflow::ui::installLightPalette();

    try {
        QDir searchDirectory(QCoreApplication::applicationDirPath());
        QDir dataRoot(searchDirectory.filePath(QStringLiteral("data")));
        for (int depth = 0; depth < 5; ++depth) {
            if (QDir(searchDirectory.filePath(QStringLiteral("data/seed"))).exists()) {
                dataRoot = QDir(searchDirectory.filePath(QStringLiteral("data")));
                break;
            }
            if (!searchDirectory.cdUp()) {
                break;
            }
        }
        craftflow::AccountService accounts(dataRoot.filePath(QStringLiteral("runtime/accounts.csv")));
        {
            craftflow::ui::LoginDialog login(
                accounts, dataRoot.filePath(QStringLiteral("runtime")));
            if (login.exec() != QDialog::Accepted) {
                return 0;
            }
        }
        craftflow::FileRepository repository(dataRoot.filePath(QStringLiteral("runtime")),
                                             dataRoot.filePath(QStringLiteral("seed")));
        craftflow::ui::MainWindow window(std::move(repository));
        window.show();
        return application.exec();
    } catch (const craftflow::CraftFlowException& error) {
        QMessageBox::critical(nullptr, QStringLiteral("CraftFlow 启动失败"),
                              QStringLiteral("%1\n\n位置：%2").arg(error.userMessage(), error.context()));
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, QStringLiteral("CraftFlow 启动失败"),
                              QString::fromUtf8(error.what()));
    }
    return 1;
}

