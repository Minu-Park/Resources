# Resources Release Note

## Unreleased

- Paint the MDI area (`QMdiArea`) with the `workspace` token so its scroll-bar tracks and corner square sit on the grey workspace instead of showing the white `surface` behind the transparent generic track. Handle colors and sizes and the GraphicsEngine overlay scroll bars are unchanged.

- Remove the 1px light line on the app outer edge: the non-maximized main window paints one `surface` rounded rect over the full window rect (no `border`-colored outer ring or pen), and `ThemedMainWindow` uses zero contents margins in every state so content reaches the window edge. Maximized/fullscreen painting is unchanged, and edge resizing keeps its 6px hit zone from the app-wide event filter. `paintMainWindowBorder` keeps its name/API as the shell painter.

- Darken the generic scrollbar handle so it stays legible on light surfaces: the resting handle uses `secondaryText`, and hover and press use `text`. The transparent track and all scrollbar geometry are unchanged, and the GraphicsEngine image-view overlay scrollbars keep their translucent capsule styling.

- Keep the `controlRole="tabClose"` close glyph inside a fixed 16px slot with a transparent background on hover, press and disabled, so it no longer covers the selected tab's bottom indicator.

- Add the `tabbed-inset` layout role for inset content with a compact top margin.

- Preserve the MDI frame minimum height when the workspace allows vertical scrolling, so content remains reachable in short viewports.

- Add reusable `StatusMetrics` with semantic dots, numeric typography and priority-based responsive layout.
- Add `StatusMetrics::trailingInset`, reserved after the rightmost metric; the installed theme defaults it to 8px for statusbar placement.
- Add a themed composer surface that groups a document editor with its actions and preserves the editor focus and press outlines.

- Unify `AnalysisPanelTabs` and general closable `QTabBar` `controlRole="tabClose"` buttons with the borderless 12px `close-48` glyph and `tabSelected` accent synchronization.

- Keep `GraphicsSettingsPanelCloseButton` monochrome across rest, hover, and press while preserving its explicit Active rounded close artwork.

- Apply fill-free `MenuInk` row emphasis to `AnalysisStatisticsTable`, preserve painter font weight and painted text insets in `RoundedTableItemDelegate::paint` and `sizeHint`, and reserve row-mode ceiling emphasis width in `ItemSurfaceDelegate::sizeHint` so emphasized `MenuInk` cells do not elide when sized from `sizeHintForIndex()`.

- Style `GraphicsEngineViewSplitter` vertical handles as a 1px `border` line (`focusBorder` on hover) matching surrounding chrome borders.

- Extend themed tree and table header pills across a visible vertical scrollbar column while starting the scrollbar below the header.

- Align combo box popup text with the field text by removing the extra horizontal row padding.

- Add a window-height `ThemedDockTitleBar` (`Height::Window`) that matches `ThemedMdiTitleBar::kHeight`, so that a dock beside MDI windows can line up its title rule with theirs. The default compact dock title bar stays 28px.

- Drop the whole `ThemedMdiContainer` frame while maximized. Its top and bottom borders no longer double the host shell's title-bar and bottom-bar edge lines.

- Style the GraphicsEngine save-progress status bubble and show optional diagnostic detail in themed critical message boxes.

- Make the hover-revealed resize grip the only `controlRole="resizeGrip"` presentation: the handle stays hidden at rest and shows its dash only on pointer hover or drag.

- Keep dock tab close controls synchronized with dock titles and closable features.

- Draw dock separators as a single border line while retaining Qt’s expanded resize target.

- Start the first dock tab and its selection indicator flush with the dock edge.

- Apply the shared dock tab bar template and accessible per-tab close controls to main windows.

- Add an item-view mode that applies bold on hover without interaction fills, and themed severity ink and detail padding for log viewers.

- Paint every plain combo popup without hover or selection fills: tracked rows use neutral bold text, and the current value keeps bold `selectionAccent` text while preserving consumer delegate contracts.

- Replace tree/list/table item check switches with compact 14x14 blue, neutral, hover and disabled checkbox artwork while keeping standalone checkboxes and group boxes on the shared switch.

- Remove the macOS combo-popup closing afterimage by disabling the popup's native window animation.

- On macOS, draw the `ThemedFileDialog` detail header's sort indicator at the start of the sorted column, 6px before its title with its center of mass on the title's line, at the style's own size, instead of at the style's centered place. The Name title no longer reserves Qt's empty icon slot, so it starts at the section padding.

- Keep a reopened combo popup joined to its control. `QFileDialog`'s `Look in` combo calls `QComboBox::showPopup()` again after rebuilding its directory list, which placed the visible popup without a new Show event; Resources now rejoins an open popup on its move or resize (#563).

- Open a `ThemedFileDialog` without a caller directory in Qt's last visited directory instead of the working directory. A caller-supplied directory or save path still takes precedence.

