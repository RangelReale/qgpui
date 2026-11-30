#include "MainWindow.h"

#include "CoverCache.h"
#include "Favorites.h"
#include "GameDialog.h"
#include "GameListModel.h"
#include "GameSortModel.h"
#include "HeadsetConnection.h"
#include "HeadsetDialog.h"
#include "InputResolver.h"
#include "SettingsDialog.h"
#include "GameFlags.h"

#include "questports/Catalog.h"
#include "questports/GameOrder.h"
#include "gamestores/Finder.h"
#include "installer/Recipe.h"
#include "installer/ReleaseLookup.h"
#include "installer/Updates.h"
#include "qadb/Client.h"
#include "qadb/Reply.h"


#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QListView>
#include <QLocale>
#include <QMap>
#include <QMenuBar>
#include <QMessageBox>
#include <QScrollBar>
#include <QSettings>
#include <QStatusBar>
#include <QToolBar>
#include <QToolButton>
#include <QUrl>

#include <algorithm>
#include <initializer_list>

namespace {

const QString kOrderSetting = QStringLiteral("order");
// Earlier versions kept the filters here. The app now starts with every filter clear.
const QString kOldFilterGroup = QStringLiteral("filter");

// The site's names for its port types, in the order of its Type box.
const QList<std::pair<QString, const char*>> kCategories = {
    {QStringLiteral("source_port"), QT_TRANSLATE_NOOP("MainWindow", "Source ports")},
    {QStringLiteral("decompilation"), QT_TRANSLATE_NOOP("MainWindow", "Decomps")},
    {QStringLiteral("engine_recreation"), QT_TRANSLATE_NOOP("MainWindow", "Engine recreations")},
    {QStringLiteral("emulator"), QT_TRANSLATE_NOOP("MainWindow", "Emulators")},
    {QStringLiteral("wrapper"), QT_TRANSLATE_NOOP("MainWindow", "Wrappers")},
    {QStringLiteral("vr_injection"), QT_TRANSLATE_NOOP("MainWindow", "VR mods")},
    {QStringLiteral("game_mod"), QT_TRANSLATE_NOOP("MainWindow", "Game mods")},
};

const QList<std::pair<QString, const char*>> kStatuses = {
    {QStringLiteral("released"), QT_TRANSLATE_NOOP("MainWindow", "Released")},
    {QStringLiteral("playable_beta"), QT_TRANSLATE_NOOP("MainWindow", "Playable beta")},
    {QStringLiteral("in_development"), QT_TRANSLATE_NOOP("MainWindow", "In development")},
};

// A box's choice: the value it filters by, and its text.
using Choice = std::pair<QString, QString>;

// Fills a box with "any" and choices. Keeps the choice made before.
void fillChoiceBox(QComboBox* box, const QString& anyText, const QList<Choice>& choices)
{
    const QString wanted = box->currentData().toString();
    const QSignalBlocker blocker(box);
    box->clear();
    box->addItem(anyText, QString());
    for (const auto& [id, text] : choices)
        box->addItem(text, id);
    box->setCurrentIndex(qMax(0, box->findData(wanted)));
}

QString orderLabel(questports::GameOrder order)
{
    switch (order) {
    case questports::GameOrder::Title:
        return MainWindow::tr("Title");
    case questports::GameOrder::RecentlyAdded:
        return MainWindow::tr("Recently added");
    case questports::GameOrder::RecentlyReleased:
        return MainWindow::tr("Recently released");
    }
    return {};
}

// Adds a label and its box to a toolbar.
void addBox(QToolBar* toolBar, const QString& text, QComboBox* box)
{
    auto* label = new QLabel(text, toolBar);
    label->setBuddy(box);
    label->setContentsMargins(12, 0, 4, 0);
    box->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    // A label is as small as its box (macOS; see createFilterBar).
    label->setAttribute(Qt::WA_MacSmallSize, box->testAttribute(Qt::WA_MacSmallSize));
    toolBar->addWidget(label);
    toolBar->addWidget(box);
}

// Covers are mostly Steam header images (460x215) or 16:9; this fits both without much border.
constexpr QSize kCoverSize(300, 140);
constexpr int kCellPadding = 16;
constexpr int kTitleLines = 2;

// Scrolling per pixel in icon mode makes one scroll step a whole row, and a wheel notch is several
// steps, so a notch jumps about three rows. This view sets the step so that a notch moves half a row.
class GameListView : public QListView
{
public:
    using QListView::QListView;

protected:
    void updateGeometries() override
    {
        QListView::updateGeometries(); // Resets the single step.
        const int linesPerNotch = qMax(1, QApplication::wheelScrollLines());
        verticalScrollBar()->setSingleStep(qMax(1, gridSize().height() / 2 / linesPerNotch));
    }

#ifdef Q_OS_MACOS
    // Qt's item views on macOS open the current item with Cmd+O, which opens a catalog here, and
    // not with Return. Return opens the game, as on Windows.
    void keyPressEvent(QKeyEvent* event) override
    {
        if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && currentIndex().isValid()
            && state() != EditingState) {
            emit activated(currentIndex());
            return;
        }
        QListView::keyPressEvent(event);
    }
#endif
};

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_covers(new CoverCache(kCoverSize, this))
    , m_model(new GameListModel(m_covers, this))
    , m_sorted(new GameSortModel(m_model, this))
    , m_order(new QComboBox(this))
    , m_source(new QComboBox(this))
    , m_store(new QComboBox(this))
    , m_onHeadset(new QComboBox(this))
    , m_selfContained(new QCheckBox(tr("Self-&contained only"), this))
    , m_favoritesOnly(new QCheckBox(tr("Favorit&es only"), this))
    , m_runsOn(new QComboBox(this))
    , m_vrStyle(new QComboBox(this))
    , m_noPcNeeded(new QCheckBox(tr("&No PC needed"), this))
    , m_category(new QComboBox(this))
    , m_developer(new QComboBox(this))
    , m_portStatus(new QComboBox(this))
    , m_view(new GameListView(this))
    , m_status(new QLabel(this))
    , m_headset(new HeadsetConnection(this))
    , m_releases(new installer::ReleaseLookup(this))
    , m_favorites(new Favorites(this))
    , m_headsetStatus(new QToolButton(this))
{
    setWindowTitle(QStringLiteral("QGPUI"));

    m_view->setModel(m_sorted);
    m_view->setViewMode(QListView::IconMode);
    m_view->setIconSize(kCoverSize);
    m_view->setGridSize(QSize(kCoverSize.width() + kCellPadding,
                              kCoverSize.height() + kTitleLines * m_view->fontMetrics().lineSpacing() + kCellPadding));
    m_view->setResizeMode(QListView::Adjust);
    m_view->setMovement(QListView::Static);
    m_view->setWrapping(true);
    m_view->setWordWrap(true);
    m_view->setTextElideMode(Qt::ElideRight);
    m_view->setUniformItemSizes(true);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setCentralWidget(m_view);

    QMenu* file = menuBar()->addMenu(tr("&File"));
    file->addAction(tr("&Reload"), QKeySequence::Refresh, this, &MainWindow::reloadCatalog);
#ifndef Q_OS_MACOS
    // On macOS, Qt moves Settings and Exit into the application menu, as "Settings…" and "Quit QGPUI".
    // These separators would then end the File menu.
    file->addSeparator();
#endif
    QAction* settings = file->addAction(tr("&Settings..."), QKeySequence::Preferences, this, [this] {
        SettingsDialog dialog(this);
        // The files folder may have changed.
        if (dialog.exec() == QDialog::Accepted)
            findLibraries();
    });
    settings->setMenuRole(QAction::PreferencesRole);
    // On macOS, Qt moves this into the application menu, below About.
    QAction* checkForUpdates = file->addAction(tr("Check for &Updates..."), this,
                                               &MainWindow::checkForUpdatesRequested);
    checkForUpdates->setMenuRole(QAction::ApplicationSpecificRole);
#ifndef Q_OS_MACOS
    file->addSeparator();
#endif
    QAction* quit = file->addAction(tr("E&xit"), QKeySequence::Quit, this, &QWidget::close);
    quit->setMenuRole(QAction::QuitRole);
#ifdef Q_OS_MACOS
    // Every Mac app has "About <name>" first in its application menu, where Qt moves this action.
    QAction* about = file->addAction(tr("About QGPUI"), this, [this] {
        QMessageBox::about(this, tr("About QGPUI"),
                           tr("<b>QGPUI</b> %1<p>Installs QuestPorts games on a Meta Quest headset.</p>")
                               .arg(QCoreApplication::applicationVersion()));
    });
    about->setMenuRole(QAction::AboutRole);
#endif

    QMenu* game = menuBar()->addMenu(tr("&Game"));
    m_openGameAction = game->addAction(tr("&Open"), this, &MainWindow::openGame);
    m_openGameAction->setStatusTip(tr("Open the selected game: its files, its state on the headset, and Install"));
    m_view->setContextMenuPolicy(Qt::ActionsContextMenu);
    m_view->addAction(m_openGameAction);
    m_favoriteAction = game->addAction(tr("&Favorite"));
    m_favoriteAction->setCheckable(true);
    m_favoriteAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_D));
    m_favoriteAction->setStatusTip(tr("Mark the selected game as a favorite, to install later"));
    connect(m_favoriteAction, &QAction::triggered, this, [this](bool checked) {
        if (const questports::Game* game = selectedGame())
            m_favorites->setFavorite(game->slug, checked);
    });
    m_view->addAction(m_favoriteAction);
    m_model->setFavorites(m_favorites->slugs());
    connect(m_favorites, &Favorites::changed, this, [this] {
        m_model->setFavorites(m_favorites->slugs());
        if (m_sorted->filter().favoritesOnly)
            m_sorted->refilter();
        updateGameActions();
    });
    // Double-click or Enter.
    connect(m_view, &QListView::activated, this, &MainWindow::openGameAt);
    // Not currentChanged: the view sends it before it selects the item, so the game would still
    // count as unselected and Open would stay disabled.
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged, this, &MainWindow::updateGameActions);
    connect(m_sorted, &QAbstractItemModel::modelReset, this, &MainWindow::updateGameActions);
    updateGameActions();

