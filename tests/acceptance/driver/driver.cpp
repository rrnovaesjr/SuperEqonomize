#include <QAction>
#include <QTimer>
#include <QAccessible>
#include <QApplication>
#include <QGenericPlugin>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSocketNotifier>
#include <QTest>
#include <QWidget>
#include <cstdio>

namespace {
void snapshot(QAccessibleInterface *node, QJsonObject &controls, QJsonArray &tables) {
    if (!node || node->state().invisible) return;
    if (node->role() == QAccessible::PageTab || node->role() == QAccessible::Button) {
        QPoint center = node->rect().center();
        controls[node->text(QAccessible::Name)] = QJsonArray{center.x(), center.y()};
    }
    if (auto table = node->tableInterface()) {
        QJsonArray headers, rows;
        for (int col = 0; col < table->columnCount(); ++col)
            headers.append(table->columnDescription(col));
        for (int row = 0; row < table->rowCount(); ++row) {
            QJsonArray cells;
            for (int col = 0; col < table->columnCount(); ++col) {
                auto cell = table->cellAt(row, col);
                if (col == 0 && cell && !cell->state().invisible && !cell->rect().isEmpty()) {
                    QPoint center = cell->rect().center();
                    controls["row:" + cell->text(QAccessible::Name)] = QJsonArray{center.x(), center.y()};
                }
                cells.append(cell ? cell->text(QAccessible::Name) : QString());
            }
            rows.append(cells);
        }
        tables.append(QJsonObject{{"headers", headers}, {"rows", rows}});
        return;
    }
    for (int i = 0; i < node->childCount(); ++i)
        snapshot(node->child(i), controls, tables);
}

QJsonObject execute(const QJsonArray &request) {
    auto window = QApplication::activeWindow();
    if (auto modal = QApplication::activeModalWidget()) {
        if (window != modal) QApplication::setActiveWindow(modal);
        window = modal;
    }
    // The offscreen platform has no window manager to restore focus after a dialog.
    if (!window) {
        for (auto candidate : QApplication::topLevelWidgets()) {
            if (candidate->isVisible() && candidate->isWindow() && candidate->windowType() == Qt::Window) {
                QApplication::setActiveWindow(candidate);
                window = candidate;
                break;
            }
        }
    }
    if (!window) return {};
    QString command = request.at(0).toString();
    QString value = request.at(1).toString();
    if (command == "screenshot") return {{"ok", window->grab().save(value)}};
    if (command == "inspect") {
        QJsonObject controls;
        QJsonArray tables;
        snapshot(QAccessible::queryAccessibleInterface(window), controls, tables);
        return {{"title", window->windowTitle()}, {"controls", controls}, {"tables", tables}};
    }
    if (command == "action") {
        for (auto action : window->findChildren<QAction *>()) {
            if (action->text().remove('&') == value && action->isEnabled() && action->isVisible()) {
                QTimer::singleShot(0, action, &QAction::trigger);
                return {{"ok", true}};
            }
        }
        return {{"error", "Unavailable action: " + value}};
    }
    if (command == "click") {
        QPoint point(request.at(1).toInt(), request.at(2).toInt());
        auto child = window->childAt(window->mapFromGlobal(point));
        if (!child) return {{"error", "No widget at click position"}};
        // Finish buttons can open another modal dialog before returning.
        QTimer::singleShot(0, child, [child, point] {
            QTest::mouseClick(child, Qt::LeftButton, Qt::NoModifier, child->mapFromGlobal(point));
        });
    } else if (command == "type") {
        if (!window->focusWidget()) return {{"error", "No focused field"}};
        QTest::keyClicks(window->focusWidget(), value);
    } else if (command == "key") {
        // A shortcut may enter a modal event loop or quit the process.
        QTimer::singleShot(0, window, [window, value] {
            auto target = window->focusWidget();
            QTest::keySequence(target ? target : window, QKeySequence(value));
        });
    } else {
        return {{"error", "Unknown driver command"}};
    }
    return {{"ok", true}};
}
}

class BudgetDriver : public QGenericPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QGenericPluginFactoryInterface_iid FILE "driver.json")
public:
    QObject *create(const QString &, const QString &) override {
        auto input = new QSocketNotifier(0, QSocketNotifier::Read);
        connect(input, &QSocketNotifier::activated, input, [] {
            char line[4096];
            if (!fgets(line, sizeof(line), stdin)) {
                QApplication::exit(1);
                return;
            }
            auto reply = execute(QJsonDocument::fromJson(line).array());
            puts(QJsonDocument(reply).toJson(QJsonDocument::Compact).constData());
            fflush(stdout);
        });
        return input;
    }
};

#include "driver.moc"
