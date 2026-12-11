#include "ThemedMdiTitleBar.h"
#include <QMdiSubWindow>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QMouseEvent>
#include <QStyle>
#include <QStyleOption>
#include <QPainter>
#include <QCoreApplication>
#include <QMenuBar>

ThemedMdiTitleBar::ThemedMdiTitleBar(QMdiSubWindow* subWindow, QMenuBar* menuBar, QWidget* parent)
    : QWidget(parent)
    , _subWindow(subWindow)
    , _menuBar(menuBar)
{
    setObjectName(QStringLiteral("ThemedMdiTitleBar"));
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedHeight(kHeight);
    setCursor(Qt::ArrowCursor);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(11, 0, 12, 0);
    layout->setSpacing(6);
    layout->setAlignment(Qt::AlignVCenter);

    // Title label and icon are added to the layout directly
    if (!_subWindow->windowIcon().isNull()) {
        auto* iconLabel = new QLabel(this);
        iconLabel->setObjectName(QStringLiteral("ThemedMdiTitleBarIconLabel"));
        iconLabel->setPixmap(_subWindow->windowIcon().pixmap(18, 18));
        iconLabel->setFixedSize(18, 18);
        iconLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
        layout->addWidget(iconLabel, 0, Qt::AlignVCenter);
        layout->addSpacing(6);
    }

    _titlePrefixLabel = new QLabel(this);
    _titlePrefixLabel->setObjectName(QStringLiteral("ThemedMdiTitleBarPrefixLabel"));
    _titlePrefixLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    _titlePrefixLabel->hide();
    layout->addWidget(_titlePrefixLabel, 0, Qt::AlignVCenter);

    _titleLabel = new QLabel(_subWindow->windowTitle(), this);
    _titleLabel->setObjectName(QStringLiteral("ThemedMdiTitleBarLabel"));
    _titleLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    layout->addWidget(_titleLabel, 0, Qt::AlignVCenter);

    // Integrate the session's menu bar right next to the title label
    if (_menuBar) {
        _menuBar->setParent(this);
        _menuBar->setNativeMenuBar(false);
        _menuBar->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
        layout->addWidget(_menuBar, 0, Qt::AlignVCenter);
    }

    layout->addStretch();

    // System control buttons bundled in a tight layout
    auto* buttonLayout = new QHBoxLayout();
    buttonLayout->setContentsMargins(0, 0, 0, 0);
    buttonLayout->setSpacing(0);

    _minButton = new QPushButton(this);
    _minButton->setObjectName(QStringLiteral("TitleMinButton"));
    _minButton->setFocusPolicy(Qt::NoFocus);

    _maxButton = new QPushButton(this);
    _maxButton->setObjectName(QStringLiteral("TitleMaxButton"));
    _maxButton->setFocusPolicy(Qt::NoFocus);
    _maxButton->setProperty("maximized", false);

    _closeButton = new QPushButton(this);
    _closeButton->setObjectName(QStringLiteral("TitleCloseButton"));
    _closeButton->setFocusPolicy(Qt::NoFocus);

    buttonLayout->addWidget(_minButton, 0, Qt::AlignVCenter);
    buttonLayout->addWidget(_maxButton, 0, Qt::AlignVCenter);
    buttonLayout->addWidget(_closeButton, 0, Qt::AlignVCenter);
    layout->addLayout(buttonLayout);

    updateMinimizeButtonLabel();
    _closeButton->setToolTip(tr("Close"));
    _closeButton->setAccessibleName(tr("Close"));

    connect(_minButton, &QPushButton::clicked, [this]() {
        if (hasMinimizeActionOverride()) {
            emit minimizeOverrideTriggered();
            return;
        }
        _subWindow->setProperty("wasMaximizedBeforeMinimize", _subWindow->isMaximized());
        _subWindow->setMinimumSize(QSize(0, 0));
        _subWindow->showMinimized();
    });
    connect(_maxButton, &QPushButton::clicked, [this]() {
        if (_subWindow->isMaximized()) {
            _subWindow->showNormal();
        } else {
            _subWindow->showMaximized();
        }
        updateMaximizeIcon();
    });
    connect(_closeButton, &QPushButton::clicked, _subWindow, &QWidget::close);

    connect(_subWindow, &QWidget::windowTitleChanged, this, [this](const QString&) {
        refreshTitleLabels();
    });
    setMouseTracking(true);

    // Register event filters to handle mouse hover swap dynamically
    _subWindow->installEventFilter(this);
    _minButton->installEventFilter(this);
    _maxButton->installEventFilter(this);
    _closeButton->installEventFilter(this);

    _minButton->setIcon(createSmoothIcon(QStringLiteral(":/Resources/icon/minimize-window-outline-48.png"), QSize(16, 16)));
    _minButton->setIconSize(QSize(16, 16));

    _closeButton->setIcon(createSmoothIcon(QStringLiteral(":/Resources/icon/close-window-outline-48.png"), QSize(16, 16)));
    _closeButton->setIconSize(QSize(16, 16));

    _maxButton->setIconSize(QSize(16, 16));
    updateMaximizeIcon();
}