#ifdef Q_OS_MACOS
    // Every Mac app has a Window menu with these two commands.
    QMenu* window = menuBar()->addMenu(tr("&Window"));
    window->addAction(tr("Minimize"), QKeySequence(Qt::CTRL | Qt::Key_M), this, &QWidget::showMinimized);
    window->addAction(tr("Zoom"), this, [this] { isMaximized() ? showNormal() : showMaximized(); });
#endif

    createToolBar();
    // macOS: the toolbars share the title bar's background, as in native apps.
    setUnifiedTitleAndToolBarOnMac(true);
    statusBar()->addWidget(m_status, 1);

    // The headset connection, at the right of the status bar. A click opens the Headset dialog.
    m_headsetStatus->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_headsetStatus->setAutoRaise(true);
    m_headsetStatus->setIconSize(QSize(12, 12));
    connect(m_headsetStatus, &QToolButton::clicked, this, &MainWindow::showHeadsetDialog);
    statusBar()->addPermanentWidget(m_headsetStatus);

    connect(m_headset, &HeadsetConnection::statusChanged, this, &MainWindow::updateHeadsetStatus);
    connect(m_headset, &HeadsetConnection::statusChanged, this, [this] {
        // Only a change of headset or readiness needs a new look at its packages.
        const QString serial = m_headset->isReady() ? m_headset->currentSerial() : QString();
        if (serial != m_headsetQuerySerial)
            findHeadsetGames();
    });
    updateHeadsetStatus();
    m_headset->start();
}

