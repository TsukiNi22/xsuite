/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author TsukiNi

File Name:
##  @file misc_card.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsuite/ui/gui/misc_card.hpp"
#include "xsuite/ui/misc_text.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/basics.hpp>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>
#include <QTimer>
#include <QLabel>
#include <string>

static QHBoxLayout* make_row(QFrame* card, const xsuite::misc::Row& row, const x::design::Texts& texts, const bool busy,
    const std::function<void(const xsuite::misc::Request&)>& ask)
{
    QHBoxLayout* line = new QHBoxLayout();
    const std::string tool = xsuite::ui::tool_name(row.tool);
    const std::string state = xsuite::ui::state_text(row.state, texts);
    QLabel* detail = x::ui::make_label(QString::fromStdString(row.detail), x::ui::Role::Muted);

    line->addWidget(x::ui::make_label(QString::fromStdString(xsuite::ui::row_label(row))));
    if (!state.empty()) {
        QLabel* badge = x::ui::make_label(QString::fromStdString(state));

        x::ui::set_tone(badge, xsuite::ui::state_tone(row.state));
        line->addWidget(badge);
    }
    detail->setWordWrap(true);
    line->addWidget(detail, 1);
    for (const xsuite::misc::Operation operation: row.operations) {
        const std::string key = xsuite::ui::operation_key(operation);
        const x::ui::ButtonKind kind = operation == xsuite::misc::Operation::Remove
            ? x::ui::ButtonKind::Danger : x::ui::ButtonKind::Normal;
        QPushButton* button = x::ui::make_button(x::ui::translate(texts, "misc.op." + key), kind);
        xsuite::misc::Request request = {row.tool, operation, {}};

        if (!row.name.empty()) request.names = {row.name};
        button->setObjectName(QString::fromStdString(key + ":" + tool + ":" + row.name));
        button->setEnabled(!busy);
        // Run after the signal: the card can be built again while the action asks something
        (void)QObject::connect(button, &QPushButton::clicked, card, [card, ask, request](void) {
            QTimer::singleShot(0, card->window(), [ask, request](void) {ask(request);});
        });
        line->addWidget(button);
    }
    return line;
}

QFrame* xsuite::gui::make_misc_card(const xsuite::misc::Tool tool, const std::vector<xsuite::misc::Row>& rows,
    const x::design::Texts& texts, const bool busy, const std::function<void(const xsuite::misc::Request&)>& ask,
    QWidget* parent)
{
    QVBoxLayout* body = nullptr;
    QFrame* card = x::ui::make_panel(QString::fromStdString(xsuite::ui::tool_name(tool)), body, parent);
    std::string group;

    for (const xsuite::misc::Row& row: rows) {
        if (row.group != group) {
            group = row.group;
            body->addWidget(x::ui::make_label(QString::fromStdString(xsuite::ui::group_title(group, texts)),
                x::ui::Role::Muted));
        }
        body->addLayout(make_row(card, row, texts, busy, ask));
    }
    return card;
}
