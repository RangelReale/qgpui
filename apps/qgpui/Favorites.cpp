#include "Favorites.h"

#include <QSettings>
#include <QStringList>

#include <algorithm>

namespace {

const QString kFavoritesSetting = QStringLiteral("favorites");

} // namespace

Favorites::Favorites(QObject* parent)
    : QObject(parent)
{
    const QStringList saved = QSettings().value(kFavoritesSetting).toStringList();
    m_slugs = QSet<QString>(saved.cbegin(), saved.cend());
}

void Favorites::setFavorite(const QString& slug, bool favorite)
{
    if (slug.isEmpty() || m_slugs.contains(slug) == favorite)
        return;
    if (favorite)
        m_slugs.insert(slug);
    else
        m_slugs.remove(slug);
    QStringList list(m_slugs.cbegin(), m_slugs.cend());
    std::sort(list.begin(), list.end());
    QSettings().setValue(kFavoritesSetting, list);
    emit changed(slug, favorite);
}
