#pragma once

#include <QObject>
#include <QString>
#include <QTranslator>

class Localization : public QObject {
    Q_OBJECT

public:
    static inline const QString kLanguageEnglish = QStringLiteral("en");
    static inline const QString kLanguagePersian = QStringLiteral("fa_IR");
    static inline const QString kSettingsKey = QStringLiteral("ui/language");
    static inline const QString kDefaultResourcePath = QStringLiteral(":/i18n/graphics_lab_fa_IR.qm");

    explicit Localization(QObject* parent = nullptr);
    explicit Localization(bool persistSettings, QObject* parent = nullptr);
    explicit Localization(const QString& settingsIniPath, QObject* parent = nullptr);
    ~Localization() override;

    static QString normalizeLanguageCode(const QString& code);
    static QString ltrIsolate(const QString& text);
    static QString ltrIsolateIfRtl(const QString& text);

    QString savedLanguage() const;
    QString currentLanguage() const;
    bool isRightToLeft() const;

    void setTranslationResourcePath(const QString& resourcePath);
    QString translationResourcePath() const;

    bool initializeFromSettings();
    bool setLanguage(const QString& code);

signals:
    void languageChanged(const QString& languageCode);

private:
    bool applyLanguage(const QString& code, bool persist);
    void saveLanguage(const QString& code) const;

    QTranslator m_translator;
    bool m_translatorInstalled = false;
    bool m_persistSettings = true;
    QString m_settingsIniPath;
    QString m_resourcePath = kDefaultResourcePath;
    QString m_currentLanguage = kLanguageEnglish;
};
