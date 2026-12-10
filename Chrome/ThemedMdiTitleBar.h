#pragma once

#include <QWidget>
#include <QPoint>

class QMdiSubWindow;
class QLabel;
class QPushButton;
class QMenuBar;

class ThemedMdiTitleBar : public QWidget {
    Q_OBJECT
public:
    /** @brief Fixed height of an MDI window title bar; window-height dock title bars share it. */
    static constexpr int kHeight = 32;

    explicit ThemedMdiTitleBar(QMdiSubWindow* subWindow, QMenuBar* menuBar, QWidget* parent = nullptr);
    void updateState(bool isMinimized);

    /**
     * @brief Replaces this shell's Minimize action with a caller-owned action.
     *
     * The existing Minimize button keeps its slot, icon, and hover swap, but
     * clicking it emits minimizeOverrideTriggered() instead of minimizing,
     * and its tooltip and accessible name become @p label. Other shells are
     * unaffected. An empty label clears the override.
     */
    void setMinimizeActionOverride(const QString& label);
    /** @brief Restores the Minimize button's normal minimize behavior and labeling. */
    void clearMinimizeActionOverride();
    [[nodiscard]] bool hasMinimizeActionOverride() const;

signals:
    /** @brief Emitted when the Minimize-slot button is clicked while an override is set. */
    void minimizeOverrideTriggered();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    bool eventFilter(QObject* watched, QEvent* event) override;
    QIcon createSmoothIcon(const QString& path, const QSize& logicalSize) const;
    void updateMaximizeIcon();
    void updateMinimizeButtonLabel();

    QMdiSubWindow* _subWindow;
    QLabel* _titleLabel;
    QMenuBar* _menuBar;
    QPushButton* _minButton;
    QPushButton* _maxButton;
    QPushButton* _closeButton;
    QPoint _dragPosition;
    QString _minimizeOverrideLabel;
    bool _isDragging = false;
    bool _isMinimized = false;
};
