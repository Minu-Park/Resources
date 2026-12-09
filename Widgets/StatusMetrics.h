#pragma once

#include <QLabel>
#include <QVector>

class StatusMetrics : public QLabel {
    Q_OBJECT
    Q_PROPERTY(int trailingInset READ trailingInset WRITE setTrailingInset)

public:
    enum class Tone { Success, Warning, Error };
    struct Item {
        QString text;
        Tone tone = Tone::Success;
        bool visible = true;
        int omissionPriority = 0; // Lower values are omitted first.
        bool allowDotOnly = false;
    };

    explicit StatusMetrics(QWidget* parent = nullptr);
    /** @brief Returns trailing space in pixels reserved after the rightmost metric. */
    int trailingInset() const { return _trailingInset; }
    /** @brief Reserves trailing space in pixels after the rightmost metric. */
    void setTrailingInset(int inset);
    void setItems(const QVector<Item>& items);
    void setWidthBudget(int width); // Negative means unlimited; otherwise also constrains the visible items.
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void arrange();
    int itemWidth(int index) const;
    QVector<Item> _items;
    QVector<QLabel*> _dots;
    QVector<QLabel*> _values;
    int _widthBudget = -1;
    int _trailingInset = 0;
};