- Make the `ThemedFileDialog` `Look in` combo an editable path field in every mode. It shows the current folder's full path, Return opens a typed absolute, relative or `~` folder, typing an absolute path offers matching folders, Tab completes a typed absolute, relative or `~` path to a folder without opening it, completes a bare `~` to the home folder, waits for a folder that is still being listed, and moves focus when no folder matches, the typed text survives Qt's refresh of the current row, and a path that is not an existing folder is refused in a themed warning box that keeps the typed text.

- Open a menu at its full size the first time it pops up on a screen other than the one its native window was created on. The shell placement now hands the laid-out geometry to the native window before moving it, so macOS no longer resizes the menu back to the initial 100x30 window and shows a thin bar with a clipped first item.

- Keep the `DeviceScopeCard` lower border clear when its search strip has no active search surface by suppressing the redundant separator.

- Add `EmphasizedItemInkRole` so a consumer can mark a connected or otherwise current identity row and let the installed theme supply the accent ink and emphasis weight, instead of a widget-level font or color.

- Let a consumer-marked identity outrank hover: an emphasized row keeps its accent semibold ink while the pointer is over it, and the redundant size-hint reservation for that case is gone because the emphasized path already reserves the width.

- Keep MenuInk selection ink on a disabled item view: a selected row keeps its accent semibold identity while hover emphasis stays limited to enabled views.

- Add the `compact-form` and `console-header` layout roles. `compact-form` uses `SPACE_ROW` for `QFormLayout` horizontal spacing and `LAYOUT_COMPACT_SPACING` for vertical spacing and other layouts, with zero inset and no `label-form` label side effects. `console-header` insets `SPACE_ROW` left/right with zero top/bottom and spaces by `SPACE_TIGHT`.

- Correct the layout-role metric documentation: `compact-panel` insets by `SPACE_ROW`, `header` insets vertically by `SPACE_TIGHT`, `tab-strip` insets vertically by `LAYOUT_CARD_INSET_Y`, and `card` insets horizontally by `LAYOUT_COMPACT_INSET`.

- Use a muted ochre for shared error text in the default theme.

- Add the opt-in `controlRole="resizeGrip"` splitter handle theme in `00_base.qss`. A nine-logical-pixel transparent handle shows a centered, neutral gray rounded dash on hover or drag. Both orientations keep Qt's resize cursor, and unmarked splitters keep their existing style.

- Share device tree row spacing, indentation and branch artwork between device targets and features.

- Align placeholder and input text vertically in the docked device search field while retaining its outer height. Center the favorites star while preserving its button size.

- Allow individual item indexes to omit hover and selection fills. Reduce the device scope tab height by four pixels and increase the docked search strip height by four pixels.

- Allow consumers to collapse the `DeviceScopeCard` tab strip and separator together while keeping the page stack and search strip in the card.

- Add a card-owned bottom search strip to `DeviceScopeCard`. A host can dock the active page's real search input and favorites star under a one-DIP border hairline with the card's rounded bottom; standalone trees keep the floating search overlay. Search text, favorites, per-page state and keyboard shortcuts are unchanged. The strip keeps its placeholder when the active page has no search surface, tears down an orphaned surface safely if a docked page is destroyed externally, and enables the surface shortcut copies only while docked so Ctrl+F and Ctrl+D stay unambiguous in both placements.

- Keep `DeviceScopeCard` tab and page stacks aligned through one Resources-owned removal path. `QStackedWidget::widgetRemoved` now drops the matching tab for explicit `removeTab` and for external deletion of active or inactive pages, realigns the stack and search dock before emitting `currentChanged`, and the destroyed watcher only releases an orphaned surface instead of removing a tab from a cached index.

- Keep macOS button tooltips beside the cursor, with screen-edge placement and Qt's native tooltip lifecycle.

- Place macOS button tooltips synchronously on the native label's Show or Move event instead of a queued correction, so the tip is never visible at Qt's default position on first show or when a visible tip is reused for another button.

- Keep themed menus anchored after moving their owner between monitors. The menu direction and shadow gutter use the screen containing Qt's global popup position.

- Remove the vendor brand icons `heliotis-24`, `lmi-24`, `network-card-24`, `heliotis-48`, `lmi-48` and `network-card-48`. Each device package now ships its own `icon.png` and the SDK no longer installs brand assets; shared host icons such as `camera-48`, `genicam-48` and `puzzle-48` stay.

- Add `DeviceScopeCard` in `Resources::Widgets` and the `tabRole="DeviceScopeCard"` theme role: one card frame around the tab strip, a full-width separator and the page stack, with `DeviceFeatureTree` pages dropping their own frame inside the card.

- Add `statusRole="deviceCounter"` for the shared monospace device counter bubble in the panel counter row or a statusbar, with a `failedState="warning"` variant for a nonzero failed counter. Add `stateRole="deviceState"` for the compact `Idle`/`Connected`/`Live` panel-header token.

- Remove the now-unused `statusRole="deviceFps"` and `statusRole="deviceFailed"` bubble rules and the Camera, Framegrabber, Gocator and Heliotis C4 status-label object-name selectors now that the plugin widget libraries are gone. The Host device panel uses `deviceCounter` and `stateRole="deviceState"`; the shared statusbar `messageState` rule stays because the host still sets it.

