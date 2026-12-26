#include "ui/ClickSoundPlayer.h"

#include <QAbstractButton>
#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>

#include <cmath>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <vector>

#ifdef Q_OS_WIN
#include <windows.h>
#include <mmsystem.h>
#endif

namespace craftflow::ui {
namespace {

void writeU16(std::ofstream& output, std::uint16_t value) {
    output.put(static_cast<char>(value & 0xff));
    output.put(static_cast<char>((value >> 8) & 0xff));
}

void writeU32(std::ofstream& output, std::uint32_t value) {
    output.put(static_cast<char>(value & 0xff));
    output.put(static_cast<char>((value >> 8) & 0xff));
    output.put(static_cast<char>((value >> 16) & 0xff));
    output.put(static_cast<char>((value >> 24) & 0xff));
}

std::filesystem::path nativePath(const QString& path) {
    return std::filesystem::path(QDir::cleanPath(path).toStdWString());
}

} // namespace

ClickSoundPlayer::ClickSoundPlayer(const QString& dataDirectory, QObject* parent)
    : QObject(parent) {
    m_clickFile = QDir(dataDirectory).filePath(QStringLiteral("sounds/click-soft-v2.wav"));
    if (ensureSoundFile(m_clickFile)) {
        m_clickFileNative = nativePath(m_clickFile).wstring();
    }
    QCoreApplication::instance()->installEventFilter(this);
}

bool ClickSoundPlayer::ensureSoundFile(const QString& filePath) {
    const std::filesystem::path path = nativePath(filePath);
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (std::filesystem::exists(path, error) && !error) {
        const auto size = std::filesystem::file_size(path, error);
        if (!error && size > 44) {
            return true;
        }
    }
    constexpr int sampleRate = 44100;
    constexpr int sampleCount = 1764;
    constexpr int channels = 1;
    constexpr int bitsPerSample = 16;
    constexpr int dataSize = sampleCount * channels * bitsPerSample / 8;
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        return false;
    }
    output.write("RIFF", 4);
    writeU32(output, 36 + dataSize);
    output.write("WAVE", 4);
    output.write("fmt ", 4);
    writeU32(output, 16);
    writeU16(output, 1);
    writeU16(output, channels);
    writeU32(output, sampleRate);
    writeU32(output, sampleRate * channels * bitsPerSample / 8);
    writeU16(output, channels * bitsPerSample / 8);
    writeU16(output, bitsPerSample);
    output.write("data", 4);
    writeU32(output, dataSize);
    std::uint32_t noiseState = 0x43a71f29U;
    for (int i = 0; i < sampleCount; ++i) {
        const double t = static_cast<double>(i) / sampleRate;
        noiseState = noiseState * 1664525U + 1013904223U;
        const double noise = static_cast<double>((noiseState >> 16) & 0xffffU) / 32767.5 - 1.0;
        const double transient = 0.40 * noise * std::exp(-t * 310.0);
        const double softTap = 0.18 * std::sin(2.0 * 3.14159265358979323846 * 760.0 * t) *
                               std::exp(-t * 78.0);
        const double lowBody = 0.055 * std::sin(2.0 * 3.14159265358979323846 * 185.0 * t) *
                               std::exp(-t * 102.0);
        const double sample = (transient + softTap + lowBody) * 0.68;
        const std::int16_t pcm = static_cast<std::int16_t>(
            std::max(-1.0, std::min(1.0, sample)) * 32767.0);
        writeU16(output, static_cast<std::uint16_t>(pcm));
    }
    return output.good();
}

void ClickSoundPlayer::setEnabled(bool enabled) { m_enabled = enabled; }
bool ClickSoundPlayer::isEnabled() const { return m_enabled; }

void ClickSoundPlayer::play() {
    if (!m_enabled || m_clickFileNative.empty()) {
        return;
    }
#ifdef Q_OS_WIN
    PlaySoundW(m_clickFileNative.c_str(),
               nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
#endif
}

bool ClickSoundPlayer::eventFilter(QObject* watched, QEvent* event) {
    if (!m_enabled || !event) {
        return QObject::eventFilter(watched, event);
    }
    if (auto* button = qobject_cast<QAbstractButton*>(watched)) {
        if (event->type() == QEvent::MouseButtonRelease) {
            const auto* mouseEvent = static_cast<QMouseEvent*>(event);
            if (button->isEnabled() && button->isVisible() &&
                mouseEvent->button() == Qt::LeftButton &&
                button->rect().contains(mouseEvent->position().toPoint())) {
                play();
            }
        } else if (event->type() == QEvent::KeyRelease) {
            const auto* keyEvent = static_cast<QKeyEvent*>(event);
            if (keyEvent->key() == Qt::Key_Space && !keyEvent->isAutoRepeat() &&
                button->isEnabled() && button->isVisible() && button->hasFocus()) {
                play();
            }
        } else if (event->type() == QEvent::KeyPress) {
            const auto* keyEvent = static_cast<QKeyEvent*>(event);
            const bool enterKey = keyEvent->key() == Qt::Key_Return ||
                                  keyEvent->key() == Qt::Key_Enter;
            if (enterKey && !keyEvent->isAutoRepeat() &&
                button->isEnabled() && button->isVisible() && button->hasFocus()) {
                play();
            }
        }
    } else if (auto* menu = qobject_cast<QMenu*>(watched);
               menu && event->type() == QEvent::MouseButtonRelease) {
        const auto* mouseEvent = static_cast<QMouseEvent*>(event);
        if (menu->isEnabled() && menu->isVisible() &&
            mouseEvent->button() == Qt::LeftButton &&
            menu->actionAt(mouseEvent->position().toPoint())) {
            play();
        }
    }
    return QObject::eventFilter(watched, event);
}

} // namespace craftflow::ui

