#pragma once

#include <QWidget>
#include <QPoint>
#include <QRect>
#include <QList>

class QMdiSubWindow;
class ThemedMdiTitleBar;
class QEvent;
class QMenuBar;

class ThemedMdiContainer : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int frameCornerRadius READ frameCornerRadius WRITE setFrameCornerRadius)
public:
    ThemedMdiContainer(QMdiSubWindow* subWin, QWidget* content, QMenuBar* menuBar, QWidget* parent = nullptr);
    [[nodiscard]] QWidget* content() const noexcept;
    [[nodiscard]] int frameCornerRadius() const noexcept;
    void setFrameCornerRadius(int radius);
    QWidget* takeContent();
    void restoreContent(QWidget* content);

    /**
     * @brief Replaces this shell's Minimize-slot action with a caller-owned action.
     *
     * The existing Minimize button keeps its slot, icon, and hover swap, but
     * clicking it emits minimizeOverrideTriggered() instead of minimizing,
     * and its tooltip and accessible name become @p label. Other shells are
     * unaffected. An empty label clears the override.
     */
    void setMinimizeActionOverride(const QString& label);
    /** @brief Restores this shell's Minimize button to normal minimize behavior. */
    void clearMinimizeActionOverride();
    [[nodiscard]] bool hasMinimizeActionOverride() const;
    /**
     * @brief Shows a two-tone breadcrumb title (#843 detached shells only).
     * @details Forwards to the title bar: @p prefix in `secondaryText` (elides
     *          middle first), @p tabTitle in the existing title style. An empty
     *          prefix restores the plain window-title label.
     */
    void setTitleBreadcrumb(const QString& prefix, const QString& tabTitle);
    QSize minimumSizeHint() const override;

signals:
    void minimizeRequested(QMdiSubWindow* subWin);
    /** @brief Emitted when this shell's Minimize-slot button is clicked while an override is set. */
    void minimizeOverrideTriggered();
    void contentAttachmentChanged(bool attached);
    void frameCornerRadiusChanged(int radius);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void leaveEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void handleWindowStateChange();
    /**
     * @brief Applies a valid minimum size to the wrapped MDI subwindow.
     * @note Transient invalid MDI viewport dimensions are ignored while a
     *       subwindow changes state, so Qt never receives a negative size.
     */
    void updateSubWindowMinimumSize();
    void updateContentMask();
    void beginResize(int resizeMode, const QPoint& globalPosition);
    void resizeFromGlobalPosition(const QPoint& globalPosition);
    void finishResize();
    void updateResizeHandleGeometry();
    enum ResizeDirection {
        ResizeNone = 0,
        ResizeLeft = 1,
        ResizeRight = 2,
        ResizeTop = 4,
        ResizeBottom = 8
    };

    int determineResizeMode(const QPoint& pos);
    void updateCursorShape(const QPoint& pos);

    QMdiSubWindow* _subWin;
    QWidget* _content;
    ThemedMdiTitleBar* _titleBar;
    QPoint _dragStartPos;
    QRect _dragStartGeometry;
    int _resizeMode = ResizeNone;
    int _frameCornerRadius = 12;
    QSize _contentMaskSize;
    int _contentMaskRadius = -1;
    bool _contentMaskApplied = false;
    QList<QWidget*> _resizeHandles;
};
