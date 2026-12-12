# Resources

Resources is a standalone Qt 6 resource, theme, and reusable window-chrome library. It registers compiled assets and installs one ordered QSS theme into a consumer-owned `QApplication`.

## Capabilities

- Compile icons, images, and ordered `theme/qss/*.qss` fragments into a Qt resource collection.
- Install the resource collection and stylesheet through `Resources::installResources()`.
- Persist the complete theme, including font roles, with `savePaletteFile()` and `loadPaletteFile()`. Consumers choose the path and loading time. JSON contains one `colors` object with every supported `#RRGGBB` value. Loading a missing, malformed, incomplete or unknown-role file restores the complete built-in palette.
- Provide reusable main-window, MDI, dock, dialog, file-dialog, message-box, splash, loading, and progress chrome. Every parented `ThemedDialog`, including `ThemedMessageBox` and `ThemedFileDialog`, presents through `QDialog::open()` with native window modality (a sheet on macOS), and its `exec()` waits for completion without switching to application modality, so synchronous results such as selected paths, save filters and Yes/No answers are preserved. Dialogs without a shown parent window keep `QDialog::exec()`.
- `ThemedFileDialog` opens in Qt's last visited folder when the caller passes no directory. Its `Look in` combo is an editable path field that opens a typed folder on Return and suggests matching folders while an absolute path is typed; Tab completes a typed absolute, relative or `~` path (a bare `~` to the home folder), waits for a folder that is still being listed, and moves focus when no folder matches. On macOS, its detail header draws the platform's sort indicator at the start of the sorted column, before the title, instead of at the column's centre.
- Provide a Qt-only searchable tree base with stable-key favorites, editor-preserving filtering, shortcuts, and scrollbar-independent overlay geometry.
- Expose an opt-in cached MDI shadow implementation with a focused offscreen test target.
- Let one MDI shell replace its Minimize-slot action through `ThemedMdiContainer::setMinimizeActionOverride(label)` (`clearMinimizeActionOverride()` restores it): the existing button keeps its position, minimize icon, and hover swap, emits `minimizeOverrideTriggered()` instead of minimizing, and takes the label as its tooltip and accessible name. All MDI title buttons (`TitleMinButton`, `TitleMaxButton`, `TitleCloseButton`) expose tooltips and accessible names for their current action (`Minimize`/`Maximize`/`Restore`/`Close`, or the override label). `GraphicsSourceTabDetachButton` and `GraphicsSourceTabCloseButton` `QToolButton`s share the title buttons' 20x20 transparent chrome in `40_chrome.qss`; those tab buttons also carry the `glyphStateTint=false` opt-out so hover keeps the supplied monochrome title-bar ink. `ThemedMdiContainer::setTitleBreadcrumb(prefix, tabTitle)` opts one shell into the two-tone breadcrumb title (dimmed `secondaryText` prefix eliding middle-first, tab title last) used by detached shells; ordinary shells keep their plain title.

The module owns presentation only. It must not own device, session, acquisition, or renderer behavior, and its controls must remain functionally usable when a consumer does not install the theme.

## Requirements

- CMake 3.21 or newer and a C++17 compiler.
- Qt 6.4 or newer with Core and Widgets.
- Qt Test when a Resources test option is enabled.

## Integration

```cmake
add_subdirectory(path/to/Resources Resources-build)
target_link_libraries(consumer PRIVATE Resources::Resources)
```

Install the resources once from the application entry point:

```cpp
#include "Resources.h"
#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    Resources::installResources(app);
    return app.exec();
}
```

Use virtual paths such as `:/Resources/icon/...`; never depend on a source-tree path at runtime.

## App icons

`AppIcons/generateIcon.py <IMAGEPATH>` updates PNG and Windows ICO with Pillow. On macOS it also builds the native app icon with Pillow and Xcode's `actool`; `python3 AppIcons/generateIcon.py --macos-only` regenerates only the macOS assets from the existing PNG without changing PNG/ICO bytes. Other platforms leave native macOS outputs untouched; regenerate them on macOS before publishing an artwork change. Generation failures stop the command instead of substituting a different ICNS encoding.

`AppIcon.icon` preserves the supplied artwork without extra foreground glass or shadow effects. The generator composites only the macOS artwork onto opaque white before native compilation: fully opaque source pixels are unchanged, while pre-rounded transparent corners cannot expose the system dark base as a jagged inner contour. The original PNG and Windows ICO are not changed by macOS-only generation. Apple owns the tile mask, per-size geometry and outer shadow. Consumers must package **both** `AppIcon.icns` and `Assets.car` into `Contents/Resources` and set `CFBundleIconName` to `AppIcon` in their bundle Info.plist. The ICNS and catalog are one compiled asset set; do not add manual padding or install one without the other. This module owns the assets and does not install consumer app bundles.

