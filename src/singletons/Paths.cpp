// SPDX-FileCopyrightText: 2018 Contributors to Chatterino <https://chatterino.com>
//
// SPDX-License-Identifier: MIT

#include "singletons/Paths.hpp"

#include "common/Modes.hpp"
#include "singletons/Settings.hpp"
#include "util/CombinePath.hpp"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

#include <cassert>
#include <vector>

using namespace std::literals;

namespace chatterino {

namespace {

bool copyRecursively(const QString &sourcePath, const QString &destinationPath)
{
    const QDir sourceDir(sourcePath);
    if (!sourceDir.exists())
    {
        return false;
    }

    if (!QDir().mkpath(destinationPath))
    {
        return false;
    }

    QDirIterator it(sourcePath, QDir::NoDotAndDotDot | QDir::AllEntries,
                    QDirIterator::Subdirectories);
    while (it.hasNext())
    {
        const auto sourceEntryPath = it.next();
        const QFileInfo sourceInfo(sourceEntryPath);
        const auto relativePath = sourceDir.relativeFilePath(sourceEntryPath);
        const auto destinationEntryPath =
            combinePath(destinationPath, relativePath);

        if (sourceInfo.isDir())
        {
            if (!QDir().mkpath(destinationEntryPath))
            {
                return false;
            }
            continue;
        }

        const auto destinationDir = QFileInfo(destinationEntryPath).dir();
        if (!destinationDir.exists() && !QDir().mkpath(destinationDir.path()))
        {
            return false;
        }

        if (QFile::exists(destinationEntryPath) &&
            !QFile::remove(destinationEntryPath))
        {
            return false;
        }

        if (!QFile::copy(sourceEntryPath, destinationEntryPath))
        {
            return false;
        }
    }

    return true;
}


}

QString Paths::flockorinoRootDirectory()
{
    const auto data =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (data.isEmpty())
    {
        return {};
    }
    return QFileInfo(data).dir().filePath("Flockorino");
}

QString Paths::legacyRootDirectory()
{
    auto path =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
#ifdef Q_OS_WIN
    if (!path.isEmpty())
    {
        path.replace("chatterino", "Chatterino");
        path += "2";
    }
#endif
    return path;
}

bool Paths::importLegacyData(const QString &from, const QString &to)
{
    bool ok = true;
    for (const auto *name : {"Themes", "Settings"})
    {
        const auto source = combinePath(from, name);
        if (QFileInfo(source).isDir())
        {
            ok = copyRecursively(source, combinePath(to, name)) && ok;
        }
    }
    return ok;
}

Paths::Paths()
    : Paths(Modes::instance())
{
}

Paths::Paths(const Modes &modes)
{
    this->initAppFilePathHash();

    this->initCheckPortable();
    this->initRootDirectory(modes);
    this->initSubDirectories();

    QStringList bases{
        QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation),
        QStandardPaths::writableLocation(
            QStandardPaths::GenericConfigLocation)};
    const auto standardData =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!standardData.isEmpty())
    {
        bases.append(QFileInfo(standardData).dir().absolutePath());
    }
    bases.removeDuplicates();
    for (const auto &base : bases)
    {
        if (base.isEmpty())
        {
            continue;
        }
        this->bluzyrinoDataDirectories.append(combinePath(base, "Bluzyrino"));
#ifndef Q_OS_WIN
        this->bluzyrinoDataDirectories.append(combinePath(base, "bluzyrino"));
#endif
    }
    if (!standardData.isEmpty())
    {
#ifdef Q_OS_WIN
        this->bluzyrinoDataDirectories.append(
            QFileInfo(standardData).dir().filePath("Chatterino2"));
#else
        this->bluzyrinoDataDirectories.append(standardData);
#endif
    }
    this->bluzyrinoDataDirectories.removeDuplicates();
}

bool Paths::createFolder(const QString &folderPath)
{
    return QDir().mkpath(folderPath);
}

bool Paths::isPortable() const
{
    return Modes::instance().isPortable;
}

QString Paths::cacheDirectory() const
{
    static const auto pathSetting = [] {
        QStringSetting cachePathSetting("/cache/path");

        cachePathSetting.connect([](const auto &newPath) {
            if (!newPath.isEmpty())
            {
                QDir().mkpath(newPath);
            }
        });

        return cachePathSetting;
    }();

    auto path = pathSetting.getValue();

    if (path.isEmpty())
    {
        return this->cacheDirectory_;
    }

    return path;
}

QString Paths::cacheFilePath(const QString &fileName) const
{
    return combinePath(this->cacheDirectory(), fileName);
}

void Paths::initAppFilePathHash()
{
    this->applicationFilePathHash =
        QCryptographicHash::hash(
            QCoreApplication::applicationFilePath().toUtf8(),
            QCryptographicHash::Sha224)
            .toBase64()
            .mid(0, 32)
            .replace("+", "-")
            .replace("/", "x");
}

void Paths::initCheckPortable()
{
    this->portable_ = QFileInfo::exists(
        combinePath(QCoreApplication::applicationDirPath(), "portable"));
}

void Paths::initRootDirectory(const Modes &modes)
{
    assert(this->portable_.has_value());

    this->rootAppDataDirectory = [&]() -> QString {

        if (modes.isPortable)
        {
            return QCoreApplication::applicationDirPath();
        }

        QString path = Paths::flockorinoRootDirectory();
        if (path.isEmpty())
        {
            throw std::runtime_error("Could not find the app data directory");
        }

        return path;
    }();
}

void Paths::initSubDirectories()
{

    assert(!this->rootAppDataDirectory.isEmpty());

    auto makePath = [&](const QString &name) -> QString {
        auto path = combinePath(this->rootAppDataDirectory, name);

        if (!QDir().mkpath(path))
        {
            throw std::runtime_error("Could not create directory \""s +
                                     path.toStdString() + "\"");
        }

        return path;
    };

    makePath("");
    this->settingsDirectory = makePath("Settings");
    this->cacheDirectory_ = makePath("Cache");
    this->messageLogDirectory = makePath("Logs");
    this->miscDirectory = makePath("Misc");
    this->twitchProfileAvatars =
        makePath(combinePath("ProfileAvatars", "twitch"));
    this->pluginsDirectory = makePath("Plugins");
    this->themesDirectory = makePath("Themes");
    this->crashdumpDirectory = makePath("Crashes");
    this->dictionariesDirectory = makePath("Dictionaries");
#ifdef Q_OS_WIN
    this->ipcDirectory = makePath("IPC");
#else

    this->ipcDirectory = "/tmp";
#endif
}

}
