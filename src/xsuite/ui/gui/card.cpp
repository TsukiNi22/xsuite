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
##  @file card.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/core/catalog/catalog.hpp"
#include "xsuite/ui/panel/panel_text.hpp"
#include "xsuite/ui/runtime_text.hpp"
#include "xsuite/ui/gui/card.hpp"
#include "xsuite/ui/present.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/basics.hpp>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLineEdit>
#include <cstddef>
#include <utility>
#include <QTimer>
#include <QLabel>
#include <string>
#include <map>

// Run after the signal: the card can be built again while the action asks something
static void on_click(QPushButton* button, std::function<void(void)> run)
{
    (void)QObject::connect(button, &QPushButton::clicked, button, [button, run = std::move(run)](void) {
        QTimer::singleShot(0, button->window(), run);
    });
}

static QPushButton* add_button(QHBoxLayout* row, const QString& name, const QString& text, const x::ui::ButtonKind kind,
    const bool busy, std::function<void(void)> run)
{
    QPushButton* button = x::ui::make_button(text, kind);

    button->setObjectName(name);
    button->setEnabled(!busy);
    on_click(button, std::move(run));
    row->addWidget(button);
    return button;
}

static void add_changes(QHBoxLayout* row, const xsuite::status::AppView& view, const x::design::Texts& texts, const bool busy,
    const xsuite::gui::CardActions& actions)
{
    const QString app = ":" + QString::fromStdString(view.entry.manifest.name);
    const std::function<void(const char*, const xsuite::panel::Request, const x::ui::ButtonKind)> asked =
        [&](const char* key, const xsuite::panel::Request request, const x::ui::ButtonKind kind) {
            (void)add_button(row, QString(key) + app, x::ui::translate(texts, std::string("panel.") + key), kind, busy,
                [change = actions.change, request](void) {change(request);});
        };

    if (!view.installed) {
        if (view.state != xsuite::status::State::NotReleased)
            asked("install", xsuite::panel::Request::Install, x::ui::ButtonKind::Primary);
        // The sources are built from a release
        if (xsuite::catalog::latest_release(view.entry, view.channel) != nullptr)
            asked("build", xsuite::panel::Request::Build, x::ui::ButtonKind::Normal);
        return;
    }
    if (view.entry.kind != xsuite::catalog::Kind::Library)
        (void)add_button(row, "launch" + app, x::ui::translate(texts, "panel.launch"), x::ui::ButtonKind::Normal, false, actions.launch);
    if (view.state == xsuite::status::State::Outdated) asked("update", xsuite::panel::Request::Update, x::ui::ButtonKind::Primary);
    asked("rollback", xsuite::panel::Request::Rollback, x::ui::ButtonKind::Ghost);
    asked("remove", xsuite::panel::Request::Remove, x::ui::ButtonKind::Danger);
}

// How the updates happen; the time only matters for the scheduled ones
static QHBoxLayout* make_policies(QFrame* card, const std::string& name, const std::string& policy,
    const x::design::Texts& texts, const bool busy, const std::function<void(const std::string&)>& choose)
{
    const std::size_t space = policy.find(' ');
    const std::string mode = policy.substr(0, space);
    const std::string time = space == std::string::npos ? "" : policy.substr(space + 1);
    QHBoxLayout* row = new QHBoxLayout();
    QWidget* modes = x::ui::make_segmented({
            {"manual", x::ui::translate(texts, "panel.manual")},
            {"notify", x::ui::translate(texts, "panel.notify")},
            {"scheduled", x::ui::translate(texts, "panel.scheduled")},
            {"triggered", x::ui::translate(texts, "panel.triggered")},
            {"automatic", x::ui::translate(texts, "panel.automatic")},
        }, QString::fromStdString(mode), [card, choose](const QString& id) {
            QTimer::singleShot(0, card->window(), [choose, chosen = id.toStdString()](void) {choose(chosen);});
        });

    modes->setEnabled(!busy);
    row->addWidget(x::ui::make_label(x::ui::translate(texts, "panel.policy"), x::ui::Role::Muted));
    row->addWidget(modes);
    if (mode == "scheduled") {
        QLineEdit* field = new QLineEdit(QString::fromStdString(time));

        field->setObjectName("time:" + QString::fromStdString(name));
        field->setToolTip(x::ui::translate(texts, "panel.time"));
        field->setEnabled(!busy);
        (void)QObject::connect(field, &QLineEdit::editingFinished, field, [card, field, time, choose](void) {
            const std::string typed = field->text().trimmed().toStdString();

            if (typed != time)
                QTimer::singleShot(0, card->window(), [choose, typed](void) {choose("scheduled " + typed);});
        });
        row->addWidget(field);
    }
    row->addStretch();
    return row;
}