void MainWindow::createToolBar()
{
    QSettings().remove(kOldFilterGroup);

    QToolBar* toolBar = addToolBar(tr("Games"));
    toolBar->setObjectName(QStringLiteral("gamesToolBar"));
    toolBar->setMovable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    m_headsetAction = toolBar->addAction(tr("&Headset"), this, &MainWindow::showHeadsetDialog);
    m_headsetAction->setToolTip(tr("Connect a headset"));

    m_keepAwakeAction = toolBar->addAction(HeadsetConnection::keepAwakeIcon(), tr("Keep Awake"));
    m_keepAwakeAction->setCheckable(true);

    if (auto* button = qobject_cast<QToolButton*>(toolBar->widgetForAction(m_keepAwakeAction)))
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    connect(m_keepAwakeAction, &QAction::toggled, m_headset, &HeadsetConnection::setKeepAwake);
    connect(m_headset, &HeadsetConnection::keepAwakeChanged, m_keepAwakeAction, &QAction::setChecked);
    connect(m_headset, &HeadsetConnection::keepAwakeStateChanged, this, &MainWindow::updateKeepAwakeAction);
    updateKeepAwakeAction();
    connect(m_headset, &HeadsetConnection::keepAwakeFailed, this, [this](const QString& errorMessage) {
        statusBar()->showMessage(tr("Could not keep the headset's screen on: %1").arg(errorMessage), 10000);
    });
    toolBar->addSeparator();

    auto* label = new QLabel(tr("&Order:"), toolBar);
    label->setBuddy(m_order);
    label->setContentsMargins(4, 0, 4, 0);
    toolBar->addWidget(label);

    for (questports::GameOrder order : questports::allGameOrders())
        m_order->addItem(orderLabel(order), questports::gameOrderKey(order));
    m_order->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    toolBar->addWidget(m_order);

    const QString saved = QSettings().value(kOrderSetting).toString();
    m_order->setCurrentIndex(qMax(0, m_order->findData(questports::gameOrderKey(questports::gameOrderFromKey(saved)))));
    m_sorted->setOrder(questports::gameOrderFromKey(m_order->currentData().toString()));
    connect(m_order, &QComboBox::currentIndexChanged, this, &MainWindow::orderChanged);

    toolBar->addSeparator();

    // Source: filled when a catalog loads, from its platforms.
    addBox(toolBar, tr("&Source:"), m_source);
    m_source->addItem(tr("All sources"), QString());

    addBox(toolBar, tr("S&tore:"), m_store);
    m_store->addItem(tr("Any"), 0);
    m_store->addItem(tr("Sold on Steam"), int(GameFlag::SoldOnSteam));
    m_store->addItem(tr("Sold on GOG"), int(GameFlag::SoldOnGog));
    m_store->addItem(tr("Sold on Epic"), int(GameFlag::SoldOnEpic));
    m_store->addItem(tr("In my Steam library"), int(GameFlag::InSteamLibrary));
    m_store->addItem(tr("In my GOG library"), int(GameFlag::InGogLibrary));
    m_store->addItem(tr("In my Epic library"), int(GameFlag::InEpicLibrary));
    m_store->setItemData(1, tr("Games that need a PC game sold on Steam"), Qt::ToolTipRole);
    m_store->setItemData(2, tr("Games that need a PC game sold on GOG"), Qt::ToolTipRole);
    m_store->setItemData(3, tr("Games that need a PC game sold on the Epic Games Store"), Qt::ToolTipRole);
    m_store->setItemData(4, tr("Games whose PC game is installed through Steam on this PC"), Qt::ToolTipRole);
    m_store->setItemData(5, tr("Games whose PC game is installed through GOG, or owned in GOG Galaxy"), Qt::ToolTipRole);
    m_store->setItemData(6, tr("Games whose PC game is installed through the Epic Games Launcher on this PC"), Qt::ToolTipRole);

    addBox(toolBar, tr("&Installed:"), m_onHeadset);
    m_onHeadset->addItem(tr("Any"), int(GameFilter::Headset::Any));
    m_onHeadset->addItem(tr("On my headset"), int(GameFilter::Headset::OnHeadset));
    m_onHeadset->addItem(tr("Installed by QGPUI"), int(GameFilter::Headset::InstalledByQgpui));
    m_onHeadset->addItem(tr("Installed outside QGPUI"), int(GameFilter::Headset::InstalledOutsideQgpui));
    m_onHeadset->addItem(tr("Not on my headset"), int(GameFilter::Headset::NotOnHeadset));
    m_onHeadset->addItem(tr("Update available"), int(GameFilter::Headset::UpdateAvailable));
    m_onHeadset->addItem(tr("Ready to install"), int(GameFilter::Headset::FilesReady));
    m_onHeadset->setItemData(5, tr("Games on your headset with a newer release than the one installed"), Qt::ToolTipRole);
    m_onHeadset->setItemData(6, tr("Games that need your files, such as a PC game, when this PC has them all. "
                                   "Games that need no files are left out."),
                             Qt::ToolTipRole);

    m_selfContained->setToolTip(tr("Games QGPUI installs on its own: no files from you, or only files anyone can get for free"));
    toolBar->addWidget(m_selfContained);
    m_favoritesOnly->setToolTip(tr("Games you marked as favorites, to install later"));
    toolBar->addWidget(m_favoritesOnly);

    // Pushes Clear to the right end of the bar.
    auto* stretch = new QWidget(toolBar);
    stretch->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolBar->addWidget(stretch);
    m_resetFiltersAction = toolBar->addAction(tr("C&lear"), this, &MainWindow::resetFilters);
    m_resetFiltersAction->setToolTip(tr("Clear every filter and show every game again"));

    createFilterBar();
    filterChanged();
    for (QComboBox* box : {m_source, m_store, m_onHeadset, m_runsOn, m_vrStyle, m_category, m_developer, m_portStatus})
        connect(box, &QComboBox::currentIndexChanged, this, &MainWindow::filterChanged);
    for (QCheckBox* box : {m_selfContained, m_favoritesOnly, m_noPcNeeded})
        connect(box, &QCheckBox::toggled, this, &MainWindow::filterChanged);
}

