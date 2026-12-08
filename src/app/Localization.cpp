#include "app/Localization.h"

#include <QApplication>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QSettings>

Localization::Localization(QObject* parent)
    : QObject(parent)
{
}

Localization::Localization(bool persistSettings, QObject* parent)
    : QObject(parent)
    , m_persistSettings(persistSettings)
{
}

Localization::Localization(const QString& settingsIniPath, QObject* parent)
    : QObject(parent)
    , m_persistSettings(true)
    , m_settingsIniPath(settingsIniPath)
{
}

Localization::~Localization()
{
    if (m_translatorInstalled && QCoreApplication::instance()) {
        QCoreApplication::removeTranslator(&m_translator);
        m_translatorInstalled = false;
    }
}

QString Localization::normalizeLanguageCode(const QString& code)
{
    if (code == kLanguagePersian) {
        return kLanguagePersian;
    }
    return kLanguageEnglish;
}

QString Localization::ltrIsolate(const QString& text)
{
    return QString(QChar(0x2066)) + text + QString(QChar(0x2069));
}

QString Localization::ltrIsolateIfRtl(const QString& text)
{
    return (QGuiApplication::layoutDirection() == Qt::RightToLeft)
        ? ltrIsolate(text)
        : text;
}

QString Localization::savedLanguage() const
{
    if (!m_persistSettings) {
        return kLanguageEnglish;
    }

    if (!m_settingsIniPath.isEmpty()) {
        QSettings settings(m_settingsIniPath, QSettings::IniFormat);
        return normalizeLanguageCode(settings.value(kSettingsKey, kLanguageEnglish).toString());
    }

    QSettings settings;
    return normalizeLanguageCode(settings.value(kSettingsKey, kLanguageEnglish).toString());
}

QString Localization::currentLanguage() const
{
    return m_currentLanguage;
}

bool Localization::isRightToLeft() const
{
    return m_currentLanguage == kLanguagePersian;
}

void Localization::setTranslationResourcePath(const QString& resourcePath)
{
    m_resourcePath = resourcePath;
}

QString Localization::translationResourcePath() const
{
    return m_resourcePath;
}

bool Localization::initializeFromSettings()
{
    return applyLanguage(savedLanguage(), false);
}

bool Localization::setLanguage(const QString& code)
{
    return applyLanguage(normalizeLanguageCode(code), true);
}

bool Localization::applyLanguage(const QString& code, bool persist)
{
    const QString target = normalizeLanguageCode(code);

    if (m_translatorInstalled) {
        QCoreApplication::removeTranslator(&m_translator);
        m_translatorInstalled = false;
    }

    if (target == kLanguagePersian) {
        if (m_translator.load(m_resourcePath)) {
            QCoreApplication::installTranslator(&m_translator);
            m_translatorInstalled = true;
            m_currentLanguage = kLanguagePersian;
            if (auto* app = qobject_cast<QApplication*>(QCoreApplication::instance())) {
                app->setLayoutDirection(Qt::RightToLeft);
            }
            if (persist) {
                saveLanguage(kLanguagePersian);
            }
            emit languageChanged(m_currentLanguage);
            return true;
        }

        // Safe fallback to English when Persian resource cannot be loaded.
        m_currentLanguage = kLanguageEnglish;
        if (auto* app = qobject_cast<QApplication*>(QCoreApplication::instance())) {
            app->setLayoutDirection(Qt::LeftToRight);
        }
        emit languageChanged(m_currentLanguage);
        return false;
    }

    m_currentLanguage = kLanguageEnglish;
    if (auto* app = qobject_cast<QApplication*>(QCoreApplication::instance())) {
        app->setLayoutDirection(Qt::LeftToRight);
    }
    if (persist) {
        saveLanguage(kLanguageEnglish);
    }
    emit languageChanged(m_currentLanguage);
    return true;
}

void Localization::saveLanguage(const QString& code) const
{
    if (!m_persistSettings) {
        return;
    }

    if (!m_settingsIniPath.isEmpty()) {
        QSettings settings(m_settingsIniPath, QSettings::IniFormat);
        settings.setValue(kSettingsKey, code);
        settings.sync();
        return;
    }

    QSettings settings;
    settings.setValue(kSettingsKey, code);
    settings.sync();
}
