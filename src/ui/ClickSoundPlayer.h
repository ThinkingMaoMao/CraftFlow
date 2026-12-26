#pragma once

#include <QObject>
#include <QString>

#include <string>

namespace craftflow::ui {

class ClickSoundPlayer final : public QObject {
public:
    explicit ClickSoundPlayer(const QString& dataDirectory, QObject* parent = nullptr);
    void setEnabled(bool enabled);
    bool isEnabled() const;
    void play();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    bool m_enabled = true;
    QString m_clickFile;
    std::wstring m_clickFileNative;

    static bool ensureSoundFile(const QString& filePath);
};

} // namespace craftflow::ui

