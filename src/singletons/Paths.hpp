// SPDX-FileCopyrightText: 2018 Contributors to Chatterino <https://chatterino.com>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <QString>
#include <QStringList>

#include <optional>

namespace chatterino {

class Modes;

class Paths
{
public:
    Paths();

    /// Flockorino keeps its own data folder next to the platform's app data.
    static QString flockorinoRootDirectory();
    /// The folder Moltorino and Chatterino use.
    static QString legacyRootDirectory();
    /// Copies Settings and Themes from the legacy folder into Flockorino's.
    static bool importLegacyData(const QString &from, const QString &to);
    explicit Paths(const Modes &modes);

    QString rootAppDataDirectory;

    QString settingsDirectory;

    QString messageLogDirectory;

    QString miscDirectory;

    QString crashdumpDirectory;

    QString applicationFilePathHash;

    QString twitchProfileAvatars;

    QString pluginsDirectory;

    QString themesDirectory;
    QStringList bluzyrinoDataDirectories;

    QString dictionariesDirectory;

    QString ipcDirectory;

    bool createFolder(const QString &folderPath);
    [[deprecated("use Modes::instance().portable instead")]] bool isPortable()
        const;

    QString cacheDirectory() const;

    QString cacheFilePath(const QString &fileName) const;

private:
    void initAppFilePathHash();
    void initCheckPortable();
    void initRootDirectory(const Modes &modes);
    void initSubDirectories();

    std::optional<bool> portable_;

    QString cacheDirectory_;
};

}