void ThemedMdiTitleBar::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && !_subWindow->isMaximized()) {
        _dragPosition = event->globalPosition().toPoint() - _subWindow->frameGeometry().topLeft();
        _isDragging = true;
        event->accept();
    } else {
        QWidget::mousePressEvent(event);
    }
}

void ThemedMdiTitleBar::mouseMoveEvent(QMouseEvent* event)
{
    if (_isDragging && (event->buttons() & Qt::LeftButton)) {
        _subWindow->move(event->globalPosition().toPoint() - _dragPosition);
        event->accept();
    } else {
        if (parentWidget()) {
            QMouseEvent translatedEvent(
                event->type(),
                parentWidget()->mapFromGlobal(event->globalPosition().toPoint()),
                event->globalPosition(),
                event->button(),
                event->buttons(),
                event->modifiers()
            );
            QCoreApplication::sendEvent(parentWidget(), &translatedEvent);
        }
        QWidget::mouseMoveEvent(event);
    }
}

void ThemedMdiTitleBar::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        _isDragging = false;
        event->accept();
    } else {
        QWidget::mouseReleaseEvent(event);
    }
}

void ThemedMdiTitleBar::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        if (_subWindow->isMaximized()) {
            _subWindow->showNormal();
        } else {
            _subWindow->showMaximized();
        }
        updateMaximizeIcon();
        event->accept();
    } else {
        QWidget::mouseDoubleClickEvent(event);
    }
}

void ThemedMdiTitleBar::setMinimizeActionOverride(const QString& label)
{
    if (label.isEmpty()) {
        clearMinimizeActionOverride();
        return;
    }
    _minimizeOverrideLabel = label;
    updateMinimizeButtonLabel();
}

void ThemedMdiTitleBar::clearMinimizeActionOverride()
{
    _minimizeOverrideLabel.clear();
    updateMinimizeButtonLabel();
}

bool ThemedMdiTitleBar::hasMinimizeActionOverride() const
{
    return !_minimizeOverrideLabel.isEmpty();
}

void ThemedMdiTitleBar::updateMinimizeButtonLabel()
{
    if (!_minButton) {
        return;
    }
    const QString label = hasMinimizeActionOverride() ? _minimizeOverrideLabel : tr("Minimize");
    _minButton->setToolTip(label);
    _minButton->setAccessibleName(label);
}

void ThemedMdiTitleBar::updateMaximizeIcon()
{
    bool isMax = _subWindow->isMaximized();
    _maxButton->setProperty("maximized", isMax);
    const QString label = isMax ? tr("Restore") : tr("Maximize");
    _maxButton->setToolTip(label);
    _maxButton->setAccessibleName(label);

    bool underMouse = _maxButton->underMouse();
    QString path = underMouse ? QStringLiteral(":/Resources/icon/maximize-window-rounded-48.png") : QStringLiteral(":/Resources/icon/maximize-window-outline-48.png");
    _maxButton->setIcon(createSmoothIcon(path, QSize(16, 16)));
}

bool ThemedMdiTitleBar::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == _subWindow && event->type() == QEvent::WindowStateChange) {
        updateMaximizeIcon();
    }
    else if (watched == _minButton) {
        if (event->type() == QEvent::Enter) {
            _minButton->setIcon(createSmoothIcon(QStringLiteral(":/Resources/icon/minimize-window-rounded-48.png"), QSize(16, 16)));
        } else if (event->type() == QEvent::Leave) {
            _minButton->setIcon(createSmoothIcon(QStringLiteral(":/Resources/icon/minimize-window-outline-48.png"), QSize(16, 16)));
        }
    }
    else if (watched == _closeButton) {
        if (event->type() == QEvent::Enter) {
            _closeButton->setIcon(createSmoothIcon(QStringLiteral(":/Resources/icon/close-window-rounded-48.png"), QSize(16, 16)));
        } else if (event->type() == QEvent::Leave) {
            _closeButton->setIcon(createSmoothIcon(QStringLiteral(":/Resources/icon/close-window-outline-48.png"), QSize(16, 16)));
        }
    }
    else if (watched == _maxButton) {
        if (event->type() == QEvent::Enter) {
            _maxButton->setIcon(createSmoothIcon(QStringLiteral(":/Resources/icon/maximize-window-rounded-48.png"), QSize(16, 16)));
        } else if (event->type() == QEvent::Leave) {
            _maxButton->setIcon(createSmoothIcon(QStringLiteral(":/Resources/icon/maximize-window-outline-48.png"), QSize(16, 16)));
        }
    }
    return QWidget::eventFilter(watched, event);
}

