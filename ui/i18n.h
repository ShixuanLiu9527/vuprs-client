#ifndef VUPRS_CLIENT_I18N_H
#define VUPRS_CLIENT_I18N_H

#include <functional>
#include <QString>

namespace vuprs
{
    namespace client
    {
        class I18n
        {
        public:
            using LanguageChangedCallback = std::function<void()>;

            static void initialize(const QString &languageOverride = QString());
            static bool english();
            static QString language();
            static void saveLanguage(const QString &language);
            static void setLanguage(const QString &language);
            static void setLanguageChangedCallback(LanguageChangedCallback callback);
            static QString text(const char *source);
        };
    }
}

/** Translate a UTF-8 UI string using the current interface language. */
inline QString I18N(const char *source)
{
    return vuprs::client::I18n::text(source);
}

#endif
