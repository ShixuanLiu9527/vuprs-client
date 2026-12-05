#include <QApplication>
#include <algorithm>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QFont>
#include <QFontMetrics>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QProxyStyle>
#include <QStyleOptionMenuItem>
#include <QTimer>
#include "ui/app_icon.h"
#include "ui/main_window.h"
#include "ui/theme.h"

namespace
{
    class EdgeMenuStyle : public QProxyStyle
    {
    public:
        EdgeMenuStyle() : QProxyStyle(QStringLiteral("Fusion")) {}

        QSize sizeFromContents(ContentsType type, const QStyleOption *option,
                               const QSize &size, const QWidget *widget) const override
        {
            QSize result = QProxyStyle::sizeFromContents(type, option, size, widget);
            if (type == CT_MenuBarItem)
            {
                if (const auto *item = qstyleoption_cast<const QStyleOptionMenuItem *>(option))
                {
                    if (!item->icon.isNull())
                    {
                        const int text_width =
                            QFontMetrics(item->font).horizontalAdvance(item->text);
                        const int required = 8 + 16 + 6 + text_width + 8;
                        result.setWidth(std::max(result.width(), required));
                    }
                }
            }
            return result;
        }

        void drawControl(ControlElement element, const QStyleOption *option,
                         QPainter *painter, const QWidget *widget) const override
        {
            if (element != CE_MenuBarItem)
            {
                QProxyStyle::drawControl(element, option, painter, widget);
                return;
            }
            const auto *item = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
            if (item == nullptr || item->icon.isNull())
            {
                QProxyStyle::drawControl(element, option, painter, widget);
                return;
            }

            painter->save();
            const bool selected = (item->state & State_Selected) != 0;
            if (selected)
                painter->fillRect(item->rect, item->palette.highlight());

            const int icon_side = 16;
            const QRect icon_rect(item->rect.left() + 8,
                                  item->rect.center().y() - icon_side / 2,
                                  icon_side, icon_side);
            item->icon.paint(painter, icon_rect, Qt::AlignCenter,
                             selected ? QIcon::Selected : QIcon::Normal);
            const QRect text_rect = item->rect.adjusted(8 + icon_side + 6, 0, -8, 0);
            painter->setPen(selected ? item->palette.color(QPalette::HighlightedText)
                                     : item->palette.color(QPalette::WindowText));
            painter->drawText(text_rect, Qt::AlignLeft | Qt::AlignVCenter, item->text);
            painter->restore();
        }
    };
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("VUPRS"));
    QCoreApplication::setApplicationName(QStringLiteral("VUPRS Client"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    QApplication::setStyle(new EdgeMenuStyle);
    QFont app_font;
    app_font.setFamilies({QStringLiteral("Segoe UI Variable Text"),
                          QStringLiteral("Segoe UI"),
                          QStringLiteral("Microsoft YaHei UI")});
    app_font.setPointSize(10);
    app_font.setStyleHint(QFont::SansSerif);
    app_font.setHintingPreference(QFont::PreferFullHinting);
    app_font.setStyleStrategy(QFont::PreferAntialias);
    QApplication::setFont(app_font);
    app.setWindowIcon(vuprs::client::makeAppIcon());
    app.setStyleSheet(vuprs::client::appStyleSheet());

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("VUPRS 上位机"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption host_option(QStringLiteral("host"), QStringLiteral("服务器地址"), QStringLiteral("host"));
    const QCommandLineOption port_option(QStringLiteral("port"), QStringLiteral("服务器端口"), QStringLiteral("port"));
    const QCommandLineOption connect_option(QStringLiteral("connect"), QStringLiteral("启动后自动连接"));
    const QCommandLineOption playback_option(QStringLiteral("playback"), QStringLiteral("启动后打开 .vbf 回放"), QStringLiteral("file"));
    const QCommandLineOption scan_playback_option(QStringLiteral("scan-playback"), QStringLiteral("启动后打开 .vscn 扫描回放"), QStringLiteral("file"));
    const QCommandLineOption screenshot_option(QStringLiteral("screenshot"), QStringLiteral("截图到文件后退出"), QStringLiteral("file"));
    const QCommandLineOption screenshot_delay_option(QStringLiteral("screenshot-delay"), QStringLiteral("截图前等待毫秒"), QStringLiteral("ms"), QStringLiteral("1500"));
    const QCommandLineOption tab_option(QStringLiteral("tab"), QStringLiteral("截图时标签页: 0=输出波形 1=空间扫描 2=系统状态"), QStringLiteral("index"), QStringLiteral("0"));
    parser.addOption(host_option);
    parser.addOption(port_option);
    parser.addOption(connect_option);
    parser.addOption(playback_option);
    parser.addOption(scan_playback_option);
    parser.addOption(screenshot_option);
    parser.addOption(screenshot_delay_option);
    parser.addOption(tab_option);
    parser.process(app);

    vuprs::client::MainWindow window;
    window.show();
    if (parser.isSet(connect_option))
    {
        const QString host = parser.value(host_option);
        bool port_ok = false;
        const int port = parser.value(port_option).toInt(&port_ok);
        const bool valid_port = port_ok && port >= 1 && port <= 65535;
        QTimer::singleShot(0, &window, [&window, host, port, valid_port]()
                           {
                               window.connectToServer(host.isEmpty() ? QStringLiteral("127.0.0.1") : host,
                                                      valid_port ? static_cast<quint16>(port) : 18080);
                           });
    }
    if (parser.isSet(playback_option))
    {
        const QString path = parser.value(playback_option);
        QTimer::singleShot(0, &window, [&window, path]()
                           { window.openPlayback(path); });
    }
    if (parser.isSet(scan_playback_option))
    {
        const QString path = parser.value(scan_playback_option);
        QTimer::singleShot(0, &window, [&window, path]()
                           { window.openScanPlayback(path); });
    }
    if (parser.isSet(tab_option))
    {
        bool tab_ok = false;
        const int tab = parser.value(tab_option).toInt(&tab_ok);
        window.setTabIndex(tab_ok ? tab : 0);
    }
    if (parser.isSet(screenshot_option))
    {
        bool delay_ok = false;
        const int delay = parser.value(screenshot_delay_option).toInt(&delay_ok);
        const QString path = parser.value(screenshot_option);
        QTimer::singleShot(delay_ok ? std::max(100, delay) : 1500, &window, [&window, &app, path]()
                           {
                               window.grab().save(path);
                               app.quit();
                           });
    }
    return app.exec();
}