void MainWindow::createFilterBar()
{
    addToolBarBreak();
    QToolBar* toolBar = addToolBar(tr("Filters"));
    toolBar->setObjectName(QStringLiteral("filtersToolBar"));
    toolBar->setMovable(false);
    toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);

#ifdef Q_OS_MACOS
    // Mac popup buttons are wider than Windows combo boxes, and the row would not fit. Filter bars
    // in Mac apps use the small control size, which Qt reads when it first lays out a widget, so
    // set it before the widgets go into the bar. The open lists still show each item whole.
    for (QWidget* widget : std::initializer_list<QWidget*>{m_runsOn, m_vrStyle, m_noPcNeeded, m_category,
                                                           m_developer, m_portStatus})
        widget->setAttribute(Qt::WA_MacSmallSize);
#endif

    // The boxes are filled when a catalog loads.
    addBox(toolBar, tr("&Runs on:"), m_runsOn);
    m_runsOn->setToolTip(tr("Games that run on this headset model"));
    m_runsOn->addItem(tr("All headsets"), QString());
    addBox(toolBar, tr("&VR style:"), m_vrStyle);
    m_vrStyle->addItem(tr("Any"), QString());
    m_noPcNeeded->setToolTip(tr("Games the headset alone can install, without a PC, as QuestPorts judges it"));
    auto* spacer = new QWidget(toolBar);
    spacer->setFixedWidth(12);
    toolBar->addWidget(spacer);
    toolBar->addWidget(m_noPcNeeded);
    toolBar->addSeparator();

    addBox(toolBar, tr("T&ype:"), m_category);
    m_category->addItem(tr("All types"), QString());
    addBox(toolBar, tr("&Developer:"), m_developer);
    m_developer->addItem(tr("All developers"), QString());
    // Some names are long; the list still shows them whole.
    m_developer->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_developer->setMinimumContentsLength(20);
    addBox(toolBar, tr("St&atus:"), m_portStatus);
    m_portStatus->addItem(tr("All statuses"), QString());
    for (const auto& [id, text] : kStatuses)
        m_portStatus->addItem(tr(text), id);
