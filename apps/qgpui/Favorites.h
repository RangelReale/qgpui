#pragma once

#include <QObject>
#include <QSet>
#include <QString>

// The games the user marked as favorites, to install later. Kept by slug in QSettings, so they
// outlive a new catalog; a slug the catalog no longer has stays and simply matches no game.
class Favorites : public QObject
{
    Q_OBJECT

public:
    explicit Favorites(QObject* parent = nullptr);

    bool contains(const QString& slug) const { return m_slugs.contains(slug); }
    const QSet<QString>& slugs() const { return m_slugs; }
    // Adds or removes the game, saves the list and emits changed() when it changed.
    void setFavorite(const QString& slug, bool favorite);

signals:
    void changed(const QString& slug, bool favorite);

private:
    QSet<QString> m_slugs;
};