void ThemedMdiTitleBar::paintEvent(QPaintEvent* event)
{
    QStyleOption opt;
    opt.initFrom(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
    QWidget::paintEvent(event);
}

QIcon ThemedMdiTitleBar::createSmoothIcon(const QString& path, const QSize& logicalSize) const
{
    const QPixmap source(path);
    if (source.isNull()) {
        return QIcon();
    }

    const qreal dpr = devicePixelRatioF();
    QPixmap target(logicalSize * dpr);
    target.fill(Qt::transparent);

    {
        QPainter painter(&target);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        painter.drawPixmap(target.rect(), source);
    }

    target.setDevicePixelRatio(dpr);
    return QIcon(target);
}

void ThemedMdiTitleBar::updateState(bool isMinimized)
{
    _isMinimized = isMinimized;

    if (_isMinimized) {
        _minButton->hide();
        if (_menuBar) {
            _menuBar->hide();
        }
    } else {
        _minButton->show();
        if (_menuBar) {
            _menuBar->show();
        }
    }
    refreshTitleLabels();
}

void ThemedMdiTitleBar::setTitleBreadcrumb(const QString& prefix, const QString& tabTitle)
{
    _breadcrumbPrefix = prefix;
    _breadcrumbTabTitle = tabTitle;
    _breadcrumbActive = !prefix.isEmpty();
    refreshTitleLabels();
}

void ThemedMdiTitleBar::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    refreshTitleLabels();
}

void ThemedMdiTitleBar::refreshTitleLabels()
{
    if (_titleLabel == nullptr || _titlePrefixLabel == nullptr)
    {
        return;
    }
    const QFontMetrics metrics = _titleLabel->fontMetrics();
    if (!_breadcrumbActive)
    {
        _titlePrefixLabel->hide();
        const QString title = _subWindow->windowTitle();
        _titleLabel->setText(_isMinimized ? metrics.elidedText(title, Qt::ElideRight, 80) : title);
        return;
    }
    if (_isMinimized)
    {
        _titlePrefixLabel->hide();
        _titleLabel->setText(metrics.elidedText(_breadcrumbTabTitle, Qt::ElideRight, 80));
        return;
    }
    // Reserved width: layout margins + remaining widgets (icon, menu bar,
    // buttons) measured from their size hints; the tab title keeps its full
    // width first and the session prefix elides (middle) into what is left.
    int reserved = 23;
    if (auto* iconLabel = findChild<QLabel*>(QStringLiteral("ThemedMdiTitleBarIconLabel")))
    {
        reserved += iconLabel->width() + 6;
    }
    if (_menuBar != nullptr && _menuBar->isVisible())
    {
        reserved += _menuBar->sizeHint().width() + 6;
    }
    reserved += (_minButton->width() + _maxButton->width() + _closeButton->width());
    const int available = std::max(0, width() - reserved);
    const int titleFullWidth = metrics.horizontalAdvance(_breadcrumbTabTitle);
    const QString prefixFull = _breadcrumbPrefix + QStringLiteral(" /");
    int prefixAvailable = available - titleFullWidth - 6;
    QString shownPrefix;
    if (prefixAvailable > 0)
    {
        shownPrefix = metrics.elidedText(prefixFull, Qt::ElideMiddle, prefixAvailable);
    }
    const int prefixShownWidth = shownPrefix.isEmpty()
        ? 0
        : metrics.horizontalAdvance(shownPrefix) + 6;
    _titlePrefixLabel->setText(shownPrefix);
    _titlePrefixLabel->setVisible(!shownPrefix.isEmpty());
    const int titleAvailable = std::max(0, available - prefixShownWidth);
    _titleLabel->setText(metrics.elidedText(_breadcrumbTabTitle, Qt::ElideRight, titleAvailable));
}