## v1.5.0 (2026-11-14)

- Show the busy bar in the non-modal save-status card with the shared progress track and fill, so it keeps the theme colors and its progress animates while data is saved.

## v1.4.0 (2026-11-13)

- Select the diagnostics table delegate by the semantic `tableRole="diagnostics"`
  property instead of one consumer object name, so every read-only diagnostics
  table a consumer marks shares the internal-divider presentation.

- Set the actual painter font when drawing row-mode tree text, so value cells
  render the emphasized weight already present in the style option and metrics.

- Apply MenuInk emphasis to every cell for native row selection/hover, retaining
  source value delegates/editors. Cell-selection identity behavior is unchanged.

- Fit tree columns proportionally when their viewport narrows or grows, retaining
  native manual resizing and minimum sizes. Elide headers/values inside columns
  instead of leaving the original wide header offscreen after a window resize.

- Make all themed tree-view columns draggable with native Interactive headers,
  including the last column. Keep user widths through content refresh/repolish;
  device feature trees seed a 6:4 split with both columns editable.

- Draw main-window dock separators as a single 1px `border` line inside their 2px drag area. The second pixel takes the dock surface, so the separator next to right and bottom docks matches other 1px borders instead of reading as a doubled dark band. Hover still fills the whole separator with `pressed`.

- Publish the supplied ethernet glyph at 24px and 48px under `icon/`.

- Give standard radio buttons light-blue hover and dark-blue selected/pressed ink while retaining the supplied circular artwork and native selection behavior. Disabled selection stays distinguishable. The shared default needs no consumer styling property.

- Add chat-surface roles for consumer chat panels: `QFrame[chatRole="userMessage"]` is a borderless 12px bubble filled with 4% of the `text` role, and `QFrame[chatRole="toolCall"]` is a surface card with a `border` outline that uses `hoverBorder` while `chatState="pending"`. Labels inside either surface stay transparent so the frame owns fill and border.

- Add `QTabBar QToolButton[controlRole="tabClose"]`, a borderless 16px close glyph for closable tabs that would otherwise inherit the padded tab-bar tool-button box, and give `QPlainTextEdit[contentRole="document"]` the UI font like `QTextBrowser[contentRole="document"]`.

- Let a `QLabel` with an `inlineGlyph` resource path (and optional `inlineGlyphSize`, default 16) draw that neutral glyph in its own text color, so status icons match the text role beside them across palette changes. A state-tinted button may set `glyphRestRole` to rest in a palette role, such as `secondaryText`, instead of its artwork color.

- Paint the `ThemedMainWindow` shell before `QMainWindow` paints dock separators, so the themed separator stays visible between the workspace and right or bottom docks.

- Compile the supplied macOS app artwork with Apple’s native icon compiler. Package the matching ICNS and asset catalog together so Finder, Dock and native updater windows use the system tile geometry and outer shadow, including small icons, without a nested dark frame. Composite the macOS artwork onto opaque white before compilation so the original transparent rounded edge cannot expose dark contour pixels. Native acceptance checks all four sizes at 1× and Retina 2×, including contour brightness. Replace the earlier manual-inset/full-canvas ICNS experiments; original PNG and Windows ICO artwork is unchanged.

- Start `DeviceFeatureTree` headers with a 6:4 Feature/Value split (was 5:5) so feature names keep more room; Value still stretches.

- Present every parented `ThemedDialog`, including `exec()` callers and the `ThemedMessageBox` helpers, window-modally like `open()`: macOS shows the same sheet presentation (dimmed parent, sheet corners and shadow) as About-style dialogs instead of an application-modal window. Dialogs without a shown parent window keep `QDialog::exec()` behavior. Like `QDialog::exec()`, close-time deletion waits until the result is read, and destroying the dialog ends the wait. `ThemedFileDialog` uses the same path.

- Give editable HMI tiles square corners so the frame matches rectangular viewer content, and keep the full-tile `HmiMoveSurface` transparent.

- Start every tab strip at its leading edge on all platforms. macOS no longer centers tabs that do not fill their bar, so a single Script Editor page tab sits flush with the frame.

- Join editor page tabs, the existing file controls, code and status into one surface-colored frame. Keep the editor toolbar and code background on the white factory surface, with a single outer border and a theme-colored separator directly below the tabs.

- Apply one state rule to every clickable status bubble: light-blue hover border and label, dark-blue active border with `selectionAccent` label. Action and alert bubbles no longer keep a neutral label while hovered or active. Plain-widget `statusBubble` containers become composite bubbles with runtime `interactionHovered`/`interactionPressed` state shared by their text buttons.

- Keep window activation inside the transient-window test process on Windows with a visible anchor window, so later tests still receive native pointer input after file-picker tests hand activation away. The composite bubble test uses the real pointer again, and the menu hover-emphasis test isolates its menu from native pointer motion and crossing while it drives hover with `setActiveAction()`.

- Use `Q_OS_MACOS` for macOS theme and dock-chrome branches to avoid deprecated-macro warnings with Qt 6.12.

