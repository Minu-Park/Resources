#include "Widgets/StatusMetrics.h"

#include <QEvent>
#include <QStyle>
#include <algorithm>

namespace {
constexpr int dotSize = 6;
constexpr int dotGap = 4;
constexpr int metricGap = 8;
}

StatusMetrics::StatusMetrics(QWidget* parent) : QLabel(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
}

void StatusMetrics::setTrailingInset(int inset)
{
    const int clamped = qMax(0, inset);
    if (_trailingInset == clamped) return;
    _trailingInset = clamped;
    updateGeometry();
    arrange();
}

void StatusMetrics::setItems(const QVector<Item>& items)
{
    while (_dots.size() < items.size()) {
        auto* dot = new QLabel(this);
        dot->setFixedSize(dotSize, dotSize);
        auto* value = new QLabel(this);
        value->setTextFormat(Qt::PlainText);
        value->setProperty("statusRole", QStringLiteral("metricValue"));
        value->setAlignment(Qt::AlignLeft | Qt::AlignAbsolute | Qt::AlignVCenter);
        _dots.append(dot);
        _values.append(value);
    }
    while (_dots.size() > items.size()) {
        delete _dots.takeLast();
        delete _values.takeLast();
    }
    _items = items;
    for (int i = 0; i < items.size(); ++i) {
        const char* tone = items[i].tone == Tone::Success ? "success" : items[i].tone == Tone::Warning ? "warning" : "error";
        if (_dots[i]->property("statusMetricTone").toString() != QLatin1String(tone)) {
            _dots[i]->setProperty("statusMetricTone", tone);
            _dots[i]->style()->unpolish(_dots[i]);
            _dots[i]->style()->polish(_dots[i]);
        }
        _values[i]->setText(items[i].text);
    }
    updateGeometry();
    arrange();
}

void StatusMetrics::setWidthBudget(int width)
{
    if (_widthBudget == width) return;
    _widthBudget = width;
    updateGeometry();
    arrange();
}

int StatusMetrics::itemWidth(int index) const
{
    auto* value = _values[index];
    value->ensurePolished();
    return dotSize + dotGap + value->sizeHint().width();
}

QSize StatusMetrics::sizeHint() const
{
    int width = 0;
    for (int i = 0; i < _items.size(); ++i)
        if (_items[i].visible) width += itemWidth(i) + (width ? metricGap : 0);
    if (width > 0) width += _trailingInset;
    if (_widthBudget >= 0) width = qMin(width, _widthBudget);
    return {width, QLabel::sizeHint().height()};
}

QSize StatusMetrics::minimumSizeHint() const { return {0, QLabel::minimumSizeHint().height()}; }
void StatusMetrics::resizeEvent(QResizeEvent* event) { QLabel::resizeEvent(event); arrange(); }
void StatusMetrics::changeEvent(QEvent* event)
{
    QLabel::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange) {
        updateGeometry();
        arrange();
    }
}

void StatusMetrics::arrange()
{
    QVector<bool> shown;
    QVector<int> widths;
    QVector<int> order;
    for (int i = 0; i < _items.size(); ++i) {
        shown.append(_items[i].visible);
        widths.append(itemWidth(i));
        order.append(i);
    }
    std::stable_sort(order.begin(), order.end(), [this](int a, int b) {
        return _items[a].omissionPriority < _items[b].omissionPriority;
    });
    auto total = [&] {
        int result = 0;
        for (int i = 0; i < shown.size(); ++i)
            if (shown[i]) result += widths[i] + (result ? metricGap : 0);
        return result;
    };
    const int limit = _widthBudget < 0 ? width() : qMin(width(), _widthBudget);
    const int available = qMax(0, limit - _trailingInset);
    int remaining = std::count(shown.begin(), shown.end(), true);
    for (int i : order) {
        if (total() <= available) break;
        if (!shown[i]) continue;
        if (remaining == 1 && _items[i].allowDotOnly) {
            widths[i] = dotSize;
            if (total() <= available) break;
        }
        shown[i] = false;
        --remaining;
    }
    const int xStart = width() - _trailingInset - total();
    int x = qMax(0, xStart);
    for (int i = 0; i < shown.size(); ++i) {
        const bool dotOnly = widths[i] == dotSize;
        _dots[i]->setVisible(shown[i]);
        _values[i]->setVisible(shown[i] && !dotOnly);
        if (!shown[i]) continue;
        _dots[i]->move(x, (height() - dotSize) / 2);
        if (!dotOnly) _values[i]->setGeometry(x + dotSize + dotGap, 0, widths[i] - dotSize - dotGap, height());
        x += widths[i] + metricGap;
    }
}