On a logged-in Mac, run `xcrun swift AppIcons/verifyIcon.swift /path/to/Consumer.app` to compare the consumer icon's native body and shadow bounds with System Settings at 16, 32, 64 and 128 points at both 1× and Retina 2×. It also checks the whole white tile contour for dark discontinuities. This checks native rendering rather than only the source canvas. Check the real Dock, Finder and updater window as well; a Qt artwork preview cannot establish those results.

## Searchable tree widgets

Link `Resources::Widgets` and include `Widgets/SearchableTreeWidget.h` to use
`SearchableTreeWidget`, a `QTreeWidget` subclass that needs only Qt Widgets.
This target does not link theme assets or install the Resources theme.
`Resources::Resources` also exposes it transitively for themed applications.

```cmake
add_subdirectory(path/to/Resources Resources-build)
target_link_libraries(consumer PRIVATE Resources::Widgets)
```

```cpp
SearchableTreeWidget tree(nullptr, settingsFile, QStringLiteral("Browser/Favorites"));
auto* category = new QTreeWidgetItem(&tree, {QStringLiteral("Acquisition")});
auto* row = new QTreeWidgetItem(category, {QStringLiteral("Exposure"), QStringLiteral("42")});
tree.registerItem(row, QStringLiteral("sensor/exposure"), QStringLiteral("ExposureTime"));
```

Existing `QTreeWidget` instances can use the same implementation without changing
their concrete type or consumer module. Include `Widgets/SearchableTreeController.h`
and attach a tree-owned controller once:

```cpp
SearchableTreeController::Options options;
options.settingsFile = settingsFile;
options.favoritesKey = QStringLiteral("Browser/Favorites");
options.favoriteKey = [](const QTreeWidgetItem* item) {
    return item->childCount() == 0 ? item->data(0, Qt::UserRole).toString() : QString();
};
options.searchText = [](const QTreeWidgetItem* item) {
    return item->text(0) + QChar(' ') + item->data(0, Qt::UserRole).toString();
};
auto* browser = SearchableTreeController::attach(existingTree, options);
```

Options also accept stable state identity and searchable-row predicates. Providers
read existing local metadata; they must not query devices. Row updates are observed
automatically and batched on the event loop. A column-zero delegate proxy preserves
the original delegate's painting, sizing, editing and editor signals; value-column
widgets stay in place. Intrinsic hidden rows stay hidden when search clears.
`SearchableTreeWidget` is a thin inheritance adapter over this same controller.
Theme metrics are applied to the controller's `SearchableTreeSurface` child;
the host remains responsible for installing the theme.

An omitted settings filename keeps favorites local to that widget. Persistent
browsers synchronize only when their absolute settings filename and key match;
missing rows do not remove saved keys. Consumers own opaque favorite identities,
settings namespaces, and domain metadata. Browser roles start at
`Qt::UserRole + 256`, preserving consumers' ordinary user roles.
Override `itemSearchText()` and `itemStateKey()` in a domain subclass when needed,
or populate `SearchTextRole` and `StateKeyRole`. Call `refreshFilter()` after a
batch update; existing row editors are retained. Unregistered leaves are searchable
by label without stars. An empty favorite key
also registers a searchable row without a star. A consumer may register any row,
including a parent row; matching descendants remain reachable through ancestors.

Ctrl+F focuses search, Escape clears it, and Ctrl+D toggles the current registered
row. Saved stars stay visible; other stars appear on row hover. The search surface
is centered in the tree frame with permanent scrollbar clearance. It resizes only
with its containing tree or theme metrics. Configure
`RESOURCES_BUILD_WIDGET_TESTS=ON` to run the Qt-only behavior/geometry tests.

## In-card tab composition

Link `Resources::Widgets` and include `Widgets/DeviceScopeCard.h` to place a tab
strip, one full-width separator and a page stack inside one card frame. It uses
only standard Qt widgets: `tabBar()` returns the `QTabBar`, `pages()` the
`QStackedWidget`, and `addTab`/`removeTab` mirror the matching `QTabWidget`
operations without extra tab behavior. The theme owns the
`tabRole="DeviceScopeCard"` presentation. Device feature pages inside the card
keep their header, rows and floating search surface; the card owns the frame
border and the separator. A host that wants an inline search strip calls
`setSearchStripShown(true)`: the card then hosts the active page's real
`SearchableTreeController` surface in a bottom strip under a one-DIP `border`
hairline, returning it to its own tree when the page is switched away. There is
one input and one favorites star per page, no second forwarding input, and the
strip uses the card's rounded bottom. Standalone trees keep the floating overlay.

