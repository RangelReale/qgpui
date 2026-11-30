#pragma once

#include "GameFlags.h"

#include "questports/Catalog.h"

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QSet>
#include <QUrl>

class CoverCache;

// The games of a catalog, one row each. The decoration is the game's cover, from a CoverCache.
class GameListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        SlugRole = Qt::UserRole,
        FlagsRole, // GameFlags, as int.
    };

    explicit GameListModel(CoverCache* covers, QObject* parent = nullptr);

    void setGames(QList<questports::Game> games);
    const questports::Game& game(int row) const { return m_games.at(row); }
    using QAbstractListModel::flags; // Item flags; the overload below returns the game's flags.
    GameFlags flags(int row) const;
    // Sets what this PC holds, by slug: the Steam, GOG and Epic library flags and FilesReady, next
    // to what the recipes say the stores sell.
    void setLibraries(const QHash<QString, GameFlags>& holding);
    // Sets which games are on the current headset, by slug. Empty when there is no headset.
    void setHeadset(const QHash<QString, GameFlags>& onHeadset);
    // Marks a game on the current headset as having an update. setHeadset() clears the marks.
    void setUpdateAvailable(const QString& slug);
    // Sets the user's favorites, by slug.
    void setFavorites(const QSet<QString>& favorites);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

private:
    void coverReady(const QUrl& url);

    CoverCache* m_covers;
    QList<questports::Game> m_games;
    void flagsChanged();

    QList<GameFlags> m_selling; // By row: the flags from the recipe alone.
    QHash<QString, GameFlags> m_holding;
    QHash<QString, GameFlags> m_onHeadset;
    QSet<QString> m_favorites;
    QMultiHash<QUrl, int> m_rowsByCover;
};
