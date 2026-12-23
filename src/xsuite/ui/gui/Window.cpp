/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author TsukiNi

File Name:
##  @file Window.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/gui/Window.hpp"
#include "xsuite/ui/gui/card.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/keyboard.hpp>
#include <x/ui/widgets/basics.hpp>
#include <QHBoxLayout>
#include <QScrollBar>
#include <utility>
#include <QTimer>
#include <string>

// The widgets leave at once, they are deleted once their signals are over
static void clear(QLayout* layout)
{
    while (QLayoutItem* item = layout->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            widget->hide();
            widget->setParent(nullptr);
            widget->deleteLater();
        }
        delete item;
    }
}

_cold xsuite::gui::Window::Window(xsuite::panel::Panel& panel, xsuite::gui::Asker ask,
    std::function<void(x::design::Mode)> themeSaved, QWidget* parent)
: QWidget{parent}, _panel{panel}, _ask{std::move(ask)}
{
    const x::design::Texts& texts = this->_panel.texts();
    QVBoxLayout* layout = new QVBoxLayout(this);
    QHBoxLayout* bar = new QHBoxLayout();
    QWidget* list = new QWidget();
    QTimer* timer = new QTimer(this);

    this->_filter = new QLineEdit();
    this->_filter->setPlaceholderText(x::ui::translate(texts, "panel.filter"));
    this->_filter->setAccessibleName(x::ui::translate(texts, "panel.filter"));
    this->_filter->setClearButtonEnabled(true);
    this->_working = x::ui::make_label(x::ui::translate(texts, "panel.working"), x::ui::Role::Muted);
    this->_refresh = x::ui::make_button(x::ui::translate(texts, "panel.refresh"));
    this->_refresh->setObjectName("refresh");
    this->_updates = x::ui::make_button(x::ui::translate(texts, "panel.update-all"), x::ui::ButtonKind::Primary);
    this->_updates->setObjectName("update-all");
    bar->addWidget(this->_filter, 1);
    bar->addStretch();
    bar->addWidget(this->_working);
    bar->addWidget(this->_refresh);
    bar->addWidget(this->_updates);
    bar->addWidget(x::ui::make_theme_switch(texts, std::move(themeSaved)));

    this->_notices = new QVBoxLayout();
    this->_apps = new QVBoxLayout(list);
    this->_apps->setAlignment(Qt::AlignTop);
    this->_log = new QPlainTextEdit();
    this->_log->setReadOnly(true);
    this->_log->setMaximumHeight(200);
    this->_log->setObjectName("log");
    layout->addLayout(bar);
    layout->addLayout(this->_notices);
    layout->addWidget(x::ui::scrolled(list), 1);
    layout->addWidget(this->_log);

    (void)QObject::connect(this->_filter, &QLineEdit::textChanged, this, [this](void) {this->fillApps_(this->_panel.state());});
    (void)QObject::connect(this->_refresh, &QPushButton::clicked, this, [this](void) {
        (void)this->_panel.refresh();
        this->reload();
    });
    (void)QObject::connect(this->_updates, &QPushButton::clicked, this, [this](void) {
        QTimer::singleShot(0, this, [this](void) {this->change(xsuite::panel::Request::UpdateAll);});
    });
    (void)QObject::connect(timer, &QTimer::timeout, this, [this](void) {this->reload();});
    x::ui::add_shortcut(this, "search", [this](void) {this->_filter->setFocus();});
    this->setWindowTitle("xsuite");
    this->resize(860, 640);
    this->reload();
    timer->start(PERIOD);
}

void xsuite::gui::Window::reload(void)
{
    const std::uint64_t version = this->_panel.version();

    if (version == this->_shown) return;
    this->_shown = version;
    this->build_();
}

void xsuite::gui::Window::build_(void)
{
    const xsuite::panel::State state = this->_panel.state();
    const bool busy = !state.task.empty();
    QStringList log;

    for (const std::string& line: state.log)
        log.push_back(QString::fromStdString(line));
    this->_working->setVisible(busy);
    this->_refresh->setEnabled(!busy);
    this->_updates->setEnabled(!busy);
    this->fillNotices_(state);
    this->fillApps_(state);
    this->_log->setPlainText(log.join('\n'));
    this->_log->setVisible(!log.isEmpty());
    this->_log->verticalScrollBar()->setValue(this->_log->verticalScrollBar()->maximum());
}

void xsuite::gui::Window::fillNotices_(const xsuite::panel::State& state)
{
    clear(this->_notices);
    if (state.succeeded && state.task.empty()) {
        QLabel* result = x::ui::make_label(x::ui::translate(this->_panel.texts(), *state.succeeded ? "panel.done" : "panel.failed"));

        x::ui::set_tone(result, *state.succeeded ? x::design::Tone::Ok : x::design::Tone::Danger);
        this->_notices->addWidget(result);
    }
    for (const std::string& problem: state.problems) {
        QLabel* notice = x::ui::make_label(QString::fromStdString(problem));

        notice->setWordWrap(true);
        x::ui::set_tone(notice, x::design::Tone::Warn);
        this->_notices->addWidget(notice);
    }
}

void xsuite::gui::Window::fillApps_(const xsuite::panel::State& state)
{
    const QString wanted = this->_filter->text().trimmed();

    clear(this->_apps);
    for (const xsuite::status::AppView& view: state.views) {
        const std::string name = view.entry.manifest.name;
        const QString words = QString::fromStdString(name + " " + view.entry.manifest.summary);

        if (!words.contains(wanted, Qt::CaseInsensitive)) continue;

        const xsuite::gui::CardActions actions = {
            [this, name](const xsuite::panel::Request request) {this->change(request, name);},
            [this, name](const xsuite::catalog::Channel channel) {this->follow(name, channel);},
            [this, name](void) {this->launch(name);},
            [this, name](const bool shown) {
                if (shown) this->_detailed.insert(name);
                else this->_detailed.erase(name);
            },
            [this, name](const std::string& policy) {this->choosePolicy(name, policy);},
        };
        this->_apps->addWidget(xsuite::gui::make_app_card(view, state, this->_panel.texts(), this->_detailed.contains(name), actions));
    }
    if (this->_apps->count() == 0)
        this->_apps->addWidget(x::ui::make_label(x::ui::translate(this->_panel.texts(), "panel.empty"), x::ui::Role::Muted));
}

void xsuite::gui::Window::change(const xsuite::panel::Request request, const std::string& name)
{
    const bool danger = request == xsuite::panel::Request::Remove;
    const xsuite::panel::Proposal proposal = this->_panel.propose(request, name);

    if (this->_ask(proposal, danger)) (void)this->_panel.accept(proposal.id);
    else this->_panel.discard();
    this->reload();
}

void xsuite::gui::Window::choosePolicy(const std::string& name, const std::string& policy)
{
    const xsuite::panel::Proposal proposal = this->_panel.proposePolicy(name, policy);

    if (this->_ask(proposal, false)) (void)this->_panel.accept(proposal.id);
    else this->_panel.discard();
    this->_shown = 0; // a refused choice leaves the screen
    this->reload();
}

void xsuite::gui::Window::tell_(const std::string& reason)
{
    if (!reason.empty()) x::ui::show_toast(this, QString::fromStdString(reason), x::design::Tone::Warn, 6000);
    this->_shown = 0; // a refused choice leaves the screen
    this->reload();
}

void xsuite::gui::Window::launch(const std::string& name)
{
    const std::string reason = this->_panel.launch(name);

    if (!reason.empty()) x::ui::show_toast(this, QString::fromStdString(reason), x::design::Tone::Warn, 6000);
}