#ifdef Q_OS_MACOS
    // Narrower boxes than on Windows, so that the row fits a 1400-point window.
    for (QComboBox* box : {m_vrStyle, m_category}) {
        box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        box->setMinimumContentsLength(8);
    }
    m_developer->setMinimumContentsLength(14);
#endif
}

void MainWindow::fillCatalogBoxes(const questports::Catalog& catalog)
{
    QHash<QString, int> platforms;
    QHash<QString, int> styles;
    QHash<QString, int> categories;
    QMap<QString, QString> developers; // Lower case -> the first spelling, sorted without case.
    int noPcNeeded = 0;
    for (const questports::Game& game : catalog.games) {
        ++platforms[game.originPlatform];
        ++styles[game.vrStyle];
        ++categories[game.category];
        if (!game.developer.isEmpty() && !developers.contains(game.developer.toLower()))
            developers.insert(game.developer.toLower(), game.developer);
        noPcNeeded += game.noPcNeeded ? 1 : 0;
    }
    auto counted = [](const QString& text, int count) { return tr("%1 (%2)").arg(text).arg(count); };

    QList<Choice> choices;
    m_sourceLabels.clear();
    for (const questports::OriginPlatform& platform : catalog.originPlatforms) {
        m_sourceLabels.insert(platform.id, platform.label);
        if (const int count = platforms.value(platform.id))
            choices.append({platform.id, counted(platform.label, count)});
    }
    fillChoiceBox(m_source, tr("All sources"), choices);

    choices.clear();
    for (const QString& headset : catalog.headsets) {
        const bool listed = std::any_of(catalog.games.cbegin(), catalog.games.cend(),
                                        [&](const questports::Game& game) { return game.headsets.contains(headset); });
        if (listed)
            choices.append({headset, headset});
    }
    fillChoiceBox(m_runsOn, tr("All headsets"), choices);

    choices.clear();
    for (const questports::VrStyle& style : catalog.vrStyles) {
        if (const int count = styles.value(style.id))
            choices.append({style.id, counted(style.label, count)});
    }
    fillChoiceBox(m_vrStyle, tr("Any"), choices);

    choices.clear();
    for (const auto& [id, text] : kCategories) {
        if (const int count = categories.value(id))
            choices.append({id, counted(tr(text), count)});
    }
    fillChoiceBox(m_category, tr("All types"), choices);

    choices.clear();
    for (const QString& developer : std::as_const(developers))
        choices.append({developer, developer});
    fillChoiceBox(m_developer, tr("All developers"), choices);

    m_noPcNeeded->setText(counted(tr("&No PC needed"), noPcNeeded));
}

