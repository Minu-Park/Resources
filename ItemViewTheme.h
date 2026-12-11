#pragma once
#include <QFont>
#include <Qt>

class QAbstractItemView;
class QComboBox;
namespace Resources
{
/** @brief Set on an index to omit shared hover and selection fills while retaining ink and interaction. */
inline constexpr int SuppressItemInteractionFillRole = Qt::UserRole + 512;

/** @brief Set on an index to render its identity with the theme's accented emphasis ink.
 *
 * The owning view supplies the fact (a target is connected); Resources owns how that fact is
 * drawn, so the emphasis weight and accent color come from the installed theme rather than a
 * widget-level `QFont`. Consumers never build fonts or colors for this state.
 */
inline constexpr int EmphasizedItemInkRole = Qt::UserRole + 513;

/** @brief Controls emphasis independently of row/cell selection behavior.
 * HoverBold changes only the hovered text weight and omits hover and selection fills.
 * MenuInk uses no fill: neutral semibold hover and accented semibold selection.
 * MenuInkWithBranchMarker is opt-in for row-selection `ThemedTreeWidget` consumers.
 * Default identity text is neutral unless the source supplies status ink. An unselected
 * row under the pointer or the keyboard-current row uses regular accent ink; the selected
 * row uses bold accent ink. A selected parent keeps its native arrow shape and tints only
 * its arrow, while a selected leaf paints a small accent dot in its own expander slot.
 * There is no fill, row border, viewport stripe or extra focus ring. Row selection shares
 * emphasis across all cells; cell selection emphasizes only first-column identities.
 * QMenu keeps its own accented hover. Value columns retain source-delegate painting
 * and editing. Index widgets expose title/icon labels through itemRole, and icon
 * labels retain itemIcon (QIcon) and itemIconSize (QSize) properties. Resources
 * derives their interaction state.
 *
 * The branch-marker role applies only to `ThemedTreeWidget` views that select whole
 * rows; other views and cell selection keep ordinary MenuInk.
 */
enum class ItemSelectionAppearance {
    JoinedOnly,
    CurrentCell,
    MenuInk,
    HoverBold,
    MenuInkWithBranchMarker
};
/** @brief Applies the HoverBold weight without changing the base font's size or family. */
QFont itemHoverBoldFont(QFont base);
/** @brief Chooses joined fills or fill-free menu ink; selection and editor behavior stay unchanged. */
void setItemSelectionAppearance(QAbstractItemView *view, ItemSelectionAppearance appearance);
/** @brief Installs shared selection painting while retaining the view's delegate and editors. */
void applyItemViewTheme(QAbstractItemView *view);
/** @brief Wraps a plain combo popup view with fill-free current-value and tracked-row ink. */
void applyComboPopupTheme(QAbstractItemView *view, QComboBox *combo);
} // namespace Resources