QFrame* xsuite::gui::make_app_card(const xsuite::status::AppView& view, const xsuite::panel::State& state,
    const x::design::Texts& texts, const bool detailed, const xsuite::gui::CardActions& actions, QWidget* parent)
{
    const std::string& name = view.entry.manifest.name;
    const std::map<std::string, xsuite::status::Runtime>::const_iterator found = state.runtimes.find(name);
    const xsuite::status::Runtime* runtime = found == state.runtimes.end() ? nullptr : &found->second;
    const bool busy = !state.task.empty();
    QVBoxLayout* body = nullptr;
    QFrame* card = x::ui::make_panel(QString::fromStdString(name), body, parent);
    QLabel* badge = x::ui::make_label(QString::fromStdString(xsuite::ui::state_text(view, texts)));
    std::string versions = xsuite::ui::version_text(view);
    const std::string service = runtime ? xsuite::ui::service_text(*runtime, texts) : "";

    x::ui::set_tone(badge, xsuite::ui::state_tone(view.state));
    body->addWidget(badge);
    // Out of the bundle: greyed, still installable with the network
    body->addWidget(x::ui::make_label(QString::fromStdString(view.entry.manifest.summary),
        view.needsNetwork ? x::ui::Role::Muted : x::ui::Role::Body));
    if (!service.empty()) versions += " · " + service;
    body->addWidget(x::ui::make_label(QString::fromStdString(versions), x::ui::Role::Muted));

    QHBoxLayout* row = new QHBoxLayout();
    const QString current = QString::fromStdString(xsuite::catalog::channel_name(view.channel));
    QWidget* channels = x::ui::make_segmented({{"stable", "stable"}, {"pre", "pre"}}, current,
        [card, follow = actions.follow](const QString& id) {
            const xsuite::catalog::Channel channel = id == "pre" ? xsuite::catalog::Channel::Pre : xsuite::catalog::Channel::Stable;
            QTimer::singleShot(0, card->window(), [follow, channel](void) {follow(channel);});
        });
    QStringList lines;

    for (const std::string& line: xsuite::panel::card_lines(view, runtime, texts))
        lines.push_back(QString::fromStdString(line));

    QLabel* details = x::ui::make_label(lines.join('\n'), x::ui::Role::Mono);
    QPushButton* more = x::ui::make_button(x::ui::translate(texts, "panel.details"), x::ui::ButtonKind::Ghost);

    details->setWordWrap(true);
    details->setVisible(detailed);
    more->setObjectName("details:" + QString::fromStdString(name));
    (void)QObject::connect(more, &QPushButton::clicked, details, [details, shown = actions.details](void) {
        details->setVisible(details->isHidden());
        shown(!details->isHidden());
    });
    channels->setEnabled(!busy);
    add_changes(row, view, texts, busy, actions);
    row->addStretch();
    row->addWidget(channels);
    body->addLayout(row);
    if (const std::map<std::string, std::string>::const_iterator policy = state.policies.find(name); policy != state.policies.end())
        body->addLayout(make_policies(card, name, policy->second, texts, busy, actions.policy));
    body->addWidget(more);
    body->addWidget(details);
    return card;
}