void MainWindow::resetFilters()
{
    for (QComboBox* box : {m_source, m_store, m_onHeadset, m_runsOn, m_vrStyle, m_category, m_developer, m_portStatus}) {
        const QSignalBlocker blocker(box);
        box->setCurrentIndex(0);
    }
    for (QCheckBox* box : {m_selfContained, m_favoritesOnly, m_noPcNeeded}) {
        const QSignalBlocker blocker(box);
        box->setChecked(false);
    }
    filterChanged();
}

void MainWindow::filterChanged()
{
    GameFilter filter;
    filter.source = m_source->currentData().toString();
    filter.store = GameFlags::fromInt(m_store->currentData().toInt());
    filter.headset = GameFilter::Headset(m_onHeadset->currentData().toInt());
    filter.selfContainedOnly = m_selfContained->isChecked();
    filter.favoritesOnly = m_favoritesOnly->isChecked();
    filter.runsOn = m_runsOn->currentData().toString();
    filter.vrStyle = m_vrStyle->currentData().toString();
    filter.noPcNeededOnly = m_noPcNeeded->isChecked();
    filter.category = m_category->currentData().toString();
    filter.developer = m_developer->currentData().toString();
    filter.status = m_portStatus->currentData().toString();
    m_sorted->setFilter(filter);
    m_resetFiltersAction->setEnabled(!(filter == GameFilter{}));
    m_view->scrollToTop();
}

// Reads this PC's Steam, GOG and Epic libraries and the files folder, and marks the games whose PC
// game they hold and those whose files are all there.
void MainWindow::findLibraries()
{
    QStringList warnings;
    const gamestores::GameFinder finder = gamestores::GameFinder::forThisPc(&warnings);
    const InputResolver resolver(&finder, GameDialog::filesRoot());
    QHash<QString, GameFlags> holding;
    for (int row = 0; row < m_model->rowCount(); ++row) {
        const questports::Game& game = m_model->game(row);
        if (const GameFlags flags = storesHolding(game, finder) | filesReady(game, resolver))
            holding.insert(game.slug, flags);
    }
    m_model->setLibraries(holding);
    m_sorted->refilter();
}

