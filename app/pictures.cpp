// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "pictures.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QPointer>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QThreadPool>

#include <KLocalizedString>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
// More than anyone shows in a night, and a bound on a huge share
constexpr int MostPictures = 20000;

QStringList readFolder(const QString &folder)
{
    static const QStringList patterns{u"*.jpg"_s, u"*.jpeg"_s, u"*.png"_s, u"*.webp"_s, u"*.avif"_s, u"*.jxl"_s, u"*.bmp"_s, u"*.gif"_s};
    QStringList found;
    QDirIterator it(folder, patterns, QDir::Files | QDir::Readable | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext() && found.size() < MostPictures) {
        const QString path = it.next();
        // Hidden folders hold thumbnails and the like
        if (!path.contains(u"/."_s)) {
            found.append(path);
        }
    }
    return found;
}

void shuffle(QStringList &files)
{
    std::shuffle(files.begin(), files.end(), *QRandomGenerator::global());
}
}

Pictures::Pictures(QObject *parent)
    : QObject(parent)
{
}

QString Pictures::folder() const
{
    return m_folder;
}

void Pictures::setFolder(const QString &folder)
{
    if (m_folder == folder) {
        return;
    }
    m_folder = folder;
    Q_EMIT folderChanged();
    reload();
}

int Pictures::count() const
{
    return int(m_files.size());
}

bool Pictures::loading() const
{
    return m_loading;
}

void Pictures::reload()
{
    const int generation = ++m_generation;
    if (!m_loading) {
        m_loading = true;
        Q_EMIT loadingChanged();
    }
    const QString folder = m_folder;
    QPointer<Pictures> self(this);
    QThreadPool::globalInstance()->start([self, folder, generation] {
        QStringList files = folder.isEmpty() ? QStringList() : readFolder(folder);
        shuffle(files);
        QMetaObject::invokeMethod(
            qApp,
            [self, files, generation] {
                if (!self || generation != self->m_generation) {
                    return;
                }
                self->m_files = files;
                self->m_position = 0;
                self->m_loading = false;
                Q_EMIT self->loadingChanged();
                Q_EMIT self->countChanged();
            },
            Qt::QueuedConnection);
    });
}

QUrl Pictures::next()
{
    if (m_files.isEmpty()) {
        return {};
    }
    if (m_position >= m_files.size()) {
        // Shuffled again, but not starting with the one just shown
        const QString last = m_files.last();
        shuffle(m_files);
        if (m_files.size() > 1 && m_files.first() == last) {
            m_files.swapItemsAt(0, m_files.size() - 1);
        }
        m_position = 0;
    }
    return QUrl::fromLocalFile(m_files.at(m_position++));
}

QVariantList Pictures::suggestions()
{
    QVariantList found;
    QStringList seen;
    const auto add = [&found, &seen](const QString &path, const QString &name) {
        const QString clean = QDir::cleanPath(path);
        if (seen.contains(clean) || !QFileInfo(clean).isDir()) {
            return;
        }
        seen.append(clean);
        found.append(QVariantMap{{u"path"_s, clean}, {u"name"_s, name}});
    };
    const QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    add(pictures, i18n("Pictures"));
    for (const QFileInfo &info : QDir(pictures).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        add(info.filePath(), i18n("Pictures: %1", info.fileName()));
    }
    // Drives and network shares mounted on this computer
    const QString user = qEnvironmentVariable("USER");
    for (const QString &base : QStringList{u"/run/media/"_s + user, u"/media"_s, u"/mnt"_s}) {
        for (const QFileInfo &info : QDir(base).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
            add(info.filePath(), info.filePath());
        }
    }
    return found;
}