- Give resting editable HMI cards surface fill, rounded corners, a translucent secondary-title chip and transparent resize targets without an outer outline border; locked shells remain chrome-free.

- Keep update-notification decision buttons inside their action row by matching their minimum and maximum content heights.

- Bound file-picker modality tests with a watchdog so a missing modal observation fails instead of waiting indefinitely. Verify menu-style checkable rows retain switch artwork and click targets; initialize toggle tests at rest independently of the preceding pointer position.

- Apply menu identity hover ink over index-widget cards as well as viewport rows; restore title weight and icon colors when the pointer leaves. Test glyph classification, state ink, tint opt-out and icon replacement independently of the classification result.

- Open file and folder pickers as native window-modal dialogs (sheets on macOS), preserving synchronous selection results, save filters and overwrite confirmation.

- Add shared menu-style identity rows: neutral resting text/icons, blue semibold hover/selection and no row fills. Device feature trees use the same appearance while retaining value editors and check state.

- Enforce monochrome window controls centrally for main, MDI, dialog and dock title bars, including hover, press and runtime icon replacement.

- Give disclosure tool buttons a legible 20px icon slot for the padded arrow artwork and remove the leading action-button inset.

- Use the shared neutral title style for detail headings instead of forcing accent ink.

- Anchor the graphics-settings tab strip at zero with no margins, avoiding native tab-frame overlap offsets at its edges.

- Supply shared hover/active colors to plot axis editor titles without drawing axis bubbles.

- Match menu status-bubble hover text to the light-blue border and icon feedback; retain dark active/open text.

- Unify tool and push button focus-visible feedback across the shared theme: pointer hover colors glyphs, keyboard navigation draws a thin outline, mouse-retained focus stays neutral, and disabled actions have no focus feedback. Preserve native focus movement and editor focus.

- Color the Info log level label with `selectionAccent` blue; retain warning, error, timestamp and message colors.

- Preserve original neutral MDI minimize, maximize/restore and close artwork during interaction.
- Let command buttons expose `iconStateRole="action"` to keep their next-command artwork on hover, focus and press while retaining shared ink feedback.

- Treat checkable tool and push buttons with distinct Off/On artwork as state toggles: the rest glyph names the current state, pointer hover previews the opposite state in `hoverBorder`, a press shows it in `focusBorder`, and a state change under the pointer keeps the new glyph until the pointer leaves. Add `fit-on`/`fit-off` and `layout-tabs`/`layout-grid` glyphs in 24px and 48px.

- Add `checkbox-unchecked` and `checkbox-checked` vector glyphs, with hover and disabled variants, drawn in the menu-icon weight and size. Nonexclusive menu actions use them instead of the bare check mark and empty unchecked slot.

- Add matching `radio-unchecked` and `radio-checked` glyphs, with hover and disabled variants, for exclusive menu actions. Standalone radio buttons keep the supplied artwork.

- Draw menu checkbox and radio glyphs at the 16px menu-icon scale (12px ink, 1.33px stroke) on the icons' left edge, and give every row in a menu with a leading column the icon content height so rows share one pitch.

- Replace the menu hover fill with `selectionAccent` row text and neutral action glyphs, recolored from Qt's generated Active-mode pixmap without replacing action icons. Clear the pixmap cache on palette changes.

- Emphasize the hovered menu label with `WEIGHT_EMPHASIS`; rows reserve the emphasized label width before each popup, so hover neither clips nor resizes a menu. Rest labels keep the normal weight.

- Remove the display-mode menu's checked-row fill, which matched the hover capsule; its rows follow the shared menu states. Open status-menu bubbles draw their label in `selectionAccent`.

- Add `ThemedFileDialog::getExistingDirectory()` for single-folder selection.

- Keep the main window minimize, maximize and close buttons on their supplied artwork; `glyphStateTint=false` opts a button out of glyph state colors.

- Draw neutral tool- and push-button glyphs in `hoverBorder` on hover/focus and `focusBorder` while pressed, checked or with an open menu, from the live palette. Icon-only neutral glyph buttons (`resourcesGlyphButton`) drop their state outline. The single supplied artwork is adopted at runtime, including icon, text and style changes; rest, disabled and non-neutral artwork are unchanged.

- Select layout patterns by semantic Qt roles and shared layout metrics instead of consumer object names. Read action density from the nearest explicit scope, preserving individual overrides and tab-scroller geometry without consumer class-name admission. Share compact processing actions and status-button patterns.

- Remove redundant shorthand/edge assignments and share matching chrome, status-bubble, processing-header and indicator selector groups while preserving their state scopes. Resolve plot action size and radius from the same compact-action metrics as other consumers.

- Reject unmatched theme braces and text outside complete rule blocks before fragment ownership checks, atomic reload or platform composition; mirror structural rejection in the source policy guard.

- Validate source and platform theme layers at installation and reload, propagate composition errors without replacing output, and explicitly require extension-menu coverage in the overflow acceptance fixture.