void MainWindow::findHeadsetGames()
{
    const int query = ++m_headsetQuery;
    if (!m_headset->isReady()) {
        m_headsetQuerySerial.clear();
        m_model->setHeadset({});
        m_sorted->refilter();
        return;
    }
    const QString serial = m_headset->currentSerial();
    m_headsetQuerySerial = serial;
    qadb::Client* client = m_headset->client();
    auto* packages = client->packages(serial);
    connect(packages, &qadb::Reply::finished, this, [this, client, packages, serial, query] {
        packages->deleteLater();
        if (query != m_headsetQuery || !packages->isSuccess())
            return;
        QHash<QString, qadb::PackageInfo> installed;
        for (const qadb::PackageInfo& package : packages->packages())
            installed.insert(package.packageName, package);

        auto* records = client->shell(serial, QStringList{QStringLiteral("cat"), QLatin1StringView(installer::kHeadsetRecordsPath)});
        connect(records, &qadb::Reply::finished, this, [this, records, installed, serial, query] {
            records->deleteLater();
            if (query != m_headsetQuery)
                return;
            // No file, or one that cannot be read: nothing was recorded.
            QHash<QString, installer::InstallRecord> recorded;
            if (records->isSuccess()) {
                if (const auto list = installer::parseHeadsetRecords(records->output())) {
                    for (const installer::InstallRecord& record : *list)
                        recorded.insert(record.packageName, record);
                }
            }
            const QStringList installedNames = installed.keys();
            const QStringList recordedNames = recorded.keys();
            const QSet<QString> installedSet(installedNames.cbegin(), installedNames.cend());
            const QSet<QString> recordedSet(recordedNames.cbegin(), recordedNames.cend());
            QHash<QString, GameFlags> onHeadset;
            for (int row = 0; row < m_model->rowCount(); ++row) {
                const questports::Game& game = m_model->game(row);
                if (const GameFlags flags = headsetFlags(game, installedSet, recordedSet))
                    onHeadset.insert(game.slug, flags);
            }
            m_model->setHeadset(onHeadset);
            m_sorted->refilter();
            for (int row = 0; row < m_model->rowCount(); ++row) {
                const questports::Game& game = m_model->game(row);
                if (onHeadset.contains(game.slug))
                    checkForUpdate(game, serial, installed.value(gamePackageName(game)), recorded, query);
            }
        });
    });
}

void MainWindow::checkForUpdate(const questports::Game& game, const QString& serial, const qadb::PackageInfo& package,
                                const QHash<QString, installer::InstallRecord>& recorded, int query)
{
    if (!game.hasRecipe())
        return;
    const auto recipe = installer::parseRecipe(game.recipe, gamePackageName(game));
    const auto source = recipe ? updateSource(*recipe) : std::nullopt;
    if (!source)
        return;
    const std::optional<installer::InstallRecord> record =
        recorded.contains(package.packageName) ? std::optional(recorded.value(package.packageName)) : std::nullopt;

    const QString slug = game.slug;
    auto compare = [this, slug, record, query, source = *source](const qadb::PackageInfo& installed) {
        m_releases->latest(source, this, [this, slug, record, installed, query](const auto& asset, const QString&) {
            // No release found (no network, GitHub's rate limit): no mark.
            if (query != m_headsetQuery || !asset)
                return;
            if (installer::updateStatus(installed, record, asset->tag) == installer::UpdateStatus::UpdateAvailable) {
                m_model->setUpdateAvailable(slug);
                m_sorted->refilter();
            }
        });
    };
    // The package list has no versionName. A record of the same build does not need it.
    if (record && !record->releaseTag.isEmpty() && record->versionCode == package.versionCode) {
        compare(package);
        return;
    }
    auto* info = m_headset->client()->packageInfo(serial, package.packageName);
    connect(info, &qadb::Reply::finished, this, [this, info, query, compare] {
        info->deleteLater();
        if (query == m_headsetQuery && info->isSuccess() && info->isInstalled())
            compare(info->info());
    });
}

void MainWindow::orderChanged()
{
    const QString key = m_order->currentData().toString();
    m_sorted->setOrder(questports::gameOrderFromKey(key));
    QSettings().setValue(kOrderSetting, key);
    m_view->scrollToTop();
}