A consumer can call `setTabStripVisible(false)` to collapse both the tab bar and its separator while keeping the current page and search strip in the card layout.

## Theme Contract

Use `contentRole="composer"` on a `QFrame` to group a document editor and its actions in a rounded themed surface. A descendant `QPlainTextEdit` with `contentRole="document"` uses the frame as its resting border and keeps the shared hover, focus, and press outlines.

On macOS, themed combo popups disable AppKit's window animation so the list disappears when the control restores its closed border.

MenuInk follows native selection scope: SelectRows emphasizes every cell in the
selected/hovered row with blue semibold selection or neutral semibold hover.
SelectItems retains first-column identity emphasis. Value delegates and editors
remain consumer-owned, including explicit diagnostic content colors.
Disabled views retain the selected row's blue semibold ink while a request is busy. Hover emphasis requires an enabled view.

With Resources installed, every `QTreeView`/`QTreeWidget` header uses native
Interactive resizing for all columns, including the last. The theme applies this
when shown (or repolished while visible), preserving resolved initial widths and replacing fixed, content-sized and stretched resize modes.
Consumers may seed initial widths; row updates, repolish and reopening retain
user-adjusted widths. When the viewport width changes, visible columns scale
proportionally from their current user-adjusted widths, respecting the native
minimum section size. Titles and values elide within their resized columns;
horizontal scrolling is needed only below the combined minimum sizes (or after
an intentional manual overflow). Hidden columns stay hidden. Device feature trees start at a 6:4 split without locking
the Value column. This policy is process-local and does not persist widths.

Checkable command buttons with paired icons can set `iconStateRole="action"`: Off/On artwork names the next command for each checked state, and hover/press changes only ink; keyboard focus adds the shared outline. Other paired-icon toggles retain current-state artwork and opposite-state previews. Resources owns `resourcesKeyboardFocus` for tool and push buttons. Keyboard navigation draws a thin focus border; pointer hover alone tints glyphs and previews toggle artwork. Mouse-click focus retains normal artwork without the keyboard ring. Pressed/checked artwork keeps its active ink. Input editors retain their ordinary caret/focus presentation. Native tab order and focus transfers remain intact, including disabled actions and popup restoration.

Consumers expose shared presentation through semantic Qt properties such as `controlRole`, `layoutRole`, density scopes and state properties. Stable object names identify widgets for diagnostics/tests and narrowly documented chrome/native exceptions. Resources owns colors, spacing, radii, weights and icon variants. After changing a dynamic property, repolish the widget when an immediate visual update is required. Device counter labels in a panel counter row or a statusbar use `statusRole="deviceCounter"` for the shared monospace counter bubble, including a warning variant for a nonzero failed counter; the old per-plugin `deviceFps` and `deviceFailed` roles were removed with the plugin widget libraries. The compact `stateRole="deviceState"` token remains available for a panel header that shows `Idle`/`Connected`/`Live`; the Host device panel does not use it and presents connection state through its header controls and status strip.

Existing object-name selectors cover specific chrome, native geometry and content contracts; retain a narrow exception only with its current owner and reason. Repeated consumer design patterns are consolidation candidates, while old-version compatibility alone does not justify a selector. New shared designs use generic defaults or documented semantic roles. Review any new object-name exception explicitly instead of expanding consumer-specific design branches by default.

See [theme/README.md](theme/README.md) for file ordering and extension rules.

## Validation

For macOS combo dismissal changes, configure `RESOURCES_BUILD_TRANSIENT_WINDOW_TESTS=ON` and run `ResourcesTransientWindowTests comboPopupLifecycle comboPopupInDeviceDock` with `QT_QPA_PLATFORM=cocoa`. The lifecycle cases check the native window's animation setting and exercise Escape and selection.

For shadow changes, configure `RESOURCES_BUILD_MDI_SHADOW_TESTS=ON` and run `ResourcesMdiShadowTests` with the offscreen Qt platform. Automated tests do not replace visual checks for native window composition, fractional scaling, and platform-specific chrome.

`StatusMetrics` presents consumer-supplied text with semantic success, warning or error dots. Items specify visibility, omission priority (lower values first), and whether the last remaining item may collapse to a dot. The consumer supplies any width budget, accessible descriptions and domain-specific formatting; the widget measures text and arranges the visible items.
