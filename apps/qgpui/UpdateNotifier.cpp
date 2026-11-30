#include "UpdateNotifier.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QWidget>

#include <utility>

namespace uc = shared::update_check;

namespace {

constexpr auto kStartDelay = std::chrono::seconds(10);     // keep start-up quick
constexpr auto kRecheckInterval = std::chrono::hours(6); // the checker allows one a day

const QString kEnabledKey = QStringLiteral("updates/enabled");
const QString kLastCheckKey = QStringLiteral("updates/lastCheck");
const QString kSkippedKey = QStringLiteral("updates/skippedVersion");

} // namespace

UpdateNotifier::UpdateNotifier(QWidget* window, QObject* parent)
    : QObject(parent)
    , m_window(window)
    , m_checker(new uc::Checker({.appName = QStringLiteral("qgpui"),
                                 .currentVersion = QCoreApplication::applicationVersion(),
                                 .manifestUrl = manifestUrl()},
                                this))
{
    connect(m_checker, &uc::Checker::finished, this, &UpdateNotifier::onFinished);
    m_timer.setInterval(kRecheckInterval);
    connect(&m_timer, &QTimer::timeout, this, &UpdateNotifier::checkAutomatically);
    m_window->installEventFilter(this);
}

bool UpdateNotifier::automaticChecks()
{
    return QSettings().value(kEnabledKey, true).toBool();
}

void UpdateNotifier::setAutomaticChecks(bool on)
{
    QSettings().setValue(kEnabledKey, on);
}

QUrl UpdateNotifier::manifestUrl()
{
    const QString overrideUrl = qEnvironmentVariable("QGPUI_UPDATE_URL");
    if (overrideUrl.isEmpty())
        return uc::manifestUrl(u"RangelReale", u"qgpui");
    // A URL, or a path to a manifest file (which need not exist yet).
    return QUrl::fromUserInput(overrideUrl, QDir::currentPath(), QUrl::AssumeLocalFile);
}

void UpdateNotifier::start()
{
    QTimer::singleShot(kStartDelay, this, &UpdateNotifier::checkAutomatically);
    m_timer.start();
}

uc::State UpdateNotifier::state() const
{
    const QSettings settings;
    return {automaticChecks(), settings.value(kLastCheckKey).toDateTime(),
            settings.value(kSkippedKey).toString()};
}

void UpdateNotifier::checkAutomatically()
{
    m_checker->check(state(), uc::Trigger::Automatic);
}

void UpdateNotifier::checkNow()
{
    m_manual = true;
    if (m_checker->isRunning())
        return; // its result answers this request too
    m_checker->check(state(), uc::Trigger::Manual);
}

void UpdateNotifier::onFinished(const uc::Result& result)
{
    const bool manual = std::exchange(m_manual, false);
    if (result.state.lastCheck.isValid())
        QSettings().setValue(kLastCheckKey, result.state.lastCheck);

    if (result.outcome == uc::Result::Outcome::UpdateAvailable) {
        if (m_window->isVisible())
            showUpdate(*result.update);
        else
            m_pending = result.update; // shown with the window
        return;
    }
    // Automatic checks stay quiet; an asked-for check always answers.
    if (!manual)
        return;
    if (result.outcome == uc::Result::Outcome::Failed) {
        QMessageBox::warning(m_window, tr("Check for Updates"),
                             tr("QGPUI could not check for updates: %1").arg(result.error));
    } else {
        QMessageBox::information(m_window, tr("Check for Updates"),
                                 tr("QGPUI %1 is the latest version.").arg(QCoreApplication::applicationVersion()));
    }
}

void UpdateNotifier::showUpdate(uc::Update update)
{
    m_pending.reset();
    if (m_notice)
        m_notice->close();

    // Not modal: the user may keep working, or finish an install, and answer later.
    auto* box = new QMessageBox(m_window);
    box->setObjectName(QStringLiteral("updateNotice")); // macOS shows no title to find it by
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setWindowModality(Qt::NonModal);
    box->setIcon(QMessageBox::Information);
    box->setWindowTitle(tr("Update Available"));
    box->setText(tr("QGPUI %1 is available. You have %2.").arg(update.version, QCoreApplication::applicationVersion()));
    box->setInformativeText(update.asset ? tr("Download the new version now?") : tr("Open the release page now?"));
    if (!update.notes.isEmpty())
        box->setDetailedText(update.notes);
    QPushButton* download = box->addButton(update.asset ? tr("&Download") : tr("&Open"), QMessageBox::AcceptRole);
    QPushButton* skip = box->addButton(tr("&Skip This Version"), QMessageBox::DestructiveRole);
    box->addButton(tr("&Later"), QMessageBox::RejectRole);
    box->setDefaultButton(download);

    const QUrl url = update.asset ? update.asset->url : update.url;
    const QString version = update.version;
    connect(box, &QMessageBox::buttonClicked, this, [download, skip, url, version](QAbstractButton* button) {
        if (button == download)
            QDesktopServices::openUrl(url);
        else if (button == skip)
            QSettings().setValue(kSkippedKey, version);
    });
    m_notice = box;
    box->show();
}

bool UpdateNotifier::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_window && event->type() == QEvent::Show && m_pending) {
        // After the window has finished showing, so the notice opens on top of it.
        QTimer::singleShot(0, this, [this] {
            if (m_pending)
                showUpdate(*m_pending);
        });
    }
    return QObject::eventFilter(watched, event);
}