void MainWindow::showHeadsetDialog()
{
    if (!m_headsetDialog)
        m_headsetDialog = new HeadsetDialog(m_headset, this);
    m_headsetDialog->show();
    m_headsetDialog->raise();
    m_headsetDialog->activateWindow();
}

void MainWindow::updateKeepAwakeAction()
{
    if (m_headset->isKeptAwakeElsewhere()) {
        const QString text = tr("Another app on the headset already keeps its screen on. QGPUI leaves it alone, "
                                "and takes over if that app stops.");
        m_keepAwakeAction->setToolTip(text);
        statusBar()->showMessage(text, 10000);
    } else {
        m_keepAwakeAction->setToolTip(tr("Keep the headset's screen on, even when it is taken off, until you turn "
                                         "this off"));
    }
}

void MainWindow::updateHeadsetStatus()
{
    const QIcon icon = HeadsetConnection::statusIcon(m_headset->isReady());
    const QString text = m_headset->statusText();
    const QString advice = m_headset->statusAdvice();
    const QString toolTip = advice.isEmpty() ? text : QStringLiteral("%1\n%2").arg(text, advice);

    m_headsetStatus->setIcon(icon);
    m_headsetStatus->setText(text);
    m_headsetStatus->setToolTip(toolTip);
    m_headsetAction->setIcon(icon);
    m_headsetAction->setToolTip(toolTip);
}

bool MainWindow::loadCatalog(const QString& path)
{
    m_catalogPath = path;
    QString error;
    const auto catalog = questports::loadCatalog(path, &error);
    if (!catalog) {
        m_model->setGames({});
        m_status->setText(error);
        return false;
    }

    m_model->setGames(catalog->games);
    fillCatalogBoxes(*catalog);
    filterChanged();
    findLibraries();
    findHeadsetGames();
    const qsizetype count = catalog->games.size();
    const auto recipes = std::count_if(catalog->games.cbegin(), catalog->games.cend(),
                                       [](const questports::Game& game) { return game.hasRecipe(); });
    const QString games = count == 1 ? tr("1 game") : tr("%1 games").arg(count);
    m_status->setText(tr("%1 (%2 with a recipe) from %3, built %4")
                          .arg(games, QString::number(recipes),
                               QDir::toNativeSeparators(QFileInfo(path).absoluteFilePath()),
                               QLocale().toString(catalog->generatedAt.toLocalTime(), QLocale::ShortFormat)));
    return true;
}

void MainWindow::reloadCatalog()
{
    // Reloading also looks for new releases.
    m_releases->clear();
    if (!m_catalogPath.isEmpty())
        loadCatalog(m_catalogPath);
}

const questports::Game* MainWindow::selectedGame() const
{
    const QModelIndex index = m_view->selectionModel()->currentIndex();
    if (!index.isValid() || !m_view->selectionModel()->isSelected(index))
        return nullptr;
    return &m_model->game(m_sorted->mapToSource(index).row());
}

void MainWindow::updateGameActions()
{
    const questports::Game* game = selectedGame();
    m_openGameAction->setEnabled(game != nullptr);
    m_favoriteAction->setEnabled(game != nullptr);
    m_favoriteAction->setChecked(game && m_favorites->contains(game->slug));
}

void MainWindow::openGame()
{
    const QModelIndexList selected = m_view->selectionModel()->selectedIndexes();
    if (!selected.isEmpty())
        openGameAt(selected.first());
}

void MainWindow::openGameAt(const QModelIndex& index)
{
    if (!index.isValid())
        return;
    const questports::Game& game = m_model->game(m_sorted->mapToSource(index).row());
    QPointer<GameDialog>& dialog = m_gameDialogs[game.slug];
    if (!dialog) {
        dialog = new GameDialog(game, m_headset, m_covers, m_releases, m_favorites, m_sourceLabels.value(game.originPlatform),
                                this);
        connect(dialog, &GameDialog::installFinished, this, &MainWindow::findHeadsetGames);
        // The user may have added files for the game, or picked them, while it was open.
        connect(dialog, &QDialog::finished, this, &MainWindow::findLibraries);
        dialog->show();
    }
    dialog->raise();
    dialog->activateWindow();
}
