#include "Resources.h"
#include "Chrome/ThemedTreeWidget.h"
#include "ItemViewTheme.h"
#include "Widgets/SearchableTreeWidget.h"
#include <QFontMetricsF>
#include <QSignalSpy>
#include <QTest>
#include <QtMath>
#include <QScopeGuard>
#include <QtWidgets>
#include <memory>

namespace
{
void movePointer(QWidget *target, const QPoint &position)
{
    static QPointer<QWidget> previous;
    if (previous && previous != target)
    {
        QEvent leave(QEvent::Leave);
        QApplication::sendEvent(previous, &leave);
    }
    QCursor::setPos(target->mapToGlobal(position));
    QTest::mouseMove(target->window()->windowHandle(), target->mapTo(target->window(), position));
    // Replay platform enter/hover delivery for headless and unattended window systems.
    QEnterEvent enter(position, target->mapTo(target->window(), position), target->mapToGlobal(position));
    QApplication::sendEvent(target, &enter);
    QHoverEvent hover(QEvent::HoverMove, position, target->mapToGlobal(position), QPointF(-1, -1));
    QApplication::sendEvent(target, &hover);
    previous = target;
}
}

class TrackingDelegate final : public QStyledItemDelegate
{
  public:
    using QStyledItemDelegate::QStyledItemDelegate;
    mutable int paints = 0;
    mutable int editors = 0;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        ++paints;
        QStyledItemDelegate::paint(painter, option, index);
    }
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override
    {
        ++editors;
        return QStyledItemDelegate::createEditor(parent, option, index);
    }
};
class ResourcesItemViewTests : public QObject
{
    Q_OBJECT
  private slots:
    void initTestCase() { Resources::installResources(*qApp); }
    void signaturePaletteKeepsNeutralInkAndDistinctInteractionBorders()
    {
        const auto colors = Resources::defaultThemePalette();
        QCOMPARE(colors.value("hover"), QColor("#f4f4f3"));
        QCOMPARE(colors.value("selection"), QColor("#f4f7fb"));
        QCOMPARE(colors.value("pressed"), QColor("#eeeeed"));
        QCOMPARE(colors.value("current"), QColor("#eef3f9"));
        QCOMPARE(colors.value("itemHover"), QColor("#f6f9fc"));
        QCOMPARE(colors.value("border"), QColor("#d9d9d8"));
        QCOMPARE(colors.value("controlBorder"), QColor("#d9d9d8"));
        QCOMPARE(colors.value("hoverBorder"), QColor("#8eafd1"));
        QCOMPARE(colors.value("focusBorder"), QColor("#15487f"));
        QCOMPARE(colors.value("statusBorder"), QColor("#d4d4d3"));
        QCOMPARE(colors.value("text"), QColor("#3c3c3b"));
        QCOMPARE(colors.value("selectionAccent"), QColor("#15487f"));
        QVERIFY(!Resources::defaultPaletteGroup(Resources::PaletteGroup::Font).contains("selectionAccent"));
        QCOMPARE(qApp->palette().color(QPalette::HighlightedText), colors.value("text"));
        QCOMPARE(qApp->palette().color(QPalette::Highlight), colors.value("selection"));
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
        QCOMPARE(qApp->palette().color(QPalette::Accent), colors.value("text"));
#endif
    }
    void selectedTreeRowsDoNotPaintLeadingRails()
    {
        QTreeWidget tree;
        tree.setHeaderLabels({"Feature", "Value"});
        tree.setSelectionBehavior(QAbstractItemView::SelectRows);
        auto* row = new QTreeWidgetItem(&tree, {"Exposure", "120"});
        tree.resize(360, 150); tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        tree.setCurrentItem(row);
        const auto image = tree.viewport()->grab().toImage();
        const qreal dpr = image.devicePixelRatio();
        const int y = qRound(tree.visualItemRect(row).center().y() * dpr);
        for (int x = qRound(2 * dpr); x < qRound(16 * dpr); ++x)
            QVERIFY2(qGray(image.pixelColor(x, y).rgb()) > 200, "A native selection rail remains outside the row capsule.");
    }
    void deviceFeatureTreeHoversAndSelectsWholeRows()
    {
        QTreeWidget tree;
        tree.setProperty("treeRole", "DeviceFeatureTree");
        tree.setHeaderLabels({"Feature", "Value"});
        auto* hovered = new QTreeWidgetItem(&tree, {"Exposure", "120"});
        auto* selected = new QTreeWidgetItem(&tree, {"Gain", "1.25"});
        tree.resize(360, 150);
        tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        QCOMPARE(tree.selectionBehavior(), QAbstractItemView::SelectRows);
        QVERIFY(tree.property("menuItemInk").toBool());
        tree.setFocus();
        // Menu ink changes presentation while selecting the complete feature row.
        QTest::mouseClick(tree.viewport(), Qt::LeftButton, {}, tree.visualRect(tree.indexFromItem(selected, 0)).center());
        QCOMPARE(tree.selectionModel()->selectedIndexes().size(), 2);
        movePointer(tree.viewport(), tree.visualRect(tree.indexFromItem(hovered, 1)).center());
        tree.viewport()->repaint();
        const auto image = tree.viewport()->grab().toImage();
        const auto sample = [&](QTreeWidgetItem* item, int column) {
            const QPoint point = tree.visualRect(tree.indexFromItem(item, column)).center();
            return image.pixelColor(qRound(point.x() * image.devicePixelRatio()), qRound(point.y() * image.devicePixelRatio()));
        };
        const auto colors = Resources::themePalette();
        for (int column : {0, 1}) {
            QCOMPARE(sample(selected, column), colors.value("surface"));
            QCOMPARE(sample(hovered, column), colors.value("surface"));
        }
    }
    void treeColumnsDragAndRetainWidths_data()
    {
        QTest::addColumn<bool>("themed");
        QTest::newRow("plain-tree") << false;
        QTest::newRow("themed-tree") << true;
    }
    void treeColumnsDragAndRetainWidths()
    {
        QFETCH(bool, themed);
        std::unique_ptr<QTreeWidget> tree(themed ? new ThemedTreeWidget : new QTreeWidget);
        tree->setHeaderLabels({"Name", "Address", "Status"});
        tree->header()->setSectionResizeMode(0, QHeaderView::Fixed);
        tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        tree->header()->setSectionResizeMode(2, QHeaderView::Stretch);
        tree->header()->setStretchLastSection(true);
        new QTreeWidgetItem(tree.get(), {"Camera", "192.0.2.10", "Ready"});
        tree->resize(600, 180); tree->show();
        QVERIFY(QTest::qWaitForWindowExposed(tree.get()));
        auto* header = tree->header();
        QVERIFY(!header->stretchLastSection());
        for (int column = 0; column < 3; ++column) {
            QCOMPARE(header->sectionResizeMode(column), QHeaderView::Interactive);
            header->resizeSection(column, 140);
        }
        // Exercise native pointer resizing, including the last section boundary.
        for (int column = 0; column < 3; ++column) {
            const QPoint edge(header->sectionViewportPosition(column) + header->sectionSize(column) - 1, header->height() / 2);
            QTest::mousePress(header->viewport(), Qt::LeftButton, {}, edge);
            QTest::mouseMove(header->viewport(), edge + QPoint(25, 0));
            QTest::mouseRelease(header->viewport(), Qt::LeftButton, {}, edge + QPoint(25, 0));
            QCOMPARE(header->sectionSize(column), 165);
        }
        tree->clear(); new QTreeWidgetItem(tree.get(), {"Replacement", "198.51.100.10", "Busy"});
        QEvent polish(QEvent::Polish); QApplication::sendEvent(tree.get(), &polish);
        tree->hide(); tree->show(); QCoreApplication::processEvents();
        for (int column = 0; column < 3; ++column) QCOMPARE(header->sectionSize(column), 165);
    }
    void treeColumnsFollowViewportResize_data()
    {
        QTest::addColumn<bool>("rtl");
        QTest::newRow("ltr") << false; QTest::newRow("rtl") << true;
    }
    void treeColumnsFollowViewportResize()
    {
        QFETCH(bool, rtl);
        QTreeWidget tree; tree.setHeaderLabels({"A long device title", "Address", "Hidden", "Status"});
        tree.setLayoutDirection(rtl ? Qt::RightToLeft : Qt::LeftToRight);
        tree.header()->setMinimumSectionSize(30); tree.setColumnHidden(2, true);
        tree.resize(650, 180); tree.show(); QVERIFY(QTest::qWaitForWindowExposed(&tree));
        auto* header = tree.header();
        header->resizeSection(0, 300); header->resizeSection(1, 200); header->resizeSection(3, 100);
        tree.resize(420, 180);
        QTRY_COMPARE(header->sectionSize(0) + header->sectionSize(1) + header->sectionSize(3), tree.viewport()->width());
        QVERIFY(qAbs(header->sectionSize(0) - 3 * header->sectionSize(3)) <= 2);
        QVERIFY(qAbs(header->sectionSize(1) - 2 * header->sectionSize(3)) <= 2);
        QTRY_VERIFY(!tree.horizontalScrollBar()->isVisible());
        QVERIFY(tree.isColumnHidden(2));
        QCOMPARE(header->textElideMode(), Qt::ElideRight);
        const int small = header->sectionSize(0);
        tree.resize(800, 180);
        QTRY_COMPARE(header->sectionSize(0) + header->sectionSize(1) + header->sectionSize(3), tree.viewport()->width());
        QVERIFY(header->sectionSize(0) > small);
        // Near minimum widths, redistribution clamps small columns and still fits.
        tree.resize(130, 180);
        QTRY_COMPARE(header->sectionSize(0) + header->sectionSize(1) + header->sectionSize(3), tree.viewport()->width());
        for (int column : {0, 1, 3}) {
            QVERIFY(header->sectionSize(column) >= 30);
            QCOMPARE(header->sectionResizeMode(column), QHeaderView::Interactive);
        }
    }
    void deviceFeatureTreeGivesFeatureColumnTheLargerShare()
    {
        QTreeWidget tree;
        tree.setProperty("treeRole", "DeviceFeatureTree");
        tree.setHeaderLabels({"Feature", "Value"});
        new QTreeWidgetItem(&tree, {"AcquisitionFrameRateEnable", "On"});
        tree.resize(360, 150);
        tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        const int available = tree.viewport()->width();
        QTRY_COMPARE(tree.header()->sectionSize(0), available * 3 / 5);
        QCOMPARE(tree.header()->sectionResizeMode(1), QHeaderView::Interactive);
        QCOMPARE(tree.header()->sectionSize(1), available - tree.header()->sectionSize(0));
    }
    void menuInkColorsIdentityWithoutRowFills()
    {
        ThemedTreeWidget tree;
        tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Row);
        Resources::setItemSelectionAppearance(&tree, Resources::ItemSelectionAppearance::MenuInk);
        tree.setHeaderHidden(true);
        tree.setRootIsDecorated(false);
        auto* selected = new QTreeWidgetItem(&tree, {"Selected identity"});
        auto* hovered = new QTreeWidgetItem(&tree, {"Hovered identity"});
        selected->setIcon(0, QIcon(":/Resources/icon/camera-48.png"));
        hovered->setIcon(0, selected->icon(0));
        auto* cardRow = new QTreeWidgetItem(&tree);
        cardRow->setSizeHint(0, QSize(240, 30));
        auto* card = new QWidget;
        auto* layout = new QHBoxLayout(card);
        auto* title = new QLabel("Card identity", card);
        title->setProperty("itemRole", "title");
        auto* icon = new QLabel(card);
        icon->setProperty("itemRole", "icon");
        icon->setProperty("itemIcon", selected->icon(0));
        icon->setProperty("itemIconSize", QSize(16, 16));
        layout->addWidget(icon); layout->addWidget(title);
        tree.setItemWidget(cardRow, 0, card);
        tree.resize(360, 170); tree.show(); tree.activateWindow();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        QVERIFY(QTest::qWaitForWindowActive(&tree));
        tree.setCurrentItem(selected);
        movePointer(tree.viewport(), tree.visualItemRect(hovered).center());
        const QImage image = tree.viewport()->grab().toImage();
        const auto colors = Resources::themePalette();
        for (auto* item : {selected, hovered}) {
            const QRect row = tree.visualItemRect(item);
            const QPoint blank(row.right() - 8, row.center().y());
            QCOMPARE(image.pixelColor(blank * image.devicePixelRatio()), colors.value("surface"));
        }
        const auto accentCount = [&](QTreeWidgetItem* item) -> int {
            int blue = 0;
            const QRect row = tree.visualItemRect(item);
            const QRect pixels(QPoint(row.topLeft() * image.devicePixelRatio()),
                               QSize(row.size() * image.devicePixelRatio()));
            for (int y = pixels.top(); y < pixels.bottom(); ++y)
                for (int x = pixels.left() + qRound(40 * image.devicePixelRatio()); x < pixels.right(); ++x)
                    if (image.pixelColor(x, y) == colors.value("selectionAccent")) ++blue;
            return blue;
        };
        // Selection keeps accented ink; hover is neutral semibold with no accent pixels.
        QVERIFY2(accentCount(selected) > 10, "Selected identity");
        QCOMPARE(accentCount(hovered), 0);
        // Ordinary MenuInk does not paint a branch marker.
        const QRect selectedRow = tree.visualItemRect(selected);
        for (int y = qRound(selectedRow.top() * image.devicePixelRatio());
             y < qRound(selectedRow.bottom() * image.devicePixelRatio()); ++y)
            for (int x = 0; x < qCeil(2 * image.devicePixelRatio()); ++x)
                QVERIFY(image.pixelColor(x, y) != colors.value("selectionAccent"));
        movePointer(tree.viewport(), QPoint(tree.viewport()->width() - 8, tree.viewport()->height() - 8));
        QVERIFY(!tree.viewport()->grab().isNull());
        const QImage originalIcon = icon->pixmap().toImage();
        QVERIFY(!originalIcon.isNull());
        // Keep selection elsewhere: index-widget hover emphasizes neutrally without accent ink.
        movePointer(title, title->rect().center());
        QTRY_COMPARE(card->property("itemInkState").toString(), QString("hover"));
        QVERIFY(!tree.viewport()->grab().isNull());
        QCOMPARE(tree.currentItem(), selected);
        QVERIFY(!cardRow->isSelected());
        QCOMPARE(card->property("itemInkState").toString(), QString("hover"));
        QCOMPARE(title->palette().color(QPalette::WindowText), colors.value("text"));
        QVERIFY(title->font().weight() >= QFont::DemiBold);
        QCOMPARE(icon->pixmap().toImage(), originalIcon);
        tree.setCurrentItem(cardRow);
        QTRY_COMPARE(card->property("itemInkState").toString(), QString("active"));
        QCOMPARE(title->palette().color(QPalette::WindowText), colors.value("selectionAccent"));
        QVERIFY(title->font().weight() >= QFont::DemiBold);
        const QImage activeIcon = icon->pixmap().toImage();
        QVERIFY(activeIcon != originalIcon);
        bool accentInk = false;
        for (int y = 0; y < activeIcon.height(); ++y)
            for (int x = 0; x < activeIcon.width(); ++x)
                accentInk |= activeIcon.pixelColor(x, y) == colors.value("selectionAccent");
        QVERIFY(accentInk);
        tree.setCurrentItem(selected);
        movePointer(tree.viewport(), QPoint(tree.viewport()->width() - 8, tree.viewport()->height() - 8));
        QVERIFY(!tree.viewport()->grab().isNull());
        QCOMPARE(card->property("itemInkState").toString(), QString("normal"));
        QCOMPARE(title->palette().color(QPalette::WindowText), colors.value("text"));
        QCOMPARE(title->font().weight(), QFont::Normal);
        QCOMPARE(icon->pixmap().toImage(), originalIcon);
    }
    // A busy device panel disables its tree while a request runs. The selected target is still
    // the selected target, so it must keep accented bold ink instead of falling back to neutral.
    void menuInkSelectedIdentitySurvivesDisabledView()
    {
        ThemedTreeWidget tree;
        tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Row);
        Resources::setItemSelectionAppearance(&tree, Resources::ItemSelectionAppearance::MenuInk);
        tree.setHeaderHidden(true);
        tree.setRootIsDecorated(false);
        auto* selected = new QTreeWidgetItem(&tree, {"Basler acA1300-60gm"});
        auto* other = new QTreeWidgetItem(&tree, {"Euresys Playlink"});
        auto* cardRow = new QTreeWidgetItem(&tree);
        cardRow->setSizeHint(0, QSize(240, 30));
        auto* card = new QWidget;
        auto* layout = new QHBoxLayout(card);
        auto* title = new QLabel("Card identity", card);
        title->setProperty("itemRole", "title");
        layout->addWidget(title);
        tree.setItemWidget(cardRow, 0, card);
        tree.resize(360, 170);
        tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));

        const auto colors = Resources::themePalette();
        const auto accentPixels = [&](QTreeWidgetItem* item) -> int {
            const QImage image = tree.viewport()->grab().toImage();
            const qreal dpr = image.devicePixelRatio();
            const QRect row = tree.visualItemRect(item);
            int blue = 0;
            for (int y = qRound(row.top() * dpr); y < qRound(row.bottom() * dpr); ++y)
                for (int x = qRound(row.left() * dpr) + qRound(40 * dpr); x < qRound(row.right() * dpr); ++x)
                    if (image.pixelColor(x, y) == colors.value("selectionAccent")) ++blue;
            return blue;
        };
        const auto identityWeight = [&] {
            return title->font().weight();
        };

        // Enabled + selected: the selected row paints accented ink.
        tree.setCurrentItem(selected);
        tree.viewport()->repaint();
        const int enabledAccent = accentPixels(selected);
        QVERIFY2(enabledAccent > 10, "enabled selected row must paint accent ink");

        // Disabled while selected: identical accent ink, and selection cannot move.
        tree.setEnabled(false);
        tree.viewport()->repaint();
        QCOMPARE(accentPixels(selected), enabledAccent);
        QCOMPARE(tree.currentItem(), selected);
        const QModelIndex otherIndex = tree.indexFromItem(other, 0);
        QTest::mouseClick(tree.viewport(), Qt::LeftButton, {}, tree.visualRect(otherIndex).center());
        QCOMPARE(tree.currentItem(), selected);

        // Re-enabled: identity is unchanged across the busy round trip.
        tree.setEnabled(true);
        tree.viewport()->repaint();
        QCOMPARE(accentPixels(selected), enabledAccent);
        QCOMPARE(tree.currentItem(), selected);

        // The index-widget identity keeps accented bold ink while the view is disabled.
        tree.setCurrentItem(cardRow);
        tree.viewport()->repaint();
        QTRY_COMPARE(card->property("itemInkState").toString(), QString("active"));
        QCOMPARE(title->palette().color(QPalette::WindowText), colors.value("selectionAccent"));
        QVERIFY2(identityWeight() >= QFont::DemiBold, "active identity must stay emphasized");
        const int enabledWeight = identityWeight();
        tree.setEnabled(false);
        tree.viewport()->repaint();
        QCOMPARE(card->property("itemInkState").toString(), QString("active"));
        QCOMPARE(title->palette().color(QPalette::WindowText), colors.value("selectionAccent"));
        QCOMPARE(identityWeight(), enabledWeight);
        // Hover stays enabled-only: a disabled view cannot turn the active identity into hover.
        movePointer(tree.viewport(), tree.visualRect(otherIndex).center());
        tree.viewport()->repaint();
        QCOMPARE(card->property("itemInkState").toString(), QString("active"));
        QCOMPARE(title->palette().color(QPalette::WindowText), colors.value("selectionAccent"));
        tree.setEnabled(true);
        tree.viewport()->repaint();
        QCOMPARE(card->property("itemInkState").toString(), QString("active"));
        QCOMPARE(identityWeight(), enabledWeight);
    }
    // A consumer marks a row whose identity is connected; Resources owns the ink and weight.
    void emphasizedItemRolePaintsThemeAccentWithoutLocalFont()
    {
        ThemedTreeWidget tree;
        tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Row);
        Resources::setItemSelectionAppearance(&tree, Resources::ItemSelectionAppearance::MenuInk);
        tree.setHeaderHidden(true);
        tree.setRootIsDecorated(false);
        auto* emphasized = new QTreeWidgetItem(&tree, {"Basler acA1300-60gm"});
        auto* plain = new QTreeWidgetItem(&tree, {"Euresys Playlink"});
        emphasized->setData(0, Resources::EmphasizedItemInkRole, true);
        tree.resize(360, 140);
        tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));

        // The consumer supplies only the fact: no local font or foreground on the item.
        QCOMPARE(emphasized->font(0).weight(), QFont::Normal);
        QVERIFY(!emphasized->data(0, Qt::ForegroundRole).isValid());

        const auto colors = Resources::themePalette();
        const auto accentCount = [&](QTreeWidgetItem* item) -> int {
            const QImage image = tree.viewport()->grab().toImage();
            const qreal dpr = image.devicePixelRatio();
            const QRect row = tree.visualItemRect(item);
            int blue = 0;
            for (int y = qRound(row.top() * dpr); y < qRound(row.bottom() * dpr); ++y)
                for (int x = qRound(row.left() * dpr) + qRound(20 * dpr); x < qRound(row.right() * dpr); ++x)
                    if (image.pixelColor(x, y) == colors.value("selectionAccent")) ++blue;
            return blue;
        };
        QVERIFY2(accentCount(emphasized) > 10, "emphasized identity must paint theme accent ink");
        QCOMPARE(accentCount(plain), 0);
        tree.setEnabled(false);
        tree.viewport()->repaint();
        QVERIFY2(accentCount(emphasized) > 10, "emphasized identity keeps ink while disabled");

        // Emphasized identity outranks hover. Reverting the precedence would paint the neutral
        // hover ink here and drop these accent pixels to zero.
        tree.setEnabled(true);
        const int atRest = accentCount(emphasized);
        movePointer(tree.viewport(), tree.visualItemRect(emphasized).center());
        tree.viewport()->repaint();
        QCOMPARE(accentCount(emphasized), atRest);
        QVERIFY2(accentCount(emphasized) > 10, "emphasized identity keeps accent ink under hover");
    }
    void menuInkBranchMarkerSelectionAndBranches_data()
    {
        QTest::addColumn<bool>("rtl");
        QTest::newRow("ltr") << false;
        QTest::newRow("rtl") << true;
    }
    void menuInkBranchMarkerSelectionAndBranches()
    {
        QFETCH(bool, rtl);
        const auto original = Resources::themePalette();
        const auto restore = qScopeGuard([&] { Resources::setThemePalette(original); });
        const QColor focus("#1f9d55");
        QVERIFY(Resources::setThemePalette({{"focusBorder", focus}}));
        ThemedTreeWidget tree;
        tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Row);
        Resources::setItemSelectionAppearance(
            &tree, Resources::ItemSelectionAppearance::MenuInkWithBranchMarker);
        tree.setLayoutDirection(rtl ? Qt::RightToLeft : Qt::LeftToRight);
        tree.setHeaderLabels({"Target", "Value"});
        tree.header()->resizeSection(0, 220);
        tree.setRootIsDecorated(true);
        auto* parent = new QTreeWidgetItem(&tree, {"GigE Vision Interface", {}});
        auto* live = new QTreeWidgetItem(parent, {"ace 2 Pro 22001234", {}});
        auto* selected = new QTreeWidgetItem(parent, {"ace 2 Pro 22001235", {}});
        auto* failed = new QTreeWidgetItem(parent, {"boost 22001236", {}});
        const auto colors = Resources::themePalette();
        failed->setForeground(0, QBrush(colors.value(QStringLiteral("errorText"))));
        tree.expandAll();
        tree.resize(420, 240);
        tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        const QColor accent = colors.value(QStringLiteral("selectionAccent"));
        const auto grab = [&] {
            tree.viewport()->repaint();
            return tree.viewport()->grab().toImage();
        };
        const auto identityRect = [&](QTreeWidgetItem* item) {
            return tree.visualRect(tree.indexFromItem(item, 0));
        };
        const auto slotFor = [&](QTreeWidgetItem* item) {
            const QRect row = identityRect(item);
            const int width = tree.indentation();
            return rtl ? QRect(row.right() + 1, row.top(), width, row.height())
                       : QRect(row.left() - width, row.top(), width, row.height());
        };
        const auto pixelRect = [&](const QRect& logical) {
            const qreal dpr = tree.devicePixelRatioF();
            return QRect(qFloor(logical.left() * dpr), qFloor(logical.top() * dpr),
                         qCeil(logical.width() * dpr), qCeil(logical.height() * dpr));
        };
        const auto count = [&](const QImage& image, const QRect& logical, const QColor& color) {
            const QRect area = pixelRect(logical).intersected(image.rect());
            int pixels = 0;
            for (int y = area.top(); y < area.bottom(); ++y)
                for (int x = area.left(); x < area.right(); ++x)
                    if (image.pixelColor(x, y) == color) ++pixels;
            return pixels;
        };
        const auto contentFor = [&](const QRect& row, const QRect& slot) {
            return rtl ? QRect(row.left(), row.top(), slot.left() - row.left(), row.height())
                       : QRect(slot.right() + 1, row.top(), row.right() - slot.right(), row.height());
        };
        const auto hasFocusInk = [&](const QImage& image, const QRect& row) {
            const QRect area = pixelRect(row).intersected(image.rect());
            for (int y = area.top(); y < area.bottom(); ++y)
                for (int x = area.left(); x < area.right(); ++x) {
                    const QColor pixel = image.pixelColor(x, y);
                    if (pixel.green() > pixel.red() + 8 && pixel.green() > pixel.blue() + 8)
                        return true;
                }
            return false;
        };

        const QSize idleGeometry = tree.visualItemRect(selected).size();
        tree.setCurrentItem(selected);
        tree.selectionModel()->select(tree.indexFromItem(selected, 0),
            QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        QApplication::processEvents();
        const QImage leafImage = grab();
        const QRect leafSlot = slotFor(selected);
        const QRect parentSlot = slotFor(parent);
        QVERIFY2(count(leafImage, leafSlot, accent) > 0,
                 "selected leaf paints one accent dot in its own expander slot");
        QCOMPARE(count(leafImage, parentSlot, accent), 0);
        QVERIFY2(count(leafImage, contentFor(identityRect(selected), leafSlot), accent) > 5,
                 "selected label is accent");
        QVERIFY2(count(leafImage, identityRect(failed), colors.value("errorText")) > 5,
                 "unselected error ink stays visible");
        QCOMPARE(tree.visualItemRect(selected).size(), idleGeometry);
        QVERIFY2(!hasFocusInk(leafImage, tree.visualItemRect(selected)),
                 "the selection appearance adds no focus ring");
        // No viewport-edge stripe: the branch slot starts after the leading indentation.
        for (int y = tree.visualItemRect(selected).top() + 1;
             y < tree.visualItemRect(selected).bottom(); ++y)
            for (int x = 0; x < qCeil(2 * tree.devicePixelRatioF()); ++x)
                QVERIFY2(leafImage.pixelColor(rtl ? leafImage.width() - x - 1 : x,
                                              qRound(y * tree.devicePixelRatioF())) != accent,
                         "selection paints no leading stripe");

        // Selecting the parent tints only its arrow; the leaf dot disappears.
        tree.setCurrentItem(parent);
        tree.selectionModel()->select(tree.indexFromItem(parent, 0),
            QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        QApplication::processEvents();
        const QImage parentImage = grab();
        const auto blueInkPixels = [&](const QImage& image, const QRect& logical) {
            const QRect area = pixelRect(logical).intersected(image.rect());
            int result = 0;
            for (int y = area.top(); y <= area.bottom(); ++y)
                for (int x = area.left(); x <= area.right(); ++x) {
                    const QColor pixel = image.pixelColor(x, y);
                    if (pixel.blue() > pixel.red() + 16 && pixel.blue() > pixel.green() + 8)
                        ++result;
                }
            return result;
        };
        // The 16-DIP arrow is resampled from an antialiased asset; it need
        // not contain a fully opaque pixel with the exact accent RGB.
        QVERIFY2(blueInkPixels(parentImage, slotFor(parent)) > 0,
                 "selected parent keeps its arrow shape with accent ink");
        QCOMPARE(blueInkPixels(leafImage, parentSlot), 0);
        QCOMPARE(count(parentImage, leafSlot, accent), 0);
        QVERIFY(parent->isExpanded());

        // The native branch slot still toggles expansion by mouse.
        const QRect parentRow = identityRect(parent);
        const QPoint arrow = rtl
            ? QPoint(parentRow.right() + tree.indentation() / 2, parentRow.center().y())
            : QPoint(parentRow.left() - tree.indentation() / 2, parentRow.center().y());
        QTest::mouseClick(tree.viewport(), Qt::LeftButton, {}, arrow);
        QApplication::processEvents();
        QVERIFY2(!parent->isExpanded(), "branch click still collapses the selected parent");
        QTest::mouseClick(tree.viewport(), Qt::LeftButton, {}, arrow);
        QApplication::processEvents();
        QVERIFY2(parent->isExpanded(), "branch click still expands the selected parent");

        // The chosen marker follows selection and survives focus loss.
        const int focusedMark = blueInkPixels(grab(), slotFor(parent));
        QVERIFY(focusedMark > 0);
        tree.clearFocus();
        QApplication::processEvents();
        QVERIFY2(blueInkPixels(grab(), slotFor(parent)) == focusedMark,
                 "selection marker remains on focus loss");
    }
    void menuInkBranchMarkerPreservesEmphasisAndInputModality()
    {
        ThemedTreeWidget tree;
        tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Row);
        Resources::setItemSelectionAppearance(
            &tree, Resources::ItemSelectionAppearance::MenuInkWithBranchMarker);
        struct CaptureDelegate : QStyledItemDelegate {
            using QStyledItemDelegate::QStyledItemDelegate;
            mutable QHash<QString, QStyleOptionViewItem> options;
            void paint(QPainter* painter, const QStyleOptionViewItem& option,
                       const QModelIndex& index) const override {
                options.insert(index.data().toString(), option);
                QStyledItemDelegate::paint(painter, option, index);
            }
        };
        auto* source = new CaptureDelegate(&tree);
        tree.setItemDelegate(source);
        tree.setHeaderLabels({"Target", "Value"});
        tree.setRootIsDecorated(false);
        const auto colors = Resources::themePalette();
        auto* selected = new QTreeWidgetItem(&tree, {"Selected identity", "Selected value"});
        auto* current = new QTreeWidgetItem(&tree, {"Keyboard current", "Current value"});
        auto* hovered = new QTreeWidgetItem(&tree, {"Hovered identity", "Hovered value"});
        auto* connected = new QTreeWidgetItem(&tree, {"Connected identity", "Connected value"});
        connected->setData(0, Resources::EmphasizedItemInkRole, true);
        connected->setData(1, Resources::EmphasizedItemInkRole, true);
        auto* errored = new QTreeWidgetItem(&tree, {"Errored identity", "Errored value"});
        errored->setForeground(0, QBrush(colors.value("errorText")));
        errored->setForeground(1, QBrush(colors.value("errorText")));
        tree.resize(520, 240);
        tree.show();
        tree.activateWindow();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        QVERIFY(QTest::qWaitForWindowActive(&tree));
        tree.setCurrentItem(selected);
        QVERIFY(selected->isSelected());
        tree.selectionModel()->setCurrentIndex(tree.indexFromItem(current, 0), QItemSelectionModel::NoUpdate);
        QKeyEvent key(QEvent::KeyPress, Qt::Key_Shift, Qt::NoModifier);
        QApplication::sendEvent(&tree, &key);
        source->options.clear();
        QVERIFY(!tree.viewport()->grab().isNull());
        const auto option = [&](const QString& text) { return source->options.value(text); };
        QVERIFY(source->options.contains("Selected value"));
        QVERIFY(source->options.contains("Current value"));
        QVERIFY(source->options.contains("Connected value"));
        QVERIFY(source->options.contains("Errored value"));
        // Selected is bold accent; keyboard-current is regular accent.
        QCOMPARE(option("Selected value").font.weight(), int(QFont::Bold));
        QCOMPARE(option("Selected value").palette.color(QPalette::Text), colors.value("selectionAccent"));
        QCOMPARE(option("Current value").font.weight(), int(QFont::Normal));
        QCOMPARE(option("Current value").palette.color(QPalette::Text), colors.value("selectionAccent"));
        // A resting connected identity remains distinct without becoming selected.
        QVERIFY(!connected->isSelected());
        QCOMPARE(option("Connected value").font.weight(), int(QFont::DemiBold));
        QCOMPARE(option("Connected value").palette.color(QPalette::Text), colors.value("selectionAccent"));
        QCOMPARE(option("Errored value").font.weight(), int(QFont::Normal));
        QCOMPARE(option("Errored value").palette.color(QPalette::Text), colors.value("errorText"));

        // Pointer input drops the keyboard-current ink and accents only the genuine hover.
        movePointer(tree.viewport(), tree.visualItemRect(hovered).center());
        source->options.clear();
        QVERIFY(!tree.viewport()->grab().isNull());
        QCOMPARE(option("Hovered value").font.weight(), int(QFont::Normal));
        QCOMPARE(option("Hovered value").palette.color(QPalette::Text), colors.value("selectionAccent"));
        QCOMPARE(option("Current value").palette.color(QPalette::Text), colors.value("text"));
        // Selection wins over hover.
        QCOMPARE(option("Selected value").font.weight(), int(QFont::Bold));
        QCOMPARE(option("Selected value").palette.color(QPalette::Text), colors.value("selectionAccent"));

        movePointer(tree.viewport(), tree.visualItemRect(connected).center());
        source->options.clear();
        QVERIFY(!tree.viewport()->grab().isNull());
        QVERIFY(source->options.contains("Connected value"));
        QCOMPARE(option("Connected value").font.weight(), int(QFont::Normal));
        QCOMPARE(option("Connected value").palette.color(QPalette::Text), colors.value("selectionAccent"));
    }
    void menuInkBranchMarkerKeepsSharedAccentForCardTitles()
    {
        ThemedTreeWidget tree;
        tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Row);
        Resources::setItemSelectionAppearance(
            &tree, Resources::ItemSelectionAppearance::MenuInkWithBranchMarker);
        tree.setHeaderHidden(true);
        const auto create = [&](const QString& title) {
            auto* row = new QTreeWidgetItem(&tree);
            auto* card = new QWidget;
            card->setAttribute(Qt::WA_TransparentForMouseEvents);
            auto* layout = new QHBoxLayout(card);
            auto* label = new QLabel(title, card);
            label->setProperty("itemRole", QStringLiteral("title"));
            layout->addWidget(label);
            tree.setItemWidget(row, 0, card);
            return qMakePair(row, label);
        };
        const auto [selected, selectedTitle] = create(QStringLiteral("Selected title"));
        const auto [tracked, trackedTitle] = create(QStringLiteral("Tracked title"));
        tree.resize(420, 180);
        tree.show();
        tree.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&tree));
        tree.setCurrentItem(selected);
        movePointer(tree.viewport(), tree.visualItemRect(tracked).center());
        tree.viewport()->repaint();
        QVERIFY(!tree.viewport()->grab().isNull());
        const QColor accent = Resources::themePalette().value(QStringLiteral("selectionAccent"));
        QCOMPARE(selectedTitle->palette().color(QPalette::WindowText), accent);
        QCOMPARE(selectedTitle->font().weight(), QFont::Bold);
        QCOMPARE(trackedTitle->palette().color(QPalette::WindowText), accent);
        QCOMPARE(trackedTitle->font().weight(), QFont::Normal);
    }

    void menuInkBranchMarkerRequiresRowSelectionTree()
    {
        ThemedTreeWidget tree;
        tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Cell);
        Resources::setItemSelectionAppearance(
            &tree, Resources::ItemSelectionAppearance::MenuInkWithBranchMarker);
        tree.setHeaderHidden(true);
        tree.setRootIsDecorated(true);
        auto* item = new QTreeWidgetItem(&tree, {"Cell selection"});
        tree.resize(320, 160);
        tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        QCOMPARE(tree.selectionBehavior(), QAbstractItemView::SelectItems);
        tree.setCurrentItem(item);
        QVERIFY(item->isSelected());
        tree.viewport()->repaint();
        const QImage image = tree.viewport()->grab().toImage();
        const QColor accent = Resources::themePalette().value(QStringLiteral("selectionAccent"));
        const QRect row = tree.visualRect(tree.indexFromItem(item, 0));
        QVERIFY(row.left() >= tree.indentation());
        for (int y = row.top() + 1; y < row.bottom(); ++y)
            for (int x = row.left() - tree.indentation(); x < row.left(); ++x)
                QVERIFY2(image.pixelColor(qRound(x * image.devicePixelRatio()),
                                          qRound(y * image.devicePixelRatio())) != accent,
                         "Cell selection falls back to MenuInk without branch markers.");
    }
    void menuInkBranchMarkerFollowsScrollAndTheme()
    {
        const auto original = Resources::themePalette();
        const auto restore = qScopeGuard([&] { Resources::setThemePalette(original); });
        const QColor accent("#2255cc");
        QVERIFY(Resources::setThemePalette({{"selectionAccent", accent}}));
        ThemedTreeWidget tree;
        tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Row);
        Resources::setItemSelectionAppearance(
            &tree, Resources::ItemSelectionAppearance::MenuInkWithBranchMarker);
        tree.setRootIsDecorated(true);
        QTreeWidgetItem* last = nullptr;
        for (int row = 0; row < 40; ++row) {
            auto* parent = new QTreeWidgetItem(&tree, {QStringLiteral("Parent %1").arg(row)});
            last = new QTreeWidgetItem(parent, {QStringLiteral("Leaf %1").arg(row)});
        }
        tree.resize(320, 180);
        tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        tree.setCurrentItem(last);
        QVERIFY(last->isSelected());
        const auto markerCount = [&](const QColor& color) {
            const QImage image = tree.viewport()->grab().toImage();
            const QRect row = tree.visualItemRect(last);
            const int width = tree.indentation();
            const QRect logical(row.left() - width, row.top(), width, row.height());
            const qreal dpr = image.devicePixelRatio();
            const QRect area = QRect(qFloor(logical.left() * dpr), qFloor(logical.top() * dpr),
                                     qCeil(logical.width() * dpr), qCeil(logical.height() * dpr))
                                   .intersected(image.rect());
            int pixels = 0;
            for (int y = area.top(); y < area.bottom(); ++y)
                for (int x = area.left(); x < area.right(); ++x)
                    if (image.pixelColor(x, y) == color) ++pixels;
            return pixels;
        };
        tree.scrollToTop();
        QApplication::processEvents();
        tree.viewport()->repaint();
        QCOMPARE(markerCount(accent), 0);
        tree.scrollToBottom();
        QApplication::processEvents();
        tree.viewport()->repaint();
        QVERIFY(markerCount(accent) > 0);
        const QColor next("#cc5522");
        QVERIFY(Resources::setThemePalette({{"selectionAccent", next}}));
        tree.viewport()->repaint();
        QCOMPARE(markerCount(accent), 0);
        QVERIFY(markerCount(next) > 0);
    }
    void menuInkPlainDelegateEmphasizesNeutralHover()
    {
        // App QSS owns CE_ItemViewItem; clear it so MenuInk's drawControl reaches this style.
        // ItemViewTheme still defaults emphasisWeight to DemiBold without QSS property injection.
        // Destroy the capture widget before restoring QSS: restoring while a QProxyStyle is still
        // attached leaves QApplication's style sheet chain poisoned for the next setStyleSheet
        // (palettePatchesAreAtomicAndRefreshExistingWidgets SIGSEGVs when run immediately after).
        const QString sheet = qApp->styleSheet();
        qApp->setStyleSheet({});
        const auto restoreSheet = qScopeGuard([&] { qApp->setStyleSheet(sheet); });
        {
            ThemedTreeWidget tree;
            tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Row);
            Resources::setItemSelectionAppearance(&tree, Resources::ItemSelectionAppearance::MenuInk);
            tree.setHeaderHidden(true);
            tree.setRootIsDecorated(false);
            struct CaptureStyle : QProxyStyle {
                using QProxyStyle::QProxyStyle;
                mutable QHash<QString, int> weights;
                mutable QHash<QString, QColor> texts;
                void drawControl(ControlElement element, const QStyleOption *option,
                                 QPainter *painter, const QWidget *widget) const override
                {
                    if (element == CE_ItemViewItem)
                        if (const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
                            QString key = item->text;
                            if (key.isEmpty() && item->index.isValid())
                                key = item->index.data(Qt::DisplayRole).toString();
                            if (!key.isEmpty()) {
                                weights.insert(key, item->font.weight());
                                texts.insert(key, item->palette.color(QPalette::Text));
                            }
                        }
                    QProxyStyle::drawControl(element, option, painter, widget);
                }
            };
            // Default QProxyStyle uses the app style without taking ownership of it.
            auto *style = new CaptureStyle;
            style->setParent(&tree);
            tree.setStyle(style);
            auto *rest = new QTreeWidgetItem(&tree, {"Rest identity"});
            auto *hovered = new QTreeWidgetItem(&tree, {"Hovered identity"});
            auto *selected = new QTreeWidgetItem(&tree, {"Selected identity"});
            Q_UNUSED(rest);
            tree.resize(360, 180);
            tree.show();
            tree.activateWindow();
            QVERIFY(QTest::qWaitForWindowExposed(&tree));
            QVERIFY(QTest::qWaitForWindowActive(&tree));
            const auto colors = Resources::themePalette();
            tree.setCurrentItem(selected);
            movePointer(tree.viewport(), tree.visualItemRect(hovered).center());
            QVERIFY(tree.viewport()->underMouse());
            style->weights.clear();
            style->texts.clear();
            QVERIFY(!tree.viewport()->grab().isNull());
            QVERIFY2(style->weights.contains("Hovered identity"),
                     qPrintable(QString("keys=%1").arg(QStringList(style->weights.keys()).join(','))));
            QVERIFY(style->weights.value("Hovered identity") >= QFont::DemiBold);
            QCOMPARE(style->texts.value("Hovered identity"), colors.value("text"));
            QVERIFY(style->weights.contains("Rest identity"));
            QCOMPARE(style->weights.value("Rest identity"), int(QFont::Normal));
            QCOMPARE(style->texts.value("Rest identity"), colors.value("text"));
            QVERIFY(style->weights.contains("Selected identity"));
            QVERIFY(style->weights.value("Selected identity") >= QFont::DemiBold);
        } // tree + CaptureStyle destroyed before restoreSheet runs
    }
    void menuInkPreservesCheckIndicatorAndClickTarget()
    {
        ThemedTreeWidget tree;
        tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Row);
        Resources::setItemSelectionAppearance(&tree, Resources::ItemSelectionAppearance::MenuInk);
        tree.setHeaderHidden(true);
        tree.setRootIsDecorated(false);
        auto* item = new QTreeWidgetItem(&tree, {"Producer.cti"});
        item->setCheckState(0, Qt::Unchecked);
        tree.resize(360, 160);
        tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        const QModelIndex index = tree.model()->index(0, 0);
        struct Probe : QStyledItemDelegate { using QStyledItemDelegate::initStyleOption; } probe;
        QStyleOptionViewItem option;
        option.initFrom(&tree);
        option.rect = tree.visualRect(index);
        probe.initStyleOption(&option, index);
        const QRect indicator = tree.style()->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &option, &tree);
        QCOMPARE(indicator.size(), QSize(14, 14));
        movePointer(tree.viewport(), indicator.center());
        const qreal dpr = tree.devicePixelRatioF();
        const QRect pixels(QPoint(indicator.topLeft() * dpr), QSize(indicator.size() * dpr));
        const QImage unchecked = tree.viewport()->grab().toImage().copy(pixels);
        QTest::mouseClick(tree.viewport(), Qt::LeftButton, Qt::NoModifier, indicator.center());
        QCOMPARE(item->checkState(0), Qt::Checked);
        QVERIFY(tree.viewport()->grab().toImage().copy(pixels) != unchecked);
        QTest::mouseClick(tree.viewport(), Qt::LeftButton, Qt::NoModifier, indicator.center());
        QCOMPARE(item->checkState(0), Qt::Unchecked);
        QCOMPARE(tree.viewport()->grab().toImage().copy(pixels), unchecked);
    }
    void menuInkRowEmphasizesAllValueCells()
    {
        ThemedTreeWidget tree;
        tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Row);
        tree.setHeaderLabels({"Device", "IP", "MAC", "Status"});
        struct CaptureDelegate : QStyledItemDelegate {
            using QStyledItemDelegate::QStyledItemDelegate;
            mutable QHash<QString, QStyleOptionViewItem> options;
            void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override {
                options.insert(index.data().toString(), option);
                QStyledItemDelegate::paint(painter, option, index);
            }
        };
        auto* source = new CaptureDelegate(&tree); tree.setItemDelegate(source);
        Resources::setItemSelectionAppearance(&tree, Resources::ItemSelectionAppearance::MenuInk);
        auto* active = new QTreeWidgetItem(&tree, {"Selected", "Active IP", "Active MAC", "Active status"});
        auto* hovered = new QTreeWidgetItem(&tree, {"Hovered", "Hover IP", "Hover MAC", "Hover status"});
        tree.resize(650, 200); tree.show(); QVERIFY(QTest::qWaitForWindowExposed(&tree));
        tree.setCurrentItem(active);
        movePointer(tree.viewport(), tree.visualRect(tree.indexFromItem(hovered, 2)).center());
        QVERIFY(!tree.viewport()->grab().isNull());
        const auto colors = Resources::themePalette();
        for (int column = 1; column < 4; ++column) {
            const auto selected = source->options.value(active->text(column));
            const auto hover = source->options.value(hovered->text(column));
            QVERIFY(selected.font.weight() > QFont::Normal);
            QVERIFY(hover.font.weight() > QFont::Normal);
            QCOMPARE(selected.palette.color(QPalette::Text), colors.value("selectionAccent"));
            QCOMPARE(hover.palette.color(QPalette::Text), colors.value("text"));
        }
        tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Cell);
        QVERIFY(!tree.viewport()->grab().isNull());
        for (int column = 1; column < 4; ++column)
            QCOMPARE(source->options.value(active->text(column)).font.weight(), QFont::Normal);
    }
    void menuInkProductionValuePainterUsesEmphasizedFont()
    {
        const QString sheet = qApp->styleSheet(); qApp->setStyleSheet({});
        const auto restoreSheet = qScopeGuard([&] { qApp->setStyleSheet(sheet); });
        {
            ThemedTreeWidget tree; tree.setInteractionMode(ThemedTreeWidget::InteractionMode::Row);
            tree.setHeaderLabels({"Device", "IP", "MAC", "Status"});
            struct TextStyle : QProxyStyle {
                mutable QHash<QString, int> weights;
                void drawItemText(QPainter* painter, const QRect& rect, int flags, const QPalette& palette,
                    bool enabled, const QString& text, QPalette::ColorRole role) const override {
                    weights.insert(text, painter->font().weight());
                    QProxyStyle::drawItemText(painter, rect, flags, palette, enabled, text, role);
                }
            };
            auto* style = new TextStyle; style->setParent(&tree); tree.setStyle(style);
            Resources::setItemSelectionAppearance(&tree, Resources::ItemSelectionAppearance::MenuInk);
            auto* active = new QTreeWidgetItem(&tree, {"Selected", "Active IP", "Active MAC", "Active status"});
            auto* hovered = new QTreeWidgetItem(&tree, {"Hovered", "Hover IP", "Hover MAC", "Hover status"});
            auto* normal = new QTreeWidgetItem(&tree, {"Rest", "Rest IP", "Rest MAC", "Rest status"});
            tree.resize(720, 180); tree.show(); QVERIFY(QTest::qWaitForWindowExposed(&tree));
            tree.setCurrentItem(active);
            movePointer(tree.viewport(), tree.visualRect(tree.indexFromItem(hovered, 1)).center());
            QVERIFY(!tree.viewport()->grab().isNull());
            for (int column = 1; column < 4; ++column) {
                QVERIFY(style->weights.contains(active->text(column)));
                QVERIFY(style->weights.value(active->text(column)) > QFont::Normal);
                QVERIFY(style->weights.value(hovered->text(column)) > QFont::Normal);
                QCOMPARE(style->weights.value(normal->text(column)), QFont::Normal);
            }
        }
    }
    void menuInkPreservesValueDelegateAndEditorContract()
    {
        QTreeWidget tree;
        tree.setColumnCount(2);
        tree.setHeaderLabels({"Feature", "Value"});
        auto* source = new TrackingDelegate(&tree);
        tree.setItemDelegate(source);
        Resources::setItemSelectionAppearance(&tree, Resources::ItemSelectionAppearance::MenuInk);
        auto* row = new QTreeWidgetItem(&tree, {"Exposure", "120"});
        row->setFlags(row->flags() | Qt::ItemIsEditable);
        tree.resize(360, 150); tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        tree.setCurrentItem(row);
        QVERIFY(!tree.viewport()->grab().isNull());
        QVERIFY(source->paints > 0);
        tree.editItem(row, 1);
        QTRY_COMPARE(source->editors, 1);
        auto* editor = tree.findChild<QLineEdit*>();
        QVERIFY(editor);
        editor->setText("240");
        QTest::keyClick(editor, Qt::Key_Return);
        QTRY_COMPARE(row->text(1), QString("240"));
    }
    void incompleteThemeReloadIsAtomic()
    {
        const auto installed = qApp->styleSheet();
        const auto colors = Resources::themePalette();
        QTemporaryDir incomplete;
        QString error;
        QVERIFY(!Resources::reloadThemeFromDirectory(incomplete.path(), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(qApp->styleSheet(), installed);
        QCOMPARE(Resources::themePalette(), colors);
    }
    void palettePatchesAreAtomicAndRefreshExistingWidgets()
    {
        const auto original = Resources::themePalette();
        const auto restore = qScopeGuard([&] { Resources::setThemePalette(original); });
        QLineEdit editor("Existing control");
        editor.resize(220, 24);
        editor.show();
        QVERIFY(QTest::qWaitForWindowExposed(&editor));
        QVERIFY(Resources::setThemePalette({{"text", QColor("#234567")}, {"selection", QColor("#ddeeff")}}));
        QCOMPARE(editor.palette().color(QPalette::Text), QColor("#234567"));
        QCOMPARE(Resources::themePalette().value("selection"), QColor("#ddeeff"));
        const auto accepted = Resources::themePalette();
        QVERIFY(!Resources::setThemePalette({{"text", QColor("#abcdef")}, {"unknown", QColor("#112233")}}));
        QCOMPARE(Resources::themePalette(), accepted);
        QVERIFY(!Resources::setThemePalette({{"text", QColor()}}));
        QVERIFY(!Resources::setThemePalette({}));
        QCOMPARE(Resources::themePalette(), accepted);
        QVERIFY(Resources::setFontColor(QColor(20, 40, 60, 10)));
        QCOMPARE(Resources::fontColor(), QColor(20, 40, 60));
        QCOMPARE(Resources::themePalette().value("text"), Resources::fontColor());
        Resources::resetThemePalette();
        QCOMPARE(Resources::themePalette(), Resources::defaultThemePalette());
        QCOMPARE(editor.palette().color(QPalette::Text), Resources::defaultThemePalette().value("text"));
        QVERIFY(!qApp->styleSheet().contains(QRegularExpression("@[A-Z_]+@")));
    }
    void itemCanSuppressHoverAndSelectionFill()
    {
        QTreeWidget tree;
        tree.setHeaderHidden(true);
        tree.setRootIsDecorated(false);
        tree.setSelectionBehavior(QAbstractItemView::SelectRows);
        Resources::setItemSelectionAppearance(&tree, Resources::ItemSelectionAppearance::JoinedOnly);
        auto* quiet = new QTreeWidgetItem(&tree, {QStringLiteral("Connected")});
        auto* normal = new QTreeWidgetItem(&tree, {QStringLiteral("Discovered")});
        quiet->setData(0, Resources::SuppressItemInteractionFillRole, true);
        tree.resize(360, 150);
        tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));

        const auto sample = [&](QTreeWidgetItem* item) {
            const auto image = tree.viewport()->grab().toImage();
            const QPoint point = tree.visualItemRect(item).center();
            return image.pixelColor(qRound(point.x() * image.devicePixelRatio()),
                                    qRound(point.y() * image.devicePixelRatio()));
        };
        const QColor base = tree.palette().base().color();
        movePointer(tree.viewport(), tree.visualItemRect(quiet).center());
        QCOMPARE(sample(quiet), base);
        tree.setCurrentItem(quiet);
        QVERIFY(quiet->isSelected());
        QCOMPARE(sample(quiet), base);

        movePointer(tree.viewport(), tree.visualItemRect(normal).center());
        QCOMPARE(sample(normal), Resources::themePalette().value(QStringLiteral("itemHover")));
        tree.setCurrentItem(normal);
        QCOMPARE(sample(normal), tree.palette().highlight().color());
    }

    void joinedOnlyKeepsAdjacentCellsContinuous()
    {
        QTableWidget table(2, 3);
        table.setShowGrid(false);
        table.setSelectionMode(QAbstractItemView::ExtendedSelection);
        table.resize(450, 180);
        table.show();
        QVERIFY(QTest::qWaitForWindowExposed(&table));
        table.activateWindow();
        table.setFocus();
        table.selectAll();
        table.selectionModel()->setCurrentIndex(table.model()->index(0, 1), QItemSelectionModel::NoUpdate);
        Resources::setItemSelectionAppearance(&table, Resources::ItemSelectionAppearance::JoinedOnly);
        const auto sample = [](const QImage& image, QPoint p) {
            return image.pixelColor(qRound(p.x() * image.devicePixelRatio()),
                                    qRound(p.y() * image.devicePixelRatio()));
        };
        auto image = table.viewport()->grab().toImage();
        for (int column = 0; column < 3; ++column)
        {
            const QRect rect = table.visualRect(table.model()->index(0, column));
            QCOMPARE(sample(image, rect.center()), table.palette().highlight().color());
            if (column < 2)
                QCOMPARE(sample(image, QPoint(rect.right(), rect.center().y())), table.palette().highlight().color());
        }
        Resources::setItemSelectionAppearance(&table, Resources::ItemSelectionAppearance::CurrentCell);
        image = table.viewport()->grab().toImage();
        QCOMPARE(sample(image, table.visualRect(table.currentIndex()).center()), Resources::themePalette().value(QStringLiteral("current")));
        QCOMPARE(table.selectionModel()->selectedIndexes().size(), 6);
    }
    void unselectedKeyboardCurrentRemainsVisible_data()
    {
        QTest::addColumn<bool>("ctrlClick");
        QTest::newRow("ctrl-arrow") << false;
        QTest::newRow("ctrl-click-deselect") << true;
    }
    void joinedOnlyTreeAndList_data()
    {
        QTest::addColumn<bool>("tree");
        QTest::newRow("tree") << true;
        QTest::newRow("list") << false;
    }
    void joinedOnlyTreeAndList()
    {
        QFETCH(bool, tree);
        QStandardItemModel model(2, 3);
        std::unique_ptr<QAbstractItemView> view(tree
            ? static_cast<QAbstractItemView*>(new QTreeView)
            : static_cast<QAbstractItemView*>(new QListView));
        view->setModel(&model);
        view->setSelectionMode(QAbstractItemView::ExtendedSelection);
        if (auto* treeView = qobject_cast<QTreeView*>(view.get()))
            treeView->setRootIsDecorated(false);
        view->resize(450, 180);
        view->show();
        QVERIFY(QTest::qWaitForWindowExposed(view.get()));
        view->activateWindow();
        view->setFocus();
        view->selectAll();
        view->selectionModel()->setCurrentIndex(model.index(0, 0), QItemSelectionModel::NoUpdate);
        Resources::setItemSelectionAppearance(view.get(), Resources::ItemSelectionAppearance::JoinedOnly);
        const auto image = view->viewport()->grab().toImage();
        for (int row = 0; row < 2; ++row)
        {
            const QPoint p = view->visualRect(model.index(row, 0)).center();
            QCOMPARE(image.pixelColor(qRound(p.x() * image.devicePixelRatio()),
                                      qRound(p.y() * image.devicePixelRatio())),
                     view->palette().highlight().color());
        }
    }
    void unselectedKeyboardCurrentRemainsVisible()
    {
        QFETCH(bool, ctrlClick);
        QTableWidget table(1, 3);
        table.setShowGrid(false);
        table.setSelectionMode(QAbstractItemView::ExtendedSelection);
        table.resize(450, 160);
        table.show();
        QVERIFY(QTest::qWaitForWindowExposed(&table));
        table.activateWindow();
        table.setFocus();
        const auto first = table.model()->index(0, 0);
        table.selectionModel()->setCurrentIndex(first, QItemSelectionModel::ClearAndSelect);
        if (ctrlClick)
            QTest::mouseClick(table.viewport(), Qt::LeftButton, Qt::ControlModifier, table.visualRect(first).center());
        else
            QTest::keyClick(&table, Qt::Key_Right, Qt::ControlModifier);
        QVERIFY(table.currentIndex().isValid());
        QVERIFY(!table.selectionModel()->isSelected(table.currentIndex()));
        const QRect rect = table.visualRect(table.currentIndex());
        const auto image = table.viewport()->grab().toImage();
        const qreal dpr = image.devicePixelRatio();
        const QColor edge = image.pixelColor(qRound(rect.center().x() * dpr), qRound((rect.top() + 1) * dpr));
        const QColor center = image.pixelColor(qRound(rect.center().x() * dpr), qRound(rect.center().y() * dpr));
        QVERIFY2(qGray(center.rgb()) - qGray(edge.rgb()) >= 20, qPrintable(edge.name()));
        QVERIFY(center != Resources::themePalette().value(QStringLiteral("current")));
    }
    void currentCellIsFilledWithinJoinedSelection_data()
    {
        QTest::addColumn<bool>("treeView");
        QTest::addColumn<bool>("rtl");
        for (bool tree : {false, true})
            for (bool rtl : {false, true})
                QTest::newRow(qPrintable(QString("%1-%2").arg(tree).arg(rtl))) << tree << rtl;
    }
    void currentCellIsFilledWithinJoinedSelection()
    {
        // Use a contrasting test palette to detect seam overwrites independently of the pale factory colors.
        const auto original = Resources::themePalette();
        const auto restore = qScopeGuard([&] { Resources::setThemePalette(original); });
        QVERIFY(Resources::setThemePalette({{"selection", QColor("#e6e6e5")}, {"current", QColor("#d4d4d3")}}));
        QFETCH(bool, treeView);
        QFETCH(bool, rtl);
        std::unique_ptr<QAbstractItemView> view(treeView
            ? static_cast<QAbstractItemView*>(new QTreeView)
            : static_cast<QAbstractItemView*>(new QTableView));
        QStandardItemModel model(2, 3);
        view->setModel(&model);
        view->setLayoutDirection(rtl ? Qt::RightToLeft : Qt::LeftToRight);
        view->setSelectionBehavior(QAbstractItemView::SelectRows);
        if (auto* tree = qobject_cast<QTreeView*>(view.get())) tree->setRootIsDecorated(false);
        if (auto* table = qobject_cast<QTableView*>(view.get())) table->setShowGrid(false);
        view->resize(470, 180);
        view->show();
        QVERIFY(QTest::qWaitForWindowExposed(view.get()));
        view->activateWindow();
        view->setFocus();
        view->selectionModel()->select(model.index(0, 0), QItemSelectionModel::Select | QItemSelectionModel::Rows);
        view->selectionModel()->select(model.index(1, 0), QItemSelectionModel::Select | QItemSelectionModel::Rows);
        const auto sample = [&](const QImage& image, QPoint point) {
            return image.pixelColor(qRound(point.x() * image.devicePixelRatio()),
                                    qRound(point.y() * image.devicePixelRatio()));
        };
        for (int column : {0, 1, 2})
        {
            const auto current = model.index(0, column);
            view->selectionModel()->setCurrentIndex(current, QItemSelectionModel::NoUpdate);
            QCoreApplication::processEvents();
            const auto image = view->viewport()->grab().toImage();
            const QRect rect = view->visualRect(current);
            QCOMPARE(sample(image, rect.center()), Resources::themePalette().value(QStringLiteral("current")));
            // Current and selection fills share the same top/bottom edges.
            QCOMPARE(sample(image, QPoint(rect.center().x(), rect.top() + 1)), Resources::themePalette().value(QStringLiteral("current")));
            QCOMPARE(sample(image, QPoint(rect.center().x(), rect.bottom() - 1)), Resources::themePalette().value(QStringLiteral("current")));
            // Later columns/rows must not paint their seam overlap over the current capsule.
            for (const QPoint edge : {QPoint(rect.right(), rect.center().y()),
                                     QPoint(rect.center().x(), rect.bottom())})
            {
                const QColor color = sample(image, edge);
                const QColor currentColor = Resources::themePalette().value(QStringLiteral("current"));
                // Fractional DPR can blend the boundary pixel; a neighbor repaint
                // replaces it with the much lighter selection color instead.
                QVERIFY2(qAbs(color.red() - currentColor.red()) <= 8 &&
                             qAbs(color.green() - currentColor.green()) <= 8 &&
                             qAbs(color.blue() - currentColor.blue()) <= 8,
                         qPrintable(QString("Current-cell edge overwritten at %1,%2: %3")
                             .arg(edge.x()).arg(edge.y()).arg(color.name())));
            }
            for (int other = 0; other < 3; ++other)
                if (other != column)
                    QCOMPARE(sample(image, view->visualRect(model.index(0, other)).center()),
                             view->palette().highlight().color());
        }
    }
    void itemCheckUsesLeadingEdgeAndMatchingHitRect_data()
    {
        QTest::addColumn<bool>("rtl");
        QTest::newRow("ltr") << false;
        QTest::newRow("rtl") << true;
    }
    void listCurrentCellUsesSharedFill()
    {
        QListWidget list;
        list.setSelectionMode(QAbstractItemView::ExtendedSelection);
        list.addItems({QString(), QString()});
        list.resize(320, 150);
        list.show();
        QVERIFY(QTest::qWaitForWindowExposed(&list));
        list.activateWindow();
        list.setFocus();
        list.selectAll();
        list.setCurrentRow(1, QItemSelectionModel::NoUpdate);
        const QImage image = list.viewport()->grab().toImage();
        for (int row = 0; row < 2; ++row)
        {
            const QPoint point = list.visualItemRect(list.item(row)).center();
            QCOMPARE(image.pixelColor(qRound(point.x() * image.devicePixelRatio()),
                                      qRound(point.y() * image.devicePixelRatio())),
                     row == 1 ? Resources::themePalette().value(QStringLiteral("current")) : list.palette().highlight().color());
        }
    }
    void rowCheckRetainsHoverArtwork_data()
    {
        QTest::addColumn<bool>("table");
        QTest::addColumn<int>("sample");
        QTest::addColumn<bool>("hovered");
        for (bool table : {false, true})
            for (int sample = 0; sample < 6; ++sample)
                for (bool hovered : {false, true})
                    QTest::newRow(qPrintable(QString("%1-%2-%3").arg(table ? "table" : "tree")
                        .arg(sample).arg(hovered))) << table << sample << hovered;
    }
    void rowCheckRetainsHoverArtwork()
    {
        QFETCH(bool, table);
        QFETCH(int, sample);
        QFETCH(bool, hovered);
        const auto state = sample % 3 == 0 ? Qt::Unchecked
            : sample % 3 == 1 ? Qt::Checked : Qt::PartiallyChecked;
        const bool enabled = sample < 3;
        std::unique_ptr<QAbstractItemView> view;
        QModelIndex index;
        if (table) {
            auto* widget = new QTableWidget(1, 1);
            auto* item = new QTableWidgetItem("Producer.cti");
            item->setCheckState(state);
            widget->setItem(0, 0, item);
            view.reset(widget);
            index = widget->model()->index(0, 0);
        } else {
            auto* widget = new ThemedTreeWidget;
            widget->setHeaderHidden(true);
            widget->setRootIsDecorated(false);
            auto* item = new QTreeWidgetItem(widget, {"Producer.cti"});
            item->setCheckState(0, state);
            view.reset(widget);
            index = widget->model()->index(0, 0);
        }
        view->setProperty("interactionMode", "row");
        view->setEnabled(enabled);
        view->resize(400, 160);
        view->show();
        QApplication::processEvents();
        view->clearFocus();
        struct Probe : QStyledItemDelegate { using QStyledItemDelegate::initStyleOption; } probe;
        QStyleOptionViewItem option;
        option.initFrom(view.get());
        option.widget = view.get();
        option.rect = view->visualRect(index);
        probe.initStyleOption(&option, index);
        option.state.setFlag(QStyle::State_Enabled, enabled);
        option.state.setFlag(QStyle::State_MouseOver, hovered);
        option.state &= ~(QStyle::State_HasFocus | QStyle::State_Selected);
        const QRect indicator = view->style()->subElementRect(
            QStyle::SE_ItemViewItemCheckIndicator, &option, view.get());
        QCOMPARE(indicator.size(), QSize(14, 14));
        const qreal dpr = view->devicePixelRatioF();
        QImage image(QSize(400, 40) * dpr, QImage::Format_ARGB32_Premultiplied);
        image.setDevicePixelRatio(dpr);
        image.fill(Qt::white);
        QPainter painter(&image);
        view->itemDelegate()->paint(&painter, option, index);
        painter.end();
        const QString asset = ":/Resources/icon/item-check-"
            + QStringList{"off", "on", "mixed"}[sample % 3]
            + (!enabled ? "-disabled" : hovered && sample % 3 == 0 ? "-hover" : "") + ".svg";
        const QRect glyph(indicator.topLeft(), QSize(14, 14));
        const QRect pixels(QPoint(qRound(glyph.x() * dpr), qRound(glyph.y() * dpr)), glyph.size() * dpr);
        QImage expected(image.size(), QImage::Format_ARGB32_Premultiplied);
        expected.setDevicePixelRatio(dpr);
        expected.fill(image.pixelColor(pixels.topLeft()));
        QPainter expectedPainter(&expected);
        expectedPainter.drawPixmap(glyph.topLeft(), QIcon(asset).pixmap(glyph.size(), dpr));
        expectedPainter.end();
        QCOMPARE(image.copy(pixels), expected.copy(pixels));
    }
    void itemCheckUsesLeadingEdgeAndMatchingHitRect()
    {
        QFETCH(bool, rtl);
        QTreeWidget tree;
        tree.setRootIsDecorated(false);
        tree.setLayoutDirection(rtl ? Qt::RightToLeft : Qt::LeftToRight);
        auto* item = new QTreeWidgetItem(&tree, {QStringLiteral("Producer.cti")});
        item->setCheckState(0, Qt::Unchecked);
        tree.resize(400, 160);
        tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        struct Probe : QStyledItemDelegate { using QStyledItemDelegate::initStyleOption; } probe;
        QStyleOptionViewItem option;
        option.initFrom(&tree);
        option.widget = &tree;
        option.rect = tree.visualItemRect(item);
        probe.initStyleOption(&option, tree.indexFromItem(item));
        const QRect check = tree.style()->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &option, &tree);
        const QRect text = tree.style()->subElementRect(QStyle::SE_ItemViewItemText, &option, &tree);
        const int inset = rtl ? option.rect.right() - check.right() : check.left() - option.rect.left();
        QVERIFY2(inset >= 0 && inset <= 5, qPrintable(QString("leading inset=%1 direction=%2")
            .arg(inset).arg(tree.property("layoutDirection").toString())));
        QVERIFY(!check.intersects(text));
        const int gap = rtl ? check.left() - text.right() - 1 : text.left() - check.right() - 1;
        QVERIFY2(gap >= 0 && gap <= 10, qPrintable(QString("checkbox/text gutter=%1").arg(gap)));
        QTest::mouseClick(tree.viewport(), Qt::LeftButton, Qt::NoModifier, check.center());
        QCOMPARE(item->checkState(0), Qt::Checked);
        tree.setCurrentItem(item);
        QTest::keyClick(&tree, Qt::Key_Space);
        QCOMPARE(item->checkState(0), Qt::Unchecked);
    }
    void adjoiningSelectionsHaveNoInternalCorners_data()
    {
        QTest::addColumn<bool>("rtl");
        QTest::addColumn<bool>("reordered");
        QTest::newRow("ltr") << false << false;
        QTest::newRow("rtl") << true << false;
        QTest::newRow("moved-hidden") << false << true;
        QTest::newRow("rtl-moved-hidden") << true << true;
    }
    void adjoiningSelectionsHaveNoInternalCorners()
    {
        QFETCH(bool, rtl);
        QFETCH(bool, reordered);
        QTableWidget table(3, 3);
        table.setLayoutDirection(rtl ? Qt::RightToLeft : Qt::LeftToRight);
        table.setShowGrid(false);
        table.setSelectionMode(QAbstractItemView::ExtendedSelection);
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                table.setItem(r, c, new QTableWidgetItem);
        table.resize(430, 200);
        table.show();
        QVERIFY(QTest::qWaitForWindowExposed(&table));
        if (reordered)
        {
            table.horizontalHeader()->moveSection(0, 2);
            table.hideColumn(1);
        }
        table.selectAll();
        table.clearFocus();
        QTest::mouseMove(table.viewport(), QPoint(400, 170));
        const QImage image = table.viewport()->grab().toImage();
        const qreal dpr = image.devicePixelRatio();
        const auto pixel = [&](QPoint p)
        { return image.pixelColor(qRound(p.x() * dpr), qRound(p.y() * dpr)); };
        // Every touching selected edge must retain the selection fill, including near its corners.
        for (int r = 0; r < 2; ++r)
            for (int c = 0; c < 3; ++c)
            {
                if (table.isColumnHidden(c))
                    continue;
                const QRect cell = table.visualItemRect(table.item(r, c));
                const auto below = table.indexAt(QPoint(cell.center().x(), cell.bottom() + 1));
                QVERIFY(below.isValid());
                QCOMPARE(pixel(QPoint(cell.center().x(), cell.bottom())), table.palette().highlight().color());
                const auto right = table.indexAt(QPoint(cell.right() + 1, cell.center().y()));
                if (right.isValid())
                    QCOMPARE(pixel(QPoint(cell.right(), cell.center().y())),
                             table.palette().highlight().color());
            }
    }
    void originalDelegateStillEditsAndCommits()
    {
        QTableWidget table(1, 1);
        table.setItem(0, 0, new QTableWidgetItem("Before"));
        auto *source = new TrackingDelegate(&table);
        table.setItemDelegate(source);
        QSignalSpy commits(source, &QAbstractItemDelegate::commitData);
        table.resize(320, 150);
        table.show();
        QVERIFY(QTest::qWaitForWindowExposed(&table));
        table.grab();
        QVERIFY(source->paints > 0);
        QVERIFY(table.itemDelegate() != source);
        table.editItem(table.item(0, 0));
        auto *editor = table.findChild<QLineEdit *>();
        QVERIFY(editor);
        QCOMPARE(source->editors, 1);
        editor->setText("After");
        QTest::keyClick(editor, Qt::Key_Return);
        QTRY_COMPARE(table.item(0, 0)->text(), QString("After"));
        QCOMPARE(commits.count(), 1);
    }
    void tableHoverSpansOnlyTheHoveredRow_data()
    {
        QTest::addColumn<bool>("rtl");
        QTest::newRow("ltr") << false;
        QTest::newRow("rtl") << true;
    }
    void tableHoverSpansOnlyTheHoveredRow()
    {
        QFETCH(bool, rtl);
        QTableWidget table(2, 3);
        table.setLayoutDirection(rtl ? Qt::RightToLeft : Qt::LeftToRight);
        table.setShowGrid(false);
        table.setSelectionBehavior(QAbstractItemView::SelectRows);
        for (int r = 0; r < 2; ++r)
            for (int c = 0; c < 3; ++c)
                table.setItem(r, c, new QTableWidgetItem);
        table.resize(430, 180);
        table.show();
        QVERIFY(QTest::qWaitForWindowExposed(&table));
        table.clearFocus();
        const auto sample = [&](const QImage &image, int r, int c)
        {
            const QPoint p = table.visualItemRect(table.item(r, c)).center();
            return image.pixelColor(qRound(p.x() * image.devicePixelRatio()),
                                    qRound(p.y() * image.devicePixelRatio()));
        };
        movePointer(table.viewport(), QPoint(table.viewport()->width() - 8, table.viewport()->height() - 8));
        const QColor base = sample(table.viewport()->grab().toImage(), 0, 0);
        for (int r = 0; r < 2; ++r)
        {
            movePointer(table.viewport(), table.visualItemRect(table.item(r, 1)).center());
            QCoreApplication::processEvents();
            const auto image = table.viewport()->grab().toImage();
            const QColor hover = sample(image, r, 1);
            QVERIFY(hover != base);
            for (int c = 0; c < 3; ++c)
            {
                QCOMPARE(sample(image, r, c), hover);
                QCOMPARE(sample(image, 1 - r, c), base);
            }
        }
        movePointer(&table, QPoint(1, 1));
        QCoreApplication::processEvents();
        const auto cleared = table.viewport()->grab().toImage();
        for (int r = 0; r < 2; ++r)
            QCOMPARE(sample(cleared, r, 1), base);
    }
    void rowHoverClearsWhenCovered_data()
    {
        QTest::addColumn<bool>("popup");
        QTest::newRow("window") << false;
        QTest::newRow("popup") << true;
    }
    void rowHoverClearsWhenCovered()
    {
        QFETCH(bool, popup);
        QTableWidget table(1, 3);
        table.setSelectionBehavior(QAbstractItemView::SelectRows);
        table.setShowGrid(false);
        for (int c = 0; c < 3; ++c)
            table.setItem(0, c, new QTableWidgetItem);
        table.resize(430, 180);
        table.show();
        QVERIFY(QTest::qWaitForWindowExposed(&table));
        table.clearFocus();
        const QPoint sample = table.visualItemRect(table.item(0, 0)).center();
        const auto color = [&]
        {
            const auto image = table.viewport()->grab().toImage();
            return image.pixelColor(qRound(sample.x() * image.devicePixelRatio()),
                                    qRound(sample.y() * image.devicePixelRatio()));
        };
        movePointer(table.viewport(), QPoint(table.viewport()->width() - 8, table.viewport()->height() - 8));
        const QColor base = color();
        const QPoint hover = table.visualItemRect(table.item(0, 1)).center();
        movePointer(table.viewport(), hover);
        QTRY_VERIFY(table.viewport()->underMouse());
        QVERIFY(color() != base);
        const QPoint cursor = QCursor::pos();
        QWidget cover(nullptr, popup ? Qt::Popup : Qt::Window | Qt::FramelessWindowHint);
        cover.resize(100, 80);
        cover.move(cursor - QPoint(40, 30));
        cover.show();
        QVERIFY(QTest::qWaitForWindowExposed(&cover));
        movePointer(&cover, cover.mapFromGlobal(cursor));
        // Replay the window-system leave even on headless platforms without native occlusion events.
        QEvent leave(QEvent::Leave);
        QApplication::sendEvent(table.viewport(), &leave);
        QTRY_VERIFY(!table.viewport()->underMouse());
        QCOMPARE(QCursor::pos(), cursor);
        QVERIFY(table.viewport()->rect().contains(table.viewport()->mapFromGlobal(cursor)));
        QCOMPARE(color(), base);
        cover.hide();
        movePointer(table.viewport(), QPoint(table.viewport()->width() - 8, table.viewport()->height() - 8));
        movePointer(table.viewport(), hover);
        QTRY_VERIFY(table.viewport()->underMouse());
        QVERIFY(color() != base);
    }
    void headerCapJoinsHeaderAndScrollbar_data()
    {
        QTest::addColumn<bool>("tree");
        QTest::newRow("tree") << true;
        QTest::newRow("table") << false;
    }
    void headerCapJoinsHeaderAndScrollbar()
    {
        QFETCH(bool, tree);
        std::unique_ptr<QAbstractItemView> view(tree
            ? static_cast<QAbstractItemView *>(new QTreeView)
            : static_cast<QAbstractItemView *>(new QTableView));
        QHeaderView *header = nullptr;
        if (auto *treeView = qobject_cast<QTreeView *>(view.get()))
            header = treeView->header();
        else if (auto *tableView = qobject_cast<QTableView *>(view.get()))
            header = tableView->horizontalHeader();
        QVERIFY(header);
        QStandardItemModel model(80, 2);
        model.setHeaderData(0, Qt::Horizontal, QStringLiteral("Feature"));
        model.setHeaderData(1, Qt::Horizontal, QStringLiteral("Value"));
        for (int row = 0; row < model.rowCount(); ++row) {
            model.setData(model.index(row, 0), QStringLiteral("Feature %1").arg(row));
            model.setData(model.index(row, 1), QStringLiteral("Value %1").arg(row));
        }
        view->setModel(&model);
        header->setVisible(true);
        view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        view->resize(360, 180);
        view->show();
        QVERIFY(QTest::qWaitForWindowExposed(view.get()));
        Resources::applyItemViewTheme(view.get());
        Resources::applyItemViewTheme(view.get());
        QCoreApplication::processEvents();

        auto *scrollBar = view->verticalScrollBar();
        auto *container = scrollBar->parentWidget();
        QVERIFY(container);
        const auto caps = view->findChildren<QWidget *>(QStringLiteral("ItemViewHeaderCap"));
        QCOMPARE(caps.size(), 1);
        auto *cap = caps.first();
        QTRY_VERIFY(scrollBar->isVisible());
        QTRY_VERIFY(cap->isVisible());
        QTRY_COMPARE(cap->height(), header->height());
        QCOMPARE(cap->width(), scrollBar->width());
        const QPoint headerOrigin = header->mapTo(view.get(), QPoint());
        const QPoint capOrigin = cap->mapTo(view.get(), QPoint());
        QCOMPARE(capOrigin.y(), headerOrigin.y());
        QCOMPARE(capOrigin.x(), headerOrigin.x() + header->width());
        QVERIFY(scrollBar->mapTo(view.get(), QPoint()).y() >= headerOrigin.y() + header->height());
        QVERIFY(header->property("headerScrollCap").toBool());

        const QImage image = view->grab().toImage();
        const qreal dpr = image.devicePixelRatio();
        const auto pixel = [&](QPoint point) {
            return image.pixelColor(qRound(point.x() * dpr), qRound(point.y() * dpr));
        };
        const QColor border = Resources::themePalette().value(QStringLiteral("border"));
        const auto isBorder = [&](QColor color) {
            return qAbs(color.red() - border.red()) <= 8 &&
                   qAbs(color.green() - border.green()) <= 8 &&
                   qAbs(color.blue() - border.blue()) <= 8;
        };
        const int headerSeamX = headerOrigin.x() + header->width() - 1;
        const int capSeamX = capOrigin.x() + 1;
        const int topY = headerOrigin.y();
        const int bottomY = headerOrigin.y() + header->height() - 1;
        for (const QPoint &point : {QPoint(headerSeamX, topY), QPoint(capSeamX, topY),
                                    QPoint(capSeamX + 1, topY), QPoint(headerSeamX, bottomY),
                                    QPoint(capSeamX, bottomY), QPoint(capSeamX + 1, bottomY),
                                    QPoint(capOrigin.x() + cap->width() - 1, capOrigin.y() + cap->height() / 2)}) {
            const QColor color = pixel(point);
            QVERIFY2(isBorder(color), qPrintable(QString("Header cap border missing at %1,%2: %3")
                .arg(point.x()).arg(point.y()).arg(color.name())));
        }
        QCOMPARE(pixel(QPoint(headerSeamX, topY)), pixel(QPoint(capSeamX, topY)));

        const int originalHeight = header->height();
        header->setFixedHeight(originalHeight + 7);
        QTRY_COMPARE(cap->height(), header->height());
        QCOMPARE(cap->mapTo(view.get(), QPoint()).y(), header->mapTo(view.get(), QPoint()).y());

        model.setRowCount(2);
        QTRY_VERIFY(!scrollBar->isVisible());
        QTRY_VERIFY(!cap->isVisible());
        QCOMPARE(cap->height(), 0);
        QVERIFY(!header->property("headerScrollCap").toBool());

        model.setRowCount(80);
        QTRY_VERIFY(scrollBar->isVisible());
        QTRY_VERIFY(cap->isVisible());
        QVERIFY(header->property("headerScrollCap").toBool());
        header->hide();
        QTRY_VERIFY(!cap->isVisible());
        QCOMPARE(cap->height(), 0);
        QVERIFY(!header->property("headerScrollCap").toBool());
        header->show();
        QTRY_VERIFY(cap->isVisible());
        QVERIFY(header->property("headerScrollCap").toBool());
        Resources::applyItemViewTheme(view.get());
        Resources::applyItemViewTheme(view.get());
        QCOMPARE(view->findChildren<QWidget *>(QStringLiteral("ItemViewHeaderCap")).size(), 1);
    }
    void replacedHeaderRebindsWithoutDanglingObservers()
    {
        QTreeView view;
        QStandardItemModel model(40, 1);
        view.setModel(&model);
        view.resize(320, 160);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        Resources::applyItemViewTheme(&view);
        auto *cap = view.findChild<QWidget *>(QStringLiteral("ItemViewHeaderCap"));
        QVERIFY(cap);
        QPointer<QHeaderView> previous(view.header());
        auto *replacement = new QHeaderView(Qt::Horizontal, &view);
        replacement->setModel(&model);
        replacement->setVisible(true);
        view.setHeader(replacement);
        QCoreApplication::processEvents();
        QVERIFY(!previous);
        QTRY_VERIFY(!cap->isVisible());
        QCOMPARE(cap->height(), 0);
        Resources::applyItemViewTheme(&view);
        QTRY_VERIFY(cap->isVisible());
        QCOMPARE(cap->height(), replacement->height());
        QVERIFY(replacement->property("headerScrollCap").toBool());
        QCOMPARE(view.findChildren<QWidget *>(QStringLiteral("ItemViewHeaderCap")).size(), 1);
    }
    void themePreservesMouseTracking_data()
    {
        QTest::addColumn<int>("kind");
        QTest::addColumn<bool>("tracking");
        for (int kind = 0; kind < 3; ++kind)
            for (bool tracking : {false, true})
                QTest::newRow(qPrintable(QString("%1-%2").arg(kind).arg(tracking))) << kind << tracking;
    }
    void themePreservesMouseTracking()
    {
        QFETCH(int, kind);
        QFETCH(bool, tracking);
        std::unique_ptr<QAbstractItemView> view;
        if (kind == 0)
            view = std::make_unique<QTableView>();
        else if (kind == 1)
            view = std::make_unique<QTreeView>();
        else
            view = std::make_unique<QListView>();
        QStandardItemModel model(2, 2);
        model.setData(model.index(0, 0), "Status", Qt::StatusTipRole);
        view->setModel(&model);
        view->setMouseTracking(tracking);
        QSignalSpy entered(view.get(), &QAbstractItemView::entered);
        view->resize(320, 180);
        view->show();
        QVERIFY(QTest::qWaitForWindowExposed(view.get()));
        // Isolate delegate installation from QSS polish, which has its own native tracking policy.
        auto *source = new QStyledItemDelegate(view.get());
        view->setItemDelegate(source);
        view->setMouseTracking(tracking);
        view->viewport()->setMouseTracking(tracking);
        Resources::applyItemViewTheme(view.get());
        QVERIFY(view->itemDelegate() != source);
        QCOMPARE(view->hasMouseTracking(), tracking);
        QCOMPARE(view->viewport()->hasMouseTracking(), tracking);
        movePointer(view->viewport(), QPoint(view->viewport()->width() - 8, view->viewport()->height() - 8));
        entered.clear();
        movePointer(view->viewport(), view->visualRect(model.index(0, 0)).center());
        QCoreApplication::processEvents();
        if (!tracking)
            QCOMPARE(entered.count(), 0);
    }
    void nestedFavoriteDelegateCommitsOnce_data()
    {
        QTest::addColumn<int>("key");
        QTest::newRow("enter") << int(Qt::Key_Return);
        QTest::newRow("tab") << int(Qt::Key_Tab);
        QTest::newRow("focus-out") << 0;
    }
    void nestedFavoriteDelegateCommitsOnce()
    {
        QFETCH(int, key);
        SearchableTreeWidget tree;
        tree.setHeaderLabels({"Name", "Value"});
        auto *item = new QTreeWidgetItem(&tree, {"Before", "42"});
        item->setFlags(item->flags() | Qt::ItemIsEditable);
        tree.resize(420, 220);
        tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        auto *active = tree.itemDelegateForColumn(0);
        QVERIFY(active);
        QSignalSpy commits(active, &QAbstractItemDelegate::commitData);
        QSignalSpy closes(active, &QAbstractItemDelegate::closeEditor);
        tree.setCurrentItem(item, 0);
        tree.editItem(item, 0);
        auto *editor = tree.viewport()->findChild<QLineEdit *>();
        QVERIFY(editor);
        editor->setText("After");
        if (key)
            QTest::keyClick(editor, Qt::Key(key));
        else
            tree.setFocus();
        QTRY_COMPARE(item->text(0), QString("After"));
        QCoreApplication::processEvents();
        QCOMPARE(commits.count(), 1);
        QCOMPARE(closes.count(), 1);
    }
    void featureFavoritesAndEmbeddedEditorsSurvive()
    {
        SearchableTreeWidget tree;
        tree.setProperty("treeRole", QStringLiteral("DeviceFeatureTree"));
        tree.setHeaderLabels({"Feature", "Value"});
        auto *item = new QTreeWidgetItem(&tree, {"Gain", ""});
        tree.registerItem(item, QStringLiteral("gain"));
        auto *editor = new QLineEdit("2.0");
        tree.setItemWidget(item, 1, editor);
        tree.resize(420, 200);
        tree.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tree));
        editor->setFocus();
        editor->selectAll();
        const QRect rect = tree.visualItemRect(item);
        const int extent = tree.style()->pixelMetric(QStyle::PM_SmallIconSize);
        const QPoint star(tree.header()->sectionViewportPosition(0) + tree.header()->sectionSize(0) -
                              extent / 2 - 3,
                          rect.center().y());
        QTest::mouseMove(tree.viewport(), star);
        QTest::mouseClick(tree.viewport(), Qt::LeftButton, Qt::NoModifier, star);
        QVERIFY(tree.isFavorite(item));
        QCOMPARE(editor->text(), QString("2.0"));
        QTest::mouseClick(tree.viewport(), Qt::LeftButton, Qt::NoModifier, star);
        QVERIFY(!tree.isFavorite(item));
    }
    void popupsWrapDelegatesWithoutChangingSizeHints()
    {
        QComboBox combo;
        combo.addItems({"One", "Two"});
        auto *original = combo.view()->itemDelegate();
        combo.show();
        combo.showPopup();
        QCoreApplication::processEvents();
        QVERIFY(combo.view()->itemDelegate() != original);
        QStyleOptionViewItem option;
        option.initFrom(combo.view());
        const QModelIndex index = combo.model()->index(0, 0);
        QCOMPARE(combo.view()->itemDelegate()->sizeHint(option, index),
                 original->sizeHint(option, index));
        combo.hidePopup();
    }
    void enabledAndDisabledSwitchesHaveIdenticalGeometry()
    {
        QWidget host;
        auto *layout = new QVBoxLayout(&host);
        QCheckBox active("Enable"), inactive("Enable");
        inactive.setEnabled(false);
        layout->addWidget(&active);
        layout->addWidget(&inactive);
        host.show();
        host.setFocusPolicy(Qt::StrongFocus);
        host.setFocus();
        for (auto state : {Qt::Unchecked, Qt::Checked, Qt::PartiallyChecked})
        {
            active.setCheckState(state);
            inactive.setCheckState(state);
            QStyleOptionButton a, b;
            a.initFrom(&active);
            b.initFrom(&inactive);
            a.rect = active.rect();
            b.rect = inactive.rect();
            QCOMPARE(active.style()->subElementRect(QStyle::SE_CheckBoxIndicator, &a, &active),
                     inactive.style()->subElementRect(QStyle::SE_CheckBoxIndicator, &b, &inactive));
            for (QCheckBox* control : {&active, &inactive}) {
                QStyleOptionButton option;
                option.initFrom(control); option.rect = control->rect();
                const QRect indicator = control->style()->subElementRect(QStyle::SE_CheckBoxIndicator, &option, control);
                const QImage image = control->grab().toImage();
                const qreal dpr = image.devicePixelRatio();
                const QRect content(qRound((indicator.left() + 2) * dpr), qRound((indicator.top() + 2) * dpr),
                                    qRound((indicator.width() - 4) * dpr), qRound((indicator.height() - 4) * dpr));
                QRect visible;
                for (int y = content.top(); y <= content.bottom(); ++y)
                    for (int x = content.left(); x <= content.right(); ++x)
                        if (qGray(image.pixelColor(x, y).rgb()) < 248) visible |= QRect(x, y, 1, 1);
                QVERIFY2(visible.width() >= qFloor(32 * dpr) && visible.height() >= qFloor(18 * dpr),
                         "Switch artwork shrank inside its indicator slot.");
            }
        }
        // Stack widgets must not be destroyed by their temporary layout parent.
        active.setParent(nullptr);
        inactive.setParent(nullptr);
    }
    void defaultSwitchRetainsKeyboardFocusAndActivation()
    {
        QWidget host;
        auto* layout = new QVBoxLayout(&host);
        auto* first = new QLineEdit;
        auto* toggle = new QCheckBox("Enable");
        layout->addWidget(first);
        layout->addWidget(toggle);
        host.show();
        host.activateWindow();
        first->setFocus();
        QApplication::processEvents();
        const QImage idle = toggle->grab().toImage();
        QTest::keyClick(first, Qt::Key_Tab);
        QApplication::processEvents();
        QVERIFY(toggle->hasFocus());
        const QImage focused = toggle->grab().toImage();
        QVERIFY2(focused != idle, "Keyboard focus must remain visible on the default switch.");
        const QColor border = Resources::themePalette().value("focusBorder");
        int focusPixels = 0;
        for (int y = 0; y < focused.height(); ++y)
            for (int x = 0; x < focused.width(); ++x)
                focusPixels += focused.pixelColor(x, y) == border;
        QVERIFY2(focusPixels > 0, "The focus border must not be hidden by the switch artwork.");
        QSignalSpy changed(toggle, &QCheckBox::checkStateChanged);
        QTest::keyClick(toggle, Qt::Key_Space);
        QCOMPARE(toggle->checkState(), Qt::Checked);
        QCOMPARE(changed.count(), 1);
    }
    void completedProgressTextRetainsContrast()
    {
        QProgressBar bar;
        bar.resize(240, 24);
        bar.show();
        QVERIFY(QTest::qWaitForWindowExposed(&bar));
        const auto captionInk = [&](bool filled)
        {
            const QImage image = bar.grab().toImage();
            const qreal dpr = image.devicePixelRatio();
            int count = 0;
            for (int y = qRound(5 * dpr); y < qRound(19 * dpr); ++y)
                for (int x = qRound(85 * dpr); x < qRound(155 * dpr); ++x)
                {
                    const QColor c = image.pixelColor(x, y);
                    // Accept antialiased glyph coverage on both native and headless font rasterizers.
                    if (filled ? c.red() > 150 && c.green() > 180 && c.blue() > 210
                               : c.red() < 150 && c.green() < 150 && c.blue() < 150)
                        ++count;
                }
            return count;
        };
        bar.setValue(0);
        QVERIFY(captionInk(false) > 5);
        bar.setValue(100);
        QVERIFY(captionInk(true) > 5);
    }

    void compactRowsPreserveExplicitConsumerDensity()
    {
        QTableWidget standard(2, 1), custom(2, 1);
        custom.verticalHeader()->setDefaultSectionSize(42);
        standard.show();
        custom.show();
        QCoreApplication::processEvents();
        QCOMPARE(custom.verticalHeader()->defaultSectionSize(), 42);
        QVERIFY(standard.verticalHeader()->defaultSectionSize() >= 30);
    }

    void analysisStatisticsTableUsesMenuInkWithoutFills()
    {
        const auto colors = Resources::themePalette();
        const QColor surface = colors.value(QStringLiteral("surface"));
        const QColor accent = colors.value(QStringLiteral("selectionAccent"));
        const auto countAccent = [&](const QImage& image, const QRect& cell) {
            const qreal dpr = image.devicePixelRatio();
            int count = 0;
            for (int y = qRound(cell.top() * dpr); y < qRound(cell.bottom() * dpr); ++y)
                for (int x = qRound(cell.left() * dpr); x < qRound(cell.right() * dpr); ++x)
                    if (image.pixelColor(x, y) == accent) ++count;
            return count;
        };
        const auto samplePixel = [](const QImage& image, const QPoint& p) {
            const qreal dpr = image.devicePixelRatio();
            return image.pixelColor(qRound(p.x() * dpr), qRound(p.y() * dpr));
        };

        for (const bool hasLiveColumn : {true, false}) {
            const int columns = hasLiveColumn ? 4 : 3;
            QTableWidget table(3, columns);
            table.setObjectName(QStringLiteral("AnalysisStatisticsTable"));
            table.setProperty("interactionMode", QStringLiteral("row"));
            table.setMouseTracking(true);
            table.viewport()->setMouseTracking(true);
            table.setShowGrid(false);
            table.setEditTriggers(QAbstractItemView::NoEditTriggers);
            table.setSelectionBehavior(QAbstractItemView::SelectRows);
            table.setSelectionMode(QAbstractItemView::SingleSelection);
            for (int row = 0; row < 3; ++row) {
                if (hasLiveColumn) {
                    auto* cell = new QWidget(&table);
                    auto* cellLayout = new QHBoxLayout(cell);
                    cellLayout->setContentsMargins(0, 0, 0, 0);
                    auto* toggle = new QCheckBox(cell);
                    toggle->setObjectName(QStringLiteral("AnalysisStatisticsLiveToggle"));
                    toggle->ensurePolished();
                    cellLayout->addStretch(1);
                    cellLayout->addWidget(toggle, 0, Qt::AlignCenter);
                    cellLayout->addStretch(1);
                    table.setCellWidget(row, 0, cell);
                }
                const int offset = hasLiveColumn ? 1 : 0;
                table.setItem(row, offset + 0, new QTableWidgetItem(QStringLiteral("Cam / R%1").arg(row + 1)));
                table.setItem(row, offset + 1, new QTableWidgetItem(QStringLiteral("Gray value")));
                table.setItem(row, offset + 2, new QTableWidgetItem(QStringLiteral("123.45")));
            }
            for (int c = 0; c < columns; ++c)
                table.setColumnWidth(c, 130);
            table.resize(560, 200);
            table.show();
            QVERIFY(QTest::qWaitForWindowExposed(&table));
            QVERIFY(table.property("menuItemInk").toBool());

            const int firstTextCol = hasLiveColumn ? 1 : 0;
            table.setCurrentCell(0, firstTextCol);
            table.selectRow(0);
            movePointer(table.viewport(), table.visualRect(table.model()->index(1, firstTextCol)).center());
            QImage image = table.viewport()->grab().toImage();
            for (int row : {0, 1, 2}) {
                const QRect tail = table.visualRect(table.model()->index(row, columns - 1));
                QCOMPARE(samplePixel(image, QPoint(tail.right() - 4, tail.center().y())), surface);
            }
            for (int c = firstTextCol; c < columns; ++c) {
                QVERIFY2(countAccent(image, table.visualRect(table.model()->index(0, c))) > 5,
                         qPrintable(QStringLiteral("Selected cell (%1,%2) must use accent ink")
                                        .arg(hasLiveColumn).arg(c)));
                QCOMPARE(countAccent(image, table.visualRect(table.model()->index(1, c))), 0);
                QCOMPARE(countAccent(image, table.visualRect(table.model()->index(2, c))), 0);
            }

            // Hovering the selected row retains blue accent ink without fill.
            movePointer(table.viewport(), table.visualRect(table.model()->index(0, firstTextCol)).center());
            image = table.viewport()->grab().toImage();
            for (int c = firstTextCol; c < columns; ++c)
                QVERIFY(countAccent(image, table.visualRect(table.model()->index(0, c))) > 5);

            if (hasLiveColumn) {
                QWidget* liveCell = table.cellWidget(1, 0);
                QVERIFY(liveCell);
                movePointer(liveCell, liveCell->rect().center());
                image = table.viewport()->grab().toImage();
                const QRect tail = table.visualRect(table.model()->index(1, columns - 1));
                QCOMPARE(samplePixel(image, QPoint(tail.right() - 4, tail.center().y())), surface);
                QCOMPARE(countAccent(image, table.visualRect(table.model()->index(1, 1))), 0);
            }
        }

        // Verify exact painter font weights via a scoped QProxyStyle (destroyed before QSS restore).
        const QString sheet = qApp->styleSheet();
        qApp->setStyleSheet({});
        const auto restoreSheet = qScopeGuard([&] { qApp->setStyleSheet(sheet); });
        {
            QTableWidget table(3, 4);
            table.setObjectName(QStringLiteral("AnalysisStatisticsTable"));
            table.setProperty("interactionMode", QStringLiteral("row"));
            table.setMouseTracking(true);
            table.viewport()->setMouseTracking(true);
            table.setShowGrid(false);
            table.setSelectionBehavior(QAbstractItemView::SelectRows);
            table.setSelectionMode(QAbstractItemView::SingleSelection);
            struct TextStyle : QProxyStyle {
                mutable QHash<QString, int> weights;
                void drawItemText(QPainter* painter, const QRect& rect, int flags, const QPalette& palette,
                                  bool enabled, const QString& text, QPalette::ColorRole role) const override {
                    weights.insert(text, painter->font().weight());
                    QProxyStyle::drawItemText(painter, rect, flags, palette, enabled, text, role);
                }
            };
            auto* style = new TextStyle;
            style->setParent(&table);
            table.setStyle(style);
            for (int row = 0; row < 3; ++row) {
                auto* cell = new QWidget(&table);
                auto* cellLayout = new QHBoxLayout(cell);
                cellLayout->setContentsMargins(0, 0, 0, 0);
                auto* toggle = new QCheckBox(cell);
                toggle->setObjectName(QStringLiteral("AnalysisStatisticsLiveToggle"));
                cellLayout->addWidget(toggle);
                table.setCellWidget(row, 0, cell);
                table.setItem(row, 1, new QTableWidgetItem(QStringLiteral("Target%1").arg(row)));
                table.setItem(row, 2, new QTableWidgetItem(QStringLiteral("Field%1").arg(row)));
                table.setItem(row, 3, new QTableWidgetItem(QStringLiteral("Value%1").arg(row)));
            }
            for (int c = 0; c < 4; ++c)
                table.setColumnWidth(c, 130);
            table.resize(560, 200);
            table.show();
            QVERIFY(QTest::qWaitForWindowExposed(&table));
            QVERIFY(table.property("menuItemInk").toBool());
            table.setCurrentCell(0, 1);
            table.selectRow(0);
            movePointer(table.viewport(), table.visualRect(table.model()->index(1, 2)).center());
            QVERIFY(!table.viewport()->grab().isNull());
            for (const QString& prefix : {QStringLiteral("Target"), QStringLiteral("Field"), QStringLiteral("Value")}) {
                QVERIFY(style->weights.value(prefix + QStringLiteral("0")) > QFont::Normal);
                QVERIFY(style->weights.value(prefix + QStringLiteral("1")) > QFont::Normal);
                QCOMPARE(style->weights.value(prefix + QStringLiteral("2")), QFont::Normal);
            }
        }
    }

    void analysisStatisticsTableSizeHintPreventsMenuInkElision()
    {
        QTableWidget table(1, 7);
        table.setObjectName(QStringLiteral("AnalysisStatisticsTable"));
        table.setProperty("interactionMode", QStringLiteral("row"));
        table.setShowGrid(false);
        table.setEditTriggers(QAbstractItemView::NoEditTriggers);
        table.setSelectionBehavior(QAbstractItemView::SelectRows);
        table.setSelectionMode(QAbstractItemView::SingleSelection);
        table.setWordWrap(false);
        table.setTextElideMode(Qt::ElideRight);

        auto* cell = new QWidget(&table);
        auto* cellLayout = new QHBoxLayout(cell);
        cellLayout->setContentsMargins(0, 0, 0, 0);
        auto* toggle = new QCheckBox(cell);
        toggle->setObjectName(QStringLiteral("AnalysisStatisticsLiveToggle"));
        cellLayout->addWidget(toggle);
        table.setCellWidget(0, 0, cell);

        const QStringList samples = {
            QStringLiteral("12582912 / 12582912"),
            QStringLiteral("198.03571"),
            QStringLiteral("12345.678"),
            QStringLiteral("-0.12345678"),
            QStringLiteral("0.50000012"),
            QStringLiteral("2026-12-02 15:49:51.123")
        };
        for (int i = 0; i < samples.size(); ++i) {
            auto* item = new QTableWidgetItem(samples.at(i));
            item->setTextAlignment(
                (i < 5 ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
            table.setItem(0, i + 1, item);
        }

        table.resize(960, 160);
        table.show();
        QVERIFY(QTest::qWaitForWindowExposed(&table));
        QVERIFY(table.property("menuItemInk").toBool());

        table.setCurrentCell(0, 1);
        table.selectRow(0);
        QApplication::processEvents();

        const int emphasisWeight = QFont::DemiBold;
        for (int col = 1; col < table.columnCount(); ++col) {
            const int hintWidth = table.sizeHintForIndex(table.model()->index(0, col)).width();
            QVERIFY(hintWidth > 0);
            table.setColumnWidth(col, hintWidth);

            QStyleOptionViewItem opt;
            opt.initFrom(&table);
            opt.features |= QStyleOptionViewItem::HasDisplay;
            opt.rect = QRect(0, 0, table.columnWidth(col), table.rowHeight(0));
            opt.text = table.item(0, col)->text();
            opt.displayAlignment = Qt::Alignment(table.item(0, col)->textAlignment());
            opt.font = table.font();
            opt.font.setWeight(QFont::Weight(emphasisWeight));
            opt.fontMetrics = QFontMetrics(opt.font);
            QRect textRect = table.style()->subElementRect(
                QStyle::SE_ItemViewItemText, &opt, &table);
            if (textRect.isEmpty()) {
                textRect = opt.rect.adjusted(6, 0, -6, 0);
            }
            textRect.adjust(3, 0, -3, 0);
            const QString elided = QFontMetrics(opt.font).elidedText(
                opt.text, Qt::ElideRight, textRect.width());
            QVERIFY2(elided == opt.text,
                     qPrintable(QStringLiteral("col=%1 hint=%2 colW=%3 textRectW=%4 text='%5' elided='%6' optFont='%7' tableFont='%8' delegate='%9'")
                                    .arg(col)
                                    .arg(hintWidth)
                                    .arg(table.columnWidth(col))
                                    .arg(textRect.width())
                                    .arg(opt.text, elided, opt.font.toString(), table.font().toString(),
                                         QString::fromLatin1(table.itemDelegate() ? table.itemDelegate()->metaObject()->className() : "null"))));
        }

        // Paint the sized selected row under a scoped QProxyStyle to verify drawn text has no ellipsis.
        const QString sheet = qApp->styleSheet();
        qApp->setStyleSheet({});
        const auto restoreSheet = qScopeGuard([&] { qApp->setStyleSheet(sheet); });
        {
            QTableWidget painted(1, 7);
            painted.setObjectName(QStringLiteral("AnalysisStatisticsTable"));
            painted.setProperty("interactionMode", QStringLiteral("row"));
            painted.setShowGrid(false);
            painted.setSelectionBehavior(QAbstractItemView::SelectRows);
            painted.setSelectionMode(QAbstractItemView::SingleSelection);
            painted.setTextElideMode(Qt::ElideRight);
            struct TextCaptureStyle : QProxyStyle {
                mutable QStringList drawn;
                void drawItemText(QPainter* painter, const QRect& rect, int flags, const QPalette& palette,
                                  bool enabled, const QString& text, QPalette::ColorRole role) const override {
                    drawn.append(text);
                    QProxyStyle::drawItemText(painter, rect, flags, palette, enabled, text, role);
                }
            };
            auto* style = new TextCaptureStyle;
            style->setParent(&painted);
            painted.setStyle(style);
            auto* liveCell = new QWidget(&painted);
            auto* liveLayout = new QHBoxLayout(liveCell);
            liveLayout->setContentsMargins(0, 0, 0, 0);
            auto* liveToggle = new QCheckBox(liveCell);
            liveToggle->setObjectName(QStringLiteral("AnalysisStatisticsLiveToggle"));
            liveLayout->addWidget(liveToggle);
            painted.setCellWidget(0, 0, liveCell);
            for (int i = 0; i < samples.size(); ++i) {
                painted.setItem(0, i + 1, new QTableWidgetItem(samples.at(i)));
            }
            painted.resize(960, 160);
            painted.show();
            QVERIFY(QTest::qWaitForWindowExposed(&painted));
            for (int col = 1; col < painted.columnCount(); ++col) {
                painted.setColumnWidth(col, painted.sizeHintForIndex(painted.model()->index(0, col)).width());
            }
            painted.setCurrentCell(0, 1);
            painted.selectRow(0);
            QVERIFY(!painted.viewport()->grab().isNull());
            for (const QString& expected : samples) {
                QVERIFY2(style->drawn.contains(expected), qPrintable(expected));
            }
        }
    }
};
QTEST_MAIN(ResourcesItemViewTests)
#include "ResourcesItemViewTests.moc"
