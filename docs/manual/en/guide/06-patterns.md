# Practical Patterns

Because `describe` rebuilds the description cleanly from current state on each invalidation, common
multi-component interfaces take very little code.

## Live-filtered checklist

Place a `SLIT_GUI_B_EDIT` box alongside `All` / `None` / `Clear` buttons at the top, loop over
visible matches inside `describe`, use `slit_gui_fill` to right-align category tags, and toggle
`SLIT_GUI_DISABLED` dynamically on `Clear` and `Apply` based on `query[0]` and selection count.

![Live-filtered checklist with right-aligned tags and dynamic Apply state](../../../../screenshots/comp-filter.png)

## Multi-column service table

Give each cell in a row the exact same fixed `width` (in DIPs) via `slit_gui_put`. Long text such
as `"Candidate Popup Service"` clips cleanly with `...`, `SLIT_GUI_SWATCH` creates high-contrast
status badges (`RUN`, `IDLE`, `STOP`), and shared `(id, index)` identifiers distinguish per-row
`RANGE` bars and `PRESS` buttons.

![Multi-column service dashboard with fixed widths, swatches, and ranges](../../../../screenshots/comp-table.png)

## Multi-tab settings window

Use `SLIT_GUI_TAB` boxes sharing one `group`, then switch on the active tab inside `describe` to
emit only the current page's controls. A bottom footer row keeps `Revert`, `fill`, `Apply`, and
`Cancel` anchored consistently across tabs.

![Multi-tab IME settings panel with bottom action bar](../../../../screenshots/app-settings.png)

## Menu bar with drop-down popup and file editor

A horizontal row of `PRESS` buttons paired with an owned `SLIT_GUI_POPUP` creates a crisp menu bar
without native menu Chrome. Inside `describe_drop`, `slit_gui_fill` pushes shortcut hints (`Ctrl+O`,
`F5`, `>`) to the right edge of the popup while `check` boxes support toggleable view options.

![Five-item menu bar with an anchored drop-down popup over a document viewer](../../../../screenshots/app-manager.png)

## Sizing the static arena (`max_boxes`, `text_units`)

SlitGUI allocates **zero heap memory** after `slit_gui_create` returns (`SLIT_GUI_OK`). Every box
record and string slice emitted by `describe` is copied into a fixed arena sized when the window is
created:

- `max_boxes`: maximum total puts (`put`, `break`, `fill`) per `describe` pass (`0` defaults to
  `128`). Increase this for long scrolling checklists (for example `256` or `512`).
- `text_units`: total UTF-16 code units across all labels in one pass (`0` defaults to `4096`).

If `describe` overflows either limit, `slit_gui_put` / `slit_gui_break` / `slit_gui_fill` returns
`SLIT_GUI_E_FULL`. Size both fields conservatively for your largest dynamic list.
