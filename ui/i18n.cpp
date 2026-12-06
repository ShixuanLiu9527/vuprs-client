#include "ui/i18n.h"

#include <QFile>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>

namespace
{
    QString gLanguage = QStringLiteral("zh");
    QHash<QString, QString> gEnglish;
    bool gEnglishLoaded = false;

    void loadEnglish()
    {
        if (gEnglishLoaded)
            return;
        gEnglishLoaded = true;
        QFile file(QStringLiteral(":/i18n/en.json"));
        if (!file.open(QIODevice::ReadOnly))
            return;
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
        if (!document.isObject())
            return;
        const QJsonObject object = document.object();
        for (auto it = object.begin(); it != object.end(); ++it)
            gEnglish.insert(it.key(), it.value().toString());
    }
}

void vuprs::client::I18n::initialize(const QString &languageOverride)
{
    QString language = languageOverride.trimmed().toLower();
    if (language != QStringLiteral("zh") && language != QStringLiteral("en"))
        language = QSettings().value(QStringLiteral("ui/language"), QStringLiteral("zh")).toString();
    if (language != QStringLiteral("en"))
        language = QStringLiteral("zh");
    gLanguage = language;
    if (gLanguage == QStringLiteral("en"))
        loadEnglish();
}

bool vuprs::client::I18n::english()
{
    return gLanguage == QStringLiteral("en");
}

QString vuprs::client::I18n::language()
{
    return gLanguage;
}

void vuprs::client::I18n::saveLanguage(const QString &language)
{
    const QString normalized = language == QStringLiteral("en") ? QStringLiteral("en") : QStringLiteral("zh");
    QSettings().setValue(QStringLiteral("ui/language"), normalized);
}

QString vuprs::client::I18n::text(const char *source)
{
    const QString chinese = QString::fromUtf8(source);
    if (gLanguage != QStringLiteral("en"))
        return chinese;
    loadEnglish();
    return gEnglish.value(chinese, chinese);
}
