// Made from packages/web-html/src/aria.velt by packages/web-html/for_tsc.py: change it there.

/**
 * A truth of ARIA. A server and a page write it as "true" or "false", whichever of the four it is given as: the bare name would be read as false, and
 * `false` says something (`undefined` leaves it out).
 */
export type Said = boolean | "true" | "false";

/** The roles of WAI-ARIA 1.2 that an author may give. Most tags have theirs already: a `<button>` needs none. */
export type Role =
  | "alert"
  | "alertdialog"
  | "application"
  | "article"
  | "banner"
  | "blockquote"
  | "button"
  | "caption"
  | "cell"
  | "checkbox"
  | "code"
  | "columnheader"
  | "combobox"
  | "complementary"
  | "contentinfo"
  | "definition"
  | "deletion"
  | "dialog"
  | "document"
  | "emphasis"
  | "feed"
  | "figure"
  | "form"
  | "generic"
  | "grid"
  | "gridcell"
  | "group"
  | "heading"
  | "img"
  | "insertion"
  | "link"
  | "list"
  | "listbox"
  | "listitem"
  | "log"
  | "main"
  | "marquee"
  | "math"
  | "menu"
  | "menubar"
  | "menuitem"
  | "menuitemcheckbox"
  | "menuitemradio"
  | "meter"
  | "navigation"
  | "none"
  | "note"
  | "option"
  | "paragraph"
  | "presentation"
  | "progressbar"
  | "radio"
  | "radiogroup"
  | "region"
  | "row"
  | "rowgroup"
  | "rowheader"
  | "scrollbar"
  | "search"
  | "searchbox"
  | "separator"
  | "slider"
  | "spinbutton"
  | "status"
  | "strong"
  | "subscript"
  | "superscript"
  | "switch"
  | "tab"
  | "table"
  | "tablist"
  | "tabpanel"
  | "term"
  | "textbox"
  | "time"
  | "timer"
  | "toolbar"
  | "tooltip"
  | "tree"
  | "treegrid"
  | "treeitem";

/**
 * ARIA's attributes, on every tag. Those that name other elements take their `id`s, with spaces between several. An `aria-…` that isn't here
 * is taken as it is.
 */
export interface Aria {
  role?: Role;
  "aria-label"?: string;
  "aria-labelledby"?: string;
  "aria-describedby"?: string;
  "aria-description"?: string;
  "aria-details"?: string;
  "aria-roledescription"?: string;
  "aria-keyshortcuts"?: string;
  "aria-hidden"?: Said;
  "aria-disabled"?: Said;
  "aria-busy"?: Said;
  "aria-atomic"?: Said;
  "aria-live"?: "off" | "polite" | "assertive";
  /** Which changes are told: `additions`, `removals`, `text`, `all`, with spaces between several. */
  "aria-relevant"?: string;
  "aria-current"?: Said | "page" | "step" | "location" | "date" | "time";
  "aria-expanded"?: Said;
  /** What it opens. `true` means a menu. */
  "aria-haspopup"?: Said | "menu" | "listbox" | "tree" | "grid" | "dialog";
  "aria-controls"?: string;
  "aria-owns"?: string;
  "aria-flowto"?: string;
  "aria-activedescendant"?: string;
  "aria-pressed"?: Said | "mixed";
  "aria-checked"?: Said | "mixed";
  "aria-selected"?: Said;
  "aria-invalid"?: Said | "grammar" | "spelling";
  "aria-errormessage"?: string;
  "aria-required"?: Said;
  "aria-readonly"?: Said;
  "aria-modal"?: Said;
  "aria-multiline"?: Said;
  "aria-multiselectable"?: Said;
  "aria-autocomplete"?: "none" | "inline" | "list" | "both";
  "aria-placeholder"?: string;
  "aria-orientation"?: "horizontal" | "vertical";
  "aria-sort"?: "none" | "ascending" | "descending" | "other";
  "aria-level"?: number;
  "aria-posinset"?: number;
  "aria-setsize"?: number;
  "aria-colcount"?: number;
  "aria-colindex"?: number;
  "aria-colspan"?: number;
  "aria-colindextext"?: string;
  "aria-rowcount"?: number;
  "aria-rowindex"?: number;
  "aria-rowspan"?: number;
  "aria-rowindextext"?: string;
  "aria-valuemin"?: number;
  "aria-valuemax"?: number;
  "aria-valuenow"?: number;
  "aria-valuetext"?: string;
}