- Keep an open combo's connecting edge white over hover, focus and pressed borders; verify the popup and control share the active focus palette color, including live palette changes. Make UI acceptance use native horizontal style options, matching high-DPI rasters, menu-overflow access and completed desktop composition.

- Reject unparsed QSS declarations before installation or atomic reload, exercise platform patch composition independently of the operating system, preserve device tab-scroll buttons' borderless 20px slots, and apply shared metrics to the engine toolbar. Remove unused toolbar-density and borderless-role APIs.

- Centralize palette, widget metrics, source reload and application installation in `ResourcesTheme`; keep the existing namespace API as a stateless host facade and runtime painters as private adapters.
- Reject repeated selector/property definitions and late type-wide control templates during source reload; resolve explicit platform variants before installing QSS. Remove repeated base, overlay-scrollbar, status-button and search-button assignments without changing their final values.
- Share spin-box geometry and compact action densities through one theme definition. Reload QSS and widget metrics together, reject incomplete/invalid candidates atomically, and update tree corner masks from the active metrics instead of cached QSS parsing.

- Fill the Libraries list panel and its action strip with the white surface instead of hover gray; the top divider alone separates the actions.

- Add the `itemHover` palette role (`#f6f9fc` by default) for a light-blue tree, list and table hover that stays lighter than the selection. Saved `theme.json` files without this role are incomplete and restore the built-in palette.

- Hover and select device feature-tree rows as one row with the shared blue selection, without a separate current-cell capsule.

- Preserve toggle hover artwork in shared row-mode tree/table delegates while keeping row backgrounds independently painted.

- Add neutral vertical `plug-connected` and `plug-disconnected` glyphs in 24px and 48px sizes for attach/detach commands.

- Add blue hover feedback to outline toggles: light-blue Off outline/thumb on a pale-blue track and tinted On/Mixed, preserving disabled artwork, geometry and native interaction.

- Keep the search bubble height stable under plain Qt styling when typing reveals the clear button.

- Restore GraphicsEngine mode/view status-bubble outlines: neutral at rest or disabled, light blue on hover/focus, and accent while pressed, checked or open.

- Align the default-palette regression with the distinct hover/focus and active border colors.

- Center search clear/favorite controls in matching 20px slots with equal horizontal insets; use the shared active blue for selected favorites.

- Add an opt-in search-bubble border-state proposal while keeping the inner editor borderless and current product defaults unchanged.

- Apply shared hover/focus/held input borders inside device trees, preserving neutral row surfaces, disabled styling and parameter behavior.

- Apply the shared 4px capsule track to horizontal sliders, keeping white handles, distinct hover/drag outlines and a neutral disabled track.

- Apply compact 4x2 symmetric vector chevrons to all combo, spin and date/time inputs: neutral at rest, light blue on hover, dark blue for open/pressed states and light gray when unavailable, without changing hit areas.

- Add an opt-in state-only radio proposal with a thin outline, blue selected dot and distinct disabled selection; keep default radio artwork unchanged.

- Apply outline toggles by default to checkboxes, item-view checks and checkable group boxes, preserving keyboard focus, hit areas and native behavior. Remove the toggle opt-in path and superseded switch artwork.

- Keep System Logs and icon-action backgrounds neutral without darker pressed or checked fills.

- Highlight the selected plugin's detail title with the shared accent color (#15487f by default).

- Keep enabled button backgrounds unchanged across hover, focus, pressed and checked states.

- Give tool buttons and icon-bearing push buttons a rounded state outline, including after runtime icon changes: none at rest or disabled, light blue on hover/focus and dark blue while pressed or checked. A reserved transparent 1px border keeps toolbar, compact 20px and marketplace action sizes unchanged. Window, dialog, dock, panel and tab close glyphs, tab scroll arrows, calendar navigation, search clear, favorites, console Clear and minimized-session controls stay borderless. Text-only push buttons retain light-blue hover/focus and dark-blue pressed/checked borders.

