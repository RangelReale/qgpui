#pragma once

#include <shared/update_check.h>

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QUrl>

#include <optional>

class QMessageBox;
class QWidget;

// Tells the user when a newer QGPUI is released (decision 0030), through shared::update_check
// from personal-ai-shared and the update.json each release attaches. Automatic checks run at most
// once a day while the setting is on; File > Check for Updates runs one now. The setting, the last
// check and a skipped version live in QSettings under updates/.
class UpdateNotifier : public QObject
{
    Q_OBJECT

public:
    // `window` owns the notices; a notice found while it is hidden waits until it shows.
    explicit UpdateNotifier(QWidget* window, QObject* parent = nullptr);

    // Checks soon after start-up if a day has passed, then every few hours while QGPUI runs.
    void start();
    void checkNow();

    // Automatic checks, on by default (File > Settings).
    static bool automaticChecks();
    static void setAutomaticChecks(bool on);

    // github.com/RangelReale/qgpui, or QGPUI_UPDATE_URL (a manifest URL or file, for testing).
    static QUrl manifestUrl();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    shared::update_check::State state() const;
    void checkAutomatically();
    void onFinished(const shared::update_check::Result& result);
    // By value: callers pass *m_pending, which this resets.
    void showUpdate(shared::update_check::Update update);

    QWidget* m_window;
    shared::update_check::Checker* m_checker;
    QTimer m_timer;
    bool m_manual = false; // the running check was asked for
    std::optional<shared::update_check::Update> m_pending;
    QPointer<QMessageBox> m_notice;
};