- Restore the splash title accent color (#15487f by default).

- Expand main title-bar menu items vertically and keep enabled menu targets ahead of frame-resize hit testing so the space above and below each label remains clickable.

- Apply light-blue hover/focus borders and accent pressed/checked/open borders consistently to input frames and interactive status bubbles; passive labels and disabled controls retain neutral borders.

- Fix MDI, dock/widget and dialog title bars to one shared 11px scale, including nested dialog contexts.
- Remove conflicting library-list typography rules; dialog list and field values use normal weight.

- Restore original non-dialog widget title sizes and neutral wording; apply one consistent typography scale inside dialogs only.
- Use #15487f for selected-tab text and bottom underlines. Preserve original selection capsule rendering with nearly white blue row/current-cell fills and original icon artwork.
- Separate structural/widget borders from interactive item borders and correct histogram summary text specificity.

- Apply shared popup title and caption roles to the production histogram bin editor.

- Apply shared surface, border, secondary and warning colors to analysis plots and normal body typography to measurement tables.

- Use one complete loading-bar renderer for standard progress controls: matching track, blue gradient, rounded fill, outline and light sweep, including busy package operations.
- Normalize remaining panel, readout and notification spacing to the shared layout scale.
- Center message-dialog icons against both short and wrapped message blocks.

- Define shared font families, logical-pixel sizes, weights and layout metrics in one embedded presentation token file; resolve tokens for installation and source-QSS reload.
- Standardize semantic text roles, dialog/dock/section titles, normal-weight controls and library fields, and secondary metadata colors.

- Add compact list-bottom action bars and concise path hints for library configuration dialogs.
- Remove retired library-dialog layout metric rules.

- Style the staged Core update notification's Update and Later actions, and keep that notice from adopting the clickable-body hover.

- Add a neutral, borderless close glyph in 24px and 48px sizes for compact loading surfaces.

- Apply consistent settings-page spacing to General, Color and Diagnostics categories.

- Publish the supplied debug glyph in 24px and 48px sizes.
- Avoid invalid point-size conversion when Windows 11 measures dropdown indicators for QSS pixel fonts.
- Show display-mode menu glyphs and current-row emphasis without additional radio indicators.
- Use the shared tool-button styling for script build and load actions instead of dedicated outlined controls.
- Add atomic complete-theme JSON persistence, including font colors; missing or invalid files restore every built-in color.
- Skip global theme repolish when an accepted palette patch leaves every color unchanged.
- Use the border role for table grid lines independently of hover backgrounds.
- Restore original blue splash/loading title, version, status and percentage text.
- Center horizontal sliders in 24px input rows.
- Consolidate shared artwork under icon/, publish the supplied plot and script action glyphs, and use the supplied empty/selected radio artwork.

## v1.3.0 (2026-10-20)

- Add neutral GenICam, Heliotis and LMI icon variants in 24px and 48px sizes.

- Restore the original blue gradient on splash and loading progress surfaces.

- Publish shared connect and disconnect artwork in both supplied sizes.

- Unify shared selection, focus, controls and package surfaces on the neutral ink ramp while preserving diagnostic state colors.
- Expose factory/current palette queries, atomic role patches, full reset and complete source-QSS reload through the public API; share colors with QSS and native painters.
- Remove leading menu/combo markers and compact item content insets and switch/text spacing.
- Keep composite fields inside one border and align text across line, spin, combo and date/time editors; compact Windows 11 combo rows with matching hover/selected corners.
- Render full-canvas neutral 36x20 vector switches with 14px thumbs and consistent disabled geometry; reserve 8px between checkable group titles and their frame.
- Use clipped capsule progress fills; splash/loading retain their blue gradient and update surfaces follow public progress colors.
- Inset ordinary tab pages and draw a continuous header divider; dedicated flat panes retain their own spacing.
- Use supplied folder/file-view PNG artwork and the existing neutral warning triangle and radio assets.

- Use `#3c3c3b` as the default font color and let `setFontColor()` replace the shared text ink.
- Use neutral `#d9d9d8` as the default chrome border so it matches the `#3c3c3b` icon ink, and let `setBorderColor()` replace that border.
- Recolor toolbar dividers, source tabs, status bubbles, and System Logs onto the same neutral ink. Warning and error colors stay.
- Publish the menu, trash, and chevron glyphs used by host actions and shared controls.
- Publish play, pause, plus, minus, AI, camera, update, and certificate glyphs for the matching host actions.
- Publish image-view, toggles, refresh, download, network, about, question, error, cameras, stop, and check glyphs for the matching controls.

- Publish the trial toolbar glyphs under `icon/` for GraphicsEngine actions that have a matching symbol.
- Use outline window glyphs for close, minimize, and maximize, and the rounded glyph while those buttons are hovered.

- Draw `frameRole="none"` text browsers without a field, hover, or focus border.

- Preserve keyboard focus on unselected current cells and expose joined-only selection appearance independently of row/cell behavior.

- Fill the current selected cell with a stronger capsule inside joined selections, align its outer edges, and share balanced selection colors and item text/switch spacing across trees, lists and tables.
- Clip joined selection backgrounds to their owning cells so later neighbors do not overwrite the current cell's right and bottom curves.

- Present marketplace refresh as a borderless icon action and align compact execution-limit forms.

- Clear row hover when another window or popup covers the viewport, and preserve consumer mouse-tracking settings.

- Preserve full-row table hover and commit editors exactly once when consumer delegates call through the shared surface delegate.

- Join adjacent tree, list, and table selections into one rounded surface; retain consumer delegates, editors, and dedicated popup behavior.
- Use compact shared item insets, aligned radio/switch geometry, consistent progress colors and readable fill-overlaid text, and styled date/calendar controls.

- Restore the shared menu shadow, flags, and mask immediately after live menu-column repolish.

- Use inset popup dots, lightweight menu check marks, shared mixed-menu label columns, and rounded directional submenu chevrons. Keep widget switches and exclusive menu radios.

- Align embedded editable combo text with read-only controls and keep text-only menus free of unused leading columns.

- Preserve diagnostics dividers during individual-cell repaints, share one menu shadow metric with QSS, correct flipped popup shell anchors, and keep exclusive menu choices as radio indicators.

- Keep exclusive menu radio indicators circular by clearing inherited switch padding; verify rendered diameter and corner pixels across display scales.

- Align mixed-menu labels across ordinary commands, checks, radios, and submenus while preserving compact text-only menus.

- Align presentation diagnostics header/body dividers and draw only internal grid lines, preserving the shared bubble header and rounded table shell.

- Give default list items 3px vertical padding so switch indicators remain separated between rows, while retaining dedicated combo and file-list spacing.

- Unify standalone, item-view, and group-box check indicators as switches, including mixed/disabled states and focus treatment, while preserving native input, state, and selection semantics.

- Use a small left-side menu hover dot with dedicated icon spacing, and keep menu-bar hover and open states free of fills, outlines, and underlines.

- Add a subtle menu-only shadow inside a transparent stylesheet gutter, retaining smooth shell corners and submenu action alignment; keep native layered-window updates within that padded extent.

- Render menus through one antialiased QSS shell without binary corner masks or native-style widget shadows, preventing dark corner wedges and preserving smooth curves at fractional display scales.

- Apply common graphics settings group-box insets, spacing and font-relative label columns across all sections, including narrow panels.

- Export reusable dialog support without theme assets, preserving the existing platform window behavior.

- Export Resources::Widgets as an installed Qt-only package; allow consumers to omit theme assets and window chrome.

- Add an opt-in `controlRole="switch"` presentation for native checkboxes, with
  scalable on/off indicators and disabled states.

- Preserve the latest scroll request during deferred search-surface layout so scrolling to the final row is not undone.

- Add SearchableTreeController to attach shared search/favorites to existing QTreeWidget instances, preserving consumer delegates, editor signals, metadata and intrinsic row visibility; keep SearchableTreeWidget as its inheritance adapter.

- Add the Qt-only Resources::Widgets target and reusable SearchableTreeWidget with stable-key favorites, local name/category filtering, editor-preserving state restoration, and a frame-anchored search overlay independent of scrollbar visibility.

- Overlap combo popup connecting borders by two logical pixels in both opening directions, covering the border and one raster guard row so native rounding cannot expose a gap.

- Clip feature-tree content inside the shared lower corner arcs so rows and search shadows cannot erase the antialiased frame, without adding a bottom padding band.

- Remove bottom padding from tree views while retaining header spacing. Remove vertical padding and duplicate document margins from themed editor/log surfaces, preserving horizontal text gutters.

- Map checked, unchecked, and partial tree item states to indicator flags; theme row-mode checkboxes with outlined borders and existing check/minus assets so every state remains visible and distinguishable.

- Render combo popup corners with concentric antialiased alpha fills instead of binary underpainting and native masks; remove platform-installed widget shadows that contaminate the shell outline. Validate both outer arcs and native desktop composition across popup contexts and display scales.

- Paint only branch glyphs in row mode so native branch panels cannot cover the rounded hover surface or its corners.

- Provide a reusable bold section-title label role for borderless sections.
- Add muted `description` and `caption` label text roles for introductory and status text.

- Restore themed expand/collapse indicators when tree rows use direct cell painting.
- Stop row-mode tree branch areas from painting a square hover/selection fill over the rounded row surface.
- Flatten runtime-path layout metrics and retire duplicated list styling in favor of the shared tree template.

- Indicate log warnings and errors through orange and red status-button borders only, preserving the normal surface and text styling.

- Keep the feature-search favorites button background and border transparent in all interaction states; selection fills only its star.

- Add a centered, padded vector X and compact hover/pressed states for the feature-search clear control.

- Remove dock scroll-area background overrides that covered combo popup shells. Prepare every opening, including existing/replaced views, and retain masks after resize; cover device selectors and feature editors.

- Use neutral update indicators and outlined primary/secondary plugin actions with subdued hover, focus, and disabled states.

- Join combo popups with one border, direction-aware corners, and restored closed geometry; preserve this behavior for compact controls.

- Match the search surface to the feature-header white background, border and 9px corners; retain its 24px content height and compact controls, with a subtle theme-controlled shadow and no surrounding gradient/blur.

- Style compact plugin list/detail panels, version controls, install actions, and progress; centralize tighter outer/card/detail spacing and smaller fonts, icons, and controls.

- Let feature-tree Value columns shrink with their viewport instead of preserving an old width and forcing horizontal scrollbars.

- Register enabled UI tests when built as a subdirectory as well as standalone.

- Register OneGen controls with shared compact device styling, reuse flat device tab panes, and inset feature-tree content above rounded bottom corners.

- Hide non-modal always-on-top loading windows while the application is inactive, restoring only requested windows on return; dismiss open menus on application deactivation.

- Use Inter for visualization statusbar controls and summaries; retain JetBrains Mono for pointer coordinates/color values, zoom percentages, and FPS.

- Remove status-dependent font colors while preserving existing statusbar backgrounds, borders, geometry, and font weights.

- Registered the GenICam icon in the shared Qt resource catalog.
- Return the active file-type filter from themed Save dialogs for format-aware consumers.
- Renamed the static image/3D source control QSS class selectors to `StaticImageControlWidget` and `Static3DDataControlWidget`.
- Renamed the code editor gutter selector to `CodeEditorLineNumberArea` so the editor widget keeps its own object name.
- Updated row-mode tree painting to use the current Qt per-index delegate lookup API.

- Added the rounded host update-discovery notification shell and its dismiss-button styling.
- Made update-notification text labels transparent so the rounded surface has no rectangular white patches.
- Tightened Runtime Paths form label spacing and kept its status message at the bottom of the properties panel.
- Registered the trash icon in the shared Qt resource catalog.
- Registered the downloading-updates icon and assigned it to plugin update actions.
- Added compact plugin-manager styles for a borderless removal action and inline download progress.
- Added QSS-provided download and update actions, status labels, and a rounded inline progress track for plugin operations.
- Added QSS selectors for two-line installed/available version labels, installation-state status colors, and drag-reorder feedback.
- Removed visible plugin-order arrow actions; installed rows now provide the ordering surface through tree drag-and-drop.
- Captured the rendered plugin row for drag feedback, used row-midpoint insertion, and removed the native full-row drop rectangle.
- Placed the installation action at the leading edge only when present, kept update immediately after the name, and kept removal at the far trailing edge without reserving an empty leading slot.
- Made plugin names bold and mapped Installed, Update available, and Not installed to normal, green, and blue status colors respectively.
- Matched the Name label's first-character inset to the official header section padding.
- Kept the installed and available version lines on equal styled heights for balanced row spacing.
- Derived plugin version line heights from the active font metrics so weighted version text stays vertically centered.
- Removed vertical row-mode item margins while retaining a horizontal content inset so embedded version lines remain compact and unclipped.
- Painted installed and available versions in one transparent cell with shared baseline slots and style-derived top/bottom breathing room so item-view geometry cannot clip either line.
- Made plugin status surfaces transparent and aligned icon-action hit areas with the status row height and cell frame inset.
- Inset the inline plugin download track so it follows the rounded status button corners.
- Rounded and inset the default table/tree item hover and selection surfaces.
- Reserved an explicit plugin row height so rounded action controls are not clipped by item-widget bounds.
- Added an opt-in row-mode tree widget that paints one header-aligned rounded interaction surface across all visible columns while preserving the default cell mode and specialized device-feature tree presentation.
- Aligned row-mode text insets and horizontal bounds with the shared header geometry while retaining a small vertical hover gap.
- Added an optional rounded trailing cap to the custom progress bar so download progress ends with a smooth `)` edge instead of a flat cutoff.
- Added opt-in row-mode QTableWidget painting so Measure-style tables use one continuous rounded surface across the full single-line row.
- Kept row-mode table text readable while the shared hover surface is active.
- Fixed row-mode hover and selection surfaces from covering text in preceding cells while preserving the continuous row shape.

## v1.2.1

- Fixed popup corner clipping by aligning the binary mask with the full painted widget bounds.
- Removed obsolete Heliotis feature-tab selectors now that its controls use one unified feature tree.
- Added a semantic native-tile status rule that changes only the GraphicsEngine summary bubble border to blue after a completed native tile is displayed.
- Replaced save-file overwrite confirmation with the themed message box, added themed Yes/No question buttons, and kept the embedded file list visible while confirming.
- Guarded MDI minimum-size updates against transient invalid viewport sizes.
- Added regression coverage for MDI minimum-size validity across minimize and restore transitions.

## v1.2.0

- Added the light translucent rounded presentation for the profiling Y-axis range editor popup.
- Kept the Y-axis range editor frame background and border transparent so its custom-painted rounded shell remains the single visible surface.
- Registered the cursor and text-cursor icons for profiling mode controls.
- Added a shared compact plot-action role for 20px profiling mode, clear, zoom, and fit controls, including the checked-mode state.
- Added a subtle per-button hover state for the shared plot-action controls, with a stronger hover treatment for the selected mode.
- Added the `AnalysisStatisticsTableLayout` theme role with a 12px content inset for table panels.
- Replaced corrupted consumer-specific documentation with a standalone theme and integration contract.
- Unified Graphics Settings Display section and form layout metrics with the Surface and Point Cloud rendering tabs by removing nested default margins.
- Applied the shared static-source control presentation to 3D Data panels, including compact action buttons and themed file lists.
- Registered the front-view icon in the shared resource catalog for 3D Data sessions.
- Fixed manual MDI edge and corner resizing so a pointer that overshoots the dynamic minimum boundary returns to the clamped frame before growth resumes.
- Added opt-in cached MDI shadows for every eligible subwindow, with independent stacking, aggregate profiling, a lighter compact shadow, and a consistent 12px frame/title/content silhouette. The binary bottom content mask now keeps a one-DIP corner guard so the styled frame retains its antialiased edge during resize.

## v1.1.0

- Added a script-oriented viewer icon to the shared Qt resource catalog.
