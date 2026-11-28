/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "xpcAccessible52.h"

#include <iterator>

#include "nsIAccessibleEvent.h"
#include "nsIAccessibleRole.h"
#include "nsString.h"

namespace mozilla {
namespace a11y {

uint32_t ToRole52(uint32_t aRole) {
  switch (aRole) {
    case nsIAccessibleRole153::ROLE_NOTHING:
      return nsIAccessibleRole::ROLE_NOTHING;
    case nsIAccessibleRole153::ROLE_MENUBAR:
      return nsIAccessibleRole::ROLE_MENUBAR;
    case nsIAccessibleRole153::ROLE_SCROLLBAR:
      return nsIAccessibleRole::ROLE_SCROLLBAR;
    case nsIAccessibleRole153::ROLE_ALERT:
      return nsIAccessibleRole::ROLE_ALERT;
    case nsIAccessibleRole153::ROLE_INTERNAL_FRAME:
      return nsIAccessibleRole::ROLE_INTERNAL_FRAME;
    case nsIAccessibleRole153::ROLE_MENUPOPUP:
      return nsIAccessibleRole::ROLE_MENUPOPUP;
    case nsIAccessibleRole153::ROLE_MENUITEM:
      return nsIAccessibleRole::ROLE_MENUITEM;
    case nsIAccessibleRole153::ROLE_TOOLTIP:
      return nsIAccessibleRole::ROLE_TOOLTIP;
    case nsIAccessibleRole153::ROLE_APPLICATION:
      return nsIAccessibleRole::ROLE_APPLICATION;
    case nsIAccessibleRole153::ROLE_DOCUMENT:
      return nsIAccessibleRole::ROLE_DOCUMENT;
    case nsIAccessibleRole153::ROLE_PANE:
      return nsIAccessibleRole::ROLE_PANE;
    case nsIAccessibleRole153::ROLE_DIALOG:
      return nsIAccessibleRole::ROLE_DIALOG;
    case nsIAccessibleRole153::ROLE_GROUPING:
      return nsIAccessibleRole::ROLE_GROUPING;
    case nsIAccessibleRole153::ROLE_SEPARATOR:
      return nsIAccessibleRole::ROLE_SEPARATOR;
    case nsIAccessibleRole153::ROLE_TOOLBAR:
      return nsIAccessibleRole::ROLE_TOOLBAR;
    case nsIAccessibleRole153::ROLE_STATUSBAR:
      return nsIAccessibleRole::ROLE_STATUSBAR;
    case nsIAccessibleRole153::ROLE_TABLE:
      return nsIAccessibleRole::ROLE_TABLE;
    case nsIAccessibleRole153::ROLE_COLUMNHEADER:
      return nsIAccessibleRole::ROLE_COLUMNHEADER;
    case nsIAccessibleRole153::ROLE_ROWHEADER:
      return nsIAccessibleRole::ROLE_ROWHEADER;
    case nsIAccessibleRole153::ROLE_ROW:
      return nsIAccessibleRole::ROLE_ROW;
    case nsIAccessibleRole153::ROLE_CELL:
      return nsIAccessibleRole::ROLE_CELL;
    case nsIAccessibleRole153::ROLE_LINK:
      return nsIAccessibleRole::ROLE_LINK;
    case nsIAccessibleRole153::ROLE_LIST:
      return nsIAccessibleRole::ROLE_LIST;
    case nsIAccessibleRole153::ROLE_LISTITEM:
      return nsIAccessibleRole::ROLE_LISTITEM;
    case nsIAccessibleRole153::ROLE_OUTLINE:
      return nsIAccessibleRole::ROLE_OUTLINE;
    case nsIAccessibleRole153::ROLE_OUTLINEITEM:
      return nsIAccessibleRole::ROLE_OUTLINEITEM;
    case nsIAccessibleRole153::ROLE_PAGETAB:
      return nsIAccessibleRole::ROLE_PAGETAB;
    case nsIAccessibleRole153::ROLE_PROPERTYPAGE:
      return nsIAccessibleRole::ROLE_PROPERTYPAGE;
    case nsIAccessibleRole153::ROLE_GRAPHIC:
      return nsIAccessibleRole::ROLE_GRAPHIC;
    case nsIAccessibleRole153::ROLE_STATICTEXT:
      return nsIAccessibleRole::ROLE_STATICTEXT;
    case nsIAccessibleRole153::ROLE_TEXT_LEAF:
      return nsIAccessibleRole::ROLE_TEXT_LEAF;
    case nsIAccessibleRole153::ROLE_PUSHBUTTON:
      return nsIAccessibleRole::ROLE_PUSHBUTTON;
    case nsIAccessibleRole153::ROLE_CHECKBUTTON:
      return nsIAccessibleRole::ROLE_CHECKBUTTON;
    case nsIAccessibleRole153::ROLE_RADIOBUTTON:
      return nsIAccessibleRole::ROLE_RADIOBUTTON;
    case nsIAccessibleRole153::ROLE_COMBOBOX:
      return nsIAccessibleRole::ROLE_COMBOBOX;
    case nsIAccessibleRole153::ROLE_PROGRESSBAR:
      return nsIAccessibleRole::ROLE_PROGRESSBAR;
    case nsIAccessibleRole153::ROLE_SLIDER:
      return nsIAccessibleRole::ROLE_SLIDER;
    case nsIAccessibleRole153::ROLE_SPINBUTTON:
      return nsIAccessibleRole::ROLE_SPINBUTTON;
    case nsIAccessibleRole153::ROLE_DIAGRAM:
      return nsIAccessibleRole::ROLE_DIAGRAM;
    case nsIAccessibleRole153::ROLE_ANIMATION:
      return nsIAccessibleRole::ROLE_ANIMATION;
    case nsIAccessibleRole153::ROLE_BUTTONDROPDOWN:
      return nsIAccessibleRole::ROLE_BUTTONDROPDOWN;
    case nsIAccessibleRole153::ROLE_BUTTONMENU:
      return nsIAccessibleRole::ROLE_BUTTONMENU;
    case nsIAccessibleRole153::ROLE_WHITESPACE:
      return nsIAccessibleRole::ROLE_WHITESPACE;
    case nsIAccessibleRole153::ROLE_PAGETABLIST:
      return nsIAccessibleRole::ROLE_PAGETABLIST;
    case nsIAccessibleRole153::ROLE_CANVAS:
      return nsIAccessibleRole::ROLE_CANVAS;
    case nsIAccessibleRole153::ROLE_CHECK_MENU_ITEM:
      return nsIAccessibleRole::ROLE_CHECK_MENU_ITEM;
    case nsIAccessibleRole153::ROLE_DATE_EDITOR:
      return nsIAccessibleRole::ROLE_DATE_EDITOR;
    case nsIAccessibleRole153::ROLE_CHROME_WINDOW:
      return nsIAccessibleRole::ROLE_CHROME_WINDOW;
    case nsIAccessibleRole153::ROLE_LABEL:
      return nsIAccessibleRole::ROLE_LABEL;
    case nsIAccessibleRole153::ROLE_PASSWORD_TEXT:
      return nsIAccessibleRole::ROLE_PASSWORD_TEXT;
    case nsIAccessibleRole153::ROLE_RADIO_MENU_ITEM:
      return nsIAccessibleRole::ROLE_RADIO_MENU_ITEM;
    case nsIAccessibleRole153::ROLE_TEXT_CONTAINER:
      return nsIAccessibleRole::ROLE_TEXT_CONTAINER;
    case nsIAccessibleRole153::ROLE_TOGGLE_BUTTON:
      return nsIAccessibleRole::ROLE_TOGGLE_BUTTON;
    case nsIAccessibleRole153::ROLE_TREE_TABLE:
      return nsIAccessibleRole::ROLE_TREE_TABLE;
    case nsIAccessibleRole153::ROLE_PARAGRAPH:
      return nsIAccessibleRole::ROLE_PARAGRAPH;
    case nsIAccessibleRole153::ROLE_ENTRY:
      return nsIAccessibleRole::ROLE_ENTRY;
    case nsIAccessibleRole153::ROLE_CAPTION:
      return nsIAccessibleRole::ROLE_CAPTION;
    case nsIAccessibleRole153::ROLE_NON_NATIVE_DOCUMENT:
      return nsIAccessibleRole::ROLE_DOCUMENT;
    case nsIAccessibleRole153::ROLE_HEADING:
      return nsIAccessibleRole::ROLE_HEADING;
    case nsIAccessibleRole153::ROLE_SECTION:
      return nsIAccessibleRole::ROLE_SECTION;
    case nsIAccessibleRole153::ROLE_FORM:
      return nsIAccessibleRole::ROLE_FORM;
    case nsIAccessibleRole153::ROLE_APP_ROOT:
      return nsIAccessibleRole::ROLE_APP_ROOT;
    case nsIAccessibleRole153::ROLE_PARENT_MENUITEM:
      return nsIAccessibleRole::ROLE_PARENT_MENUITEM;
    case nsIAccessibleRole153::ROLE_COMBOBOX_LIST:
      return nsIAccessibleRole::ROLE_COMBOBOX_LIST;
    case nsIAccessibleRole153::ROLE_COMBOBOX_OPTION:
      return nsIAccessibleRole::ROLE_COMBOBOX_OPTION;
    case nsIAccessibleRole153::ROLE_IMAGE_MAP:
      return nsIAccessibleRole::ROLE_IMAGE_MAP;
    case nsIAccessibleRole153::ROLE_OPTION:
      return nsIAccessibleRole::ROLE_OPTION;
    case nsIAccessibleRole153::ROLE_RICH_OPTION:
      return nsIAccessibleRole::ROLE_RICH_OPTION;
    case nsIAccessibleRole153::ROLE_LISTBOX:
      return nsIAccessibleRole::ROLE_LISTBOX;
    case nsIAccessibleRole153::ROLE_FLAT_EQUATION:
      return nsIAccessibleRole::ROLE_FLAT_EQUATION;
    case nsIAccessibleRole153::ROLE_GRID_CELL:
      return nsIAccessibleRole::ROLE_GRID_CELL;
    case nsIAccessibleRole153::ROLE_NOTE:
      return nsIAccessibleRole::ROLE_NOTE;
    case nsIAccessibleRole153::ROLE_FIGURE:
      return nsIAccessibleRole::ROLE_FIGURE;
    case nsIAccessibleRole153::ROLE_CHECK_RICH_OPTION:
      return nsIAccessibleRole::ROLE_CHECK_RICH_OPTION;
    case nsIAccessibleRole153::ROLE_DEFINITION_LIST:
      return nsIAccessibleRole::ROLE_DEFINITION_LIST;
    case nsIAccessibleRole153::ROLE_TERM:
      return nsIAccessibleRole::ROLE_TERM;
    case nsIAccessibleRole153::ROLE_DEFINITION:
      return nsIAccessibleRole::ROLE_DEFINITION;
    case nsIAccessibleRole153::ROLE_KEY:
      return nsIAccessibleRole::ROLE_KEY;
    case nsIAccessibleRole153::ROLE_SWITCH:
      return nsIAccessibleRole::ROLE_SWITCH;
    case nsIAccessibleRole153::ROLE_MATHML_MATH:
      return nsIAccessibleRole::ROLE_MATHML_MATH;
    case nsIAccessibleRole153::ROLE_MATHML_IDENTIFIER:
      return nsIAccessibleRole::ROLE_MATHML_IDENTIFIER;
    case nsIAccessibleRole153::ROLE_MATHML_NUMBER:
      return nsIAccessibleRole::ROLE_MATHML_NUMBER;
    case nsIAccessibleRole153::ROLE_MATHML_OPERATOR:
      return nsIAccessibleRole::ROLE_MATHML_OPERATOR;
    case nsIAccessibleRole153::ROLE_MATHML_TEXT:
      return nsIAccessibleRole::ROLE_MATHML_TEXT;
    case nsIAccessibleRole153::ROLE_MATHML_STRING_LITERAL:
      return nsIAccessibleRole::ROLE_MATHML_STRING_LITERAL;
    case nsIAccessibleRole153::ROLE_MATHML_GLYPH:
      return nsIAccessibleRole::ROLE_MATHML_GLYPH;
    case nsIAccessibleRole153::ROLE_MATHML_ROW:
      return nsIAccessibleRole::ROLE_MATHML_ROW;
    case nsIAccessibleRole153::ROLE_MATHML_FRACTION:
      return nsIAccessibleRole::ROLE_MATHML_FRACTION;
    case nsIAccessibleRole153::ROLE_MATHML_SQUARE_ROOT:
      return nsIAccessibleRole::ROLE_MATHML_SQUARE_ROOT;
    case nsIAccessibleRole153::ROLE_MATHML_ROOT:
      return nsIAccessibleRole::ROLE_MATHML_ROOT;
    case nsIAccessibleRole153::ROLE_MATHML_ENCLOSED:
      return nsIAccessibleRole::ROLE_MATHML_ENCLOSED;
    case nsIAccessibleRole153::ROLE_MATHML_STYLE:
      return nsIAccessibleRole::ROLE_MATHML_STYLE;
    case nsIAccessibleRole153::ROLE_MATHML_SUB:
      return nsIAccessibleRole::ROLE_MATHML_SUB;
    case nsIAccessibleRole153::ROLE_MATHML_SUP:
      return nsIAccessibleRole::ROLE_MATHML_SUP;
    case nsIAccessibleRole153::ROLE_MATHML_SUB_SUP:
      return nsIAccessibleRole::ROLE_MATHML_SUB_SUP;
    case nsIAccessibleRole153::ROLE_MATHML_UNDER:
      return nsIAccessibleRole::ROLE_MATHML_UNDER;
    case nsIAccessibleRole153::ROLE_MATHML_OVER:
      return nsIAccessibleRole::ROLE_MATHML_OVER;
    case nsIAccessibleRole153::ROLE_MATHML_UNDER_OVER:
      return nsIAccessibleRole::ROLE_MATHML_UNDER_OVER;
    case nsIAccessibleRole153::ROLE_MATHML_MULTISCRIPTS:
      return nsIAccessibleRole::ROLE_MATHML_MULTISCRIPTS;
    case nsIAccessibleRole153::ROLE_MATHML_TABLE:
      return nsIAccessibleRole::ROLE_MATHML_TABLE;
    case nsIAccessibleRole153::ROLE_MATHML_LABELED_ROW:
      return nsIAccessibleRole::ROLE_MATHML_LABELED_ROW;
    case nsIAccessibleRole153::ROLE_MATHML_TABLE_ROW:
      return nsIAccessibleRole::ROLE_MATHML_TABLE_ROW;
    case nsIAccessibleRole153::ROLE_MATHML_CELL:
      return nsIAccessibleRole::ROLE_MATHML_CELL;
    case nsIAccessibleRole153::ROLE_MATHML_ACTION:
      return nsIAccessibleRole::ROLE_MATHML_ACTION;
    case nsIAccessibleRole153::ROLE_MATHML_ERROR:
      return nsIAccessibleRole::ROLE_MATHML_ERROR;
    case nsIAccessibleRole153::ROLE_MATHML_STACK:
      return nsIAccessibleRole::ROLE_MATHML_STACK;
    case nsIAccessibleRole153::ROLE_MATHML_LONG_DIVISION:
      return nsIAccessibleRole::ROLE_MATHML_LONG_DIVISION;
    case nsIAccessibleRole153::ROLE_MATHML_STACK_GROUP:
      return nsIAccessibleRole::ROLE_MATHML_STACK_GROUP;
    case nsIAccessibleRole153::ROLE_MATHML_STACK_ROW:
      return nsIAccessibleRole::ROLE_MATHML_STACK_ROW;
    case nsIAccessibleRole153::ROLE_MATHML_STACK_CARRIES:
      return nsIAccessibleRole::ROLE_MATHML_STACK_CARRIES;
    case nsIAccessibleRole153::ROLE_MATHML_STACK_CARRY:
      return nsIAccessibleRole::ROLE_MATHML_STACK_CARRY;
    case nsIAccessibleRole153::ROLE_MATHML_STACK_LINE:
      return nsIAccessibleRole::ROLE_MATHML_STACK_LINE;
    case nsIAccessibleRole153::ROLE_RADIO_GROUP:
      return nsIAccessibleRole::ROLE_RADIO_GROUP;
    case nsIAccessibleRole153::ROLE_TEXT:
      return nsIAccessibleRole::ROLE_TEXT;
    case nsIAccessibleRole153::ROLE_DETAILS:
      return nsIAccessibleRole::ROLE_DETAILS;
    case nsIAccessibleRole153::ROLE_SUMMARY:
      return nsIAccessibleRole::ROLE_SUMMARY;
    case nsIAccessibleRole153::ROLE_LANDMARK:
      return nsIAccessibleRole::ROLE_SECTION;
    case nsIAccessibleRole153::ROLE_NAVIGATION:
      return nsIAccessibleRole::ROLE_SECTION;
    case nsIAccessibleRole153::ROLE_FOOTNOTE:
      return nsIAccessibleRole::ROLE_SECTION;
    case nsIAccessibleRole153::ROLE_ARTICLE:
      return nsIAccessibleRole::ROLE_DOCUMENT;
    case nsIAccessibleRole153::ROLE_REGION:
      return nsIAccessibleRole::ROLE_PANE;
    case nsIAccessibleRole153::ROLE_EDITCOMBOBOX:
      return nsIAccessibleRole::ROLE_COMBOBOX;
    case nsIAccessibleRole153::ROLE_BLOCKQUOTE:
      return nsIAccessibleRole::ROLE_SECTION;
    case nsIAccessibleRole153::ROLE_CONTENT_DELETION:
      return nsIAccessibleRole::ROLE_TEXT_CONTAINER;
    case nsIAccessibleRole153::ROLE_CONTENT_INSERTION:
      return nsIAccessibleRole::ROLE_TEXT_CONTAINER;
    case nsIAccessibleRole153::ROLE_FORM_LANDMARK:
      return nsIAccessibleRole::ROLE_FORM;
    case nsIAccessibleRole153::ROLE_MARK:
      return nsIAccessibleRole::ROLE_TEXT_CONTAINER;
    case nsIAccessibleRole153::ROLE_SUGGESTION:
      return nsIAccessibleRole::ROLE_SECTION;
    case nsIAccessibleRole153::ROLE_COMMENT:
      return nsIAccessibleRole::ROLE_SECTION;
    case nsIAccessibleRole153::ROLE_CODE:
      return nsIAccessibleRole::ROLE_TEXT_CONTAINER;
    case nsIAccessibleRole153::ROLE_TIME_EDITOR:
      return nsIAccessibleRole::ROLE_ENTRY;
    case nsIAccessibleRole153::ROLE_LISTITEM_MARKER:
      return nsIAccessibleRole::ROLE_STATICTEXT;
    case nsIAccessibleRole153::ROLE_METER:
      return nsIAccessibleRole::ROLE_PROGRESSBAR;
    case nsIAccessibleRole153::ROLE_SUBSCRIPT:
      return nsIAccessibleRole::ROLE_TEXT_CONTAINER;
    case nsIAccessibleRole153::ROLE_SUPERSCRIPT:
      return nsIAccessibleRole::ROLE_TEXT_CONTAINER;
    case nsIAccessibleRole153::ROLE_EMPHASIS:
      return nsIAccessibleRole::ROLE_TEXT_CONTAINER;
    case nsIAccessibleRole153::ROLE_STRONG:
      return nsIAccessibleRole::ROLE_TEXT_CONTAINER;
    case nsIAccessibleRole153::ROLE_TIME:
      return nsIAccessibleRole::ROLE_TEXT_CONTAINER;
    case nsIAccessibleRole153::ROLE_GRID:
      return nsIAccessibleRole::ROLE_TABLE;
    case nsIAccessibleRole153::ROLE_ROWGROUP:
      return nsIAccessibleRole::ROLE_GROUPING;
    case nsIAccessibleRole153::ROLE_SEARCHBOX:
      return nsIAccessibleRole::ROLE_ENTRY;
    default:
      return nsIAccessibleRole::ROLE_NOTHING;
  }
}

uint32_t ToEventType52(uint32_t aEventType) {
  switch (aEventType) {
    case nsIAccessibleEvent::EVENT_SHOW:
      return nsIAccessibleEvent52::EVENT_SHOW;
    case nsIAccessibleEvent::EVENT_HIDE:
      return nsIAccessibleEvent52::EVENT_HIDE;
    case nsIAccessibleEvent::EVENT_REORDER:
      return nsIAccessibleEvent52::EVENT_REORDER;
    case nsIAccessibleEvent::EVENT_FOCUS:
      return nsIAccessibleEvent52::EVENT_FOCUS;
    case nsIAccessibleEvent::EVENT_STATE_CHANGE:
      return nsIAccessibleEvent52::EVENT_STATE_CHANGE;
    case nsIAccessibleEvent::EVENT_NAME_CHANGE:
      return nsIAccessibleEvent52::EVENT_NAME_CHANGE;
    case nsIAccessibleEvent::EVENT_DESCRIPTION_CHANGE:
      return nsIAccessibleEvent52::EVENT_DESCRIPTION_CHANGE;
    case nsIAccessibleEvent::EVENT_VALUE_CHANGE:
      return nsIAccessibleEvent52::EVENT_VALUE_CHANGE;
    case nsIAccessibleEvent::EVENT_SELECTION:
      return nsIAccessibleEvent52::EVENT_SELECTION;
    case nsIAccessibleEvent::EVENT_SELECTION_ADD:
      return nsIAccessibleEvent52::EVENT_SELECTION_ADD;
    case nsIAccessibleEvent::EVENT_SELECTION_REMOVE:
      return nsIAccessibleEvent52::EVENT_SELECTION_REMOVE;
    case nsIAccessibleEvent::EVENT_SELECTION_WITHIN:
      return nsIAccessibleEvent52::EVENT_SELECTION_WITHIN;
    case nsIAccessibleEvent::EVENT_ALERT:
      return nsIAccessibleEvent52::EVENT_ALERT;
    case nsIAccessibleEvent::EVENT_MENU_START:
      return nsIAccessibleEvent52::EVENT_MENU_START;
    case nsIAccessibleEvent::EVENT_MENU_END:
      return nsIAccessibleEvent52::EVENT_MENU_END;
    case nsIAccessibleEvent::EVENT_MENUPOPUP_START:
      return nsIAccessibleEvent52::EVENT_MENUPOPUP_START;
    case nsIAccessibleEvent::EVENT_MENUPOPUP_END:
      return nsIAccessibleEvent52::EVENT_MENUPOPUP_END;
    case nsIAccessibleEvent::EVENT_DRAGDROP_START:
      return nsIAccessibleEvent52::EVENT_DRAGDROP_START;
    case nsIAccessibleEvent::EVENT_SCROLLING_START:
      return nsIAccessibleEvent52::EVENT_SCROLLING_START;
    case nsIAccessibleEvent::EVENT_SCROLLING_END:
      return nsIAccessibleEvent52::EVENT_SCROLLING_END;
    case nsIAccessibleEvent::EVENT_DOCUMENT_LOAD_COMPLETE:
      return nsIAccessibleEvent52::EVENT_DOCUMENT_LOAD_COMPLETE;
    case nsIAccessibleEvent::EVENT_DOCUMENT_RELOAD:
      return nsIAccessibleEvent52::EVENT_DOCUMENT_RELOAD;
    case nsIAccessibleEvent::EVENT_DOCUMENT_LOAD_STOPPED:
      return nsIAccessibleEvent52::EVENT_DOCUMENT_LOAD_STOPPED;
    case nsIAccessibleEvent::EVENT_TEXT_ATTRIBUTE_CHANGED:
      return nsIAccessibleEvent52::EVENT_TEXT_ATTRIBUTE_CHANGED;
    case nsIAccessibleEvent::EVENT_TEXT_CARET_MOVED:
      return nsIAccessibleEvent52::EVENT_TEXT_CARET_MOVED;
    case nsIAccessibleEvent::EVENT_TEXT_INSERTED:
      return nsIAccessibleEvent52::EVENT_TEXT_INSERTED;
    case nsIAccessibleEvent::EVENT_TEXT_REMOVED:
      return nsIAccessibleEvent52::EVENT_TEXT_REMOVED;
    case nsIAccessibleEvent::EVENT_TEXT_SELECTION_CHANGED:
      return nsIAccessibleEvent52::EVENT_TEXT_SELECTION_CHANGED;
    case nsIAccessibleEvent::EVENT_WINDOW_ACTIVATE:
      return nsIAccessibleEvent52::EVENT_WINDOW_ACTIVATE;
    case nsIAccessibleEvent::EVENT_WINDOW_DEACTIVATE:
      return nsIAccessibleEvent52::EVENT_WINDOW_DEACTIVATE;
    case nsIAccessibleEvent::EVENT_WINDOW_MAXIMIZE:
      return nsIAccessibleEvent52::EVENT_WINDOW_MAXIMIZE;
    case nsIAccessibleEvent::EVENT_WINDOW_MINIMIZE:
      return nsIAccessibleEvent52::EVENT_WINDOW_MINIMIZE;
    case nsIAccessibleEvent::EVENT_WINDOW_RESTORE:
      return nsIAccessibleEvent52::EVENT_WINDOW_RESTORE;
    case nsIAccessibleEvent::EVENT_OBJECT_ATTRIBUTE_CHANGED:
      return nsIAccessibleEvent52::EVENT_OBJECT_ATTRIBUTE_CHANGED;
    case nsIAccessibleEvent::EVENT_TEXT_VALUE_CHANGE:
      return nsIAccessibleEvent52::EVENT_TEXT_VALUE_CHANGE;
    case kEventVirtualCursorChanged153:
      return nsIAccessibleEvent52::EVENT_VIRTUALCURSOR_CHANGED;
    default:
      return 0;
  }
}

void GetStringRole52(uint32_t aRole52, nsAString& aString) {
  static const char kRoleNames52[][32] = {
    "nothing",
    "titlebar",
    "menubar",
    "scrollbar",
    "grip",
    "sound",
    "cursor",
    "caret",
    "alert",
    "window",
    "internal frame",
    "menupopup",
    "menuitem",
    "tooltip",
    "application",
    "document",
    "pane",
    "chart",
    "dialog",
    "border",
    "grouping",
    "separator",
    "toolbar",
    "statusbar",
    "table",
    "columnheader",
    "rowheader",
    "column",
    "row",
    "cell",
    "link",
    "helpballoon",
    "character",
    "list",
    "listitem",
    "outline",
    "outlineitem",
    "pagetab",
    "propertypage",
    "indicator",
    "graphic",
    "statictext",
    "text leaf",
    "pushbutton",
    "checkbutton",
    "radiobutton",
    "combobox",
    "droplist",
    "progressbar",
    "dial",
    "hotkeyfield",
    "slider",
    "spinbutton",
    "diagram",
    "animation",
    "equation",
    "buttondropdown",
    "buttonmenu",
    "buttondropdowngrid",
    "whitespace",
    "pagetablist",
    "clock",
    "splitbutton",
    "ipaddress",
    "accel label",
    "arrow",
    "canvas",
    "check menu item",
    "color chooser",
    "date editor",
    "desktop icon",
    "desktop frame",
    "directory pane",
    "file chooser",
    "font chooser",
    "chrome window",
    "glass pane",
    "html container",
    "icon",
    "label",
    "layered pane",
    "option pane",
    "password text",
    "popup menu",
    "radio menu item",
    "root pane",
    "scroll pane",
    "split pane",
    "table column header",
    "table row header",
    "tear off menu item",
    "terminal",
    "text container",
    "toggle button",
    "tree table",
    "viewport",
    "header",
    "footer",
    "paragraph",
    "ruler",
    "autocomplete",
    "editbar",
    "entry",
    "caption",
    "document frame",
    "heading",
    "page",
    "section",
    "redundant object",
    "form",
    "ime",
    "app root",
    "parent menuitem",
    "calendar",
    "combobox list",
    "combobox option",
    "image map",
    "listbox option",
    "listbox rich option",
    "listbox",
    "flat equation",
    "gridcell",
    "embedded object",
    "note",
    "figure",
    "check rich option",
    "definitionlist",
    "term",
    "definition",
    "key",
    "switch",
    "math",
    "mathml identifier",
    "mathml number",
    "mathml operator",
    "mathml text",
    "mathml string literal",
    "mathml glyph",
    "mathml row",
    "mathml fraction",
    "mathml square root",
    "mathml root",
    "mathml fenced",
    "mathml enclosed",
    "mathml style",
    "mathml sub",
    "mathml sup",
    "mathml sub sup",
    "mathml under",
    "mathml over",
    "mathml under over",
    "mathml multiscripts",
    "mathml table",
    "mathml labeled row",
    "mathml table row",
    "mathml cell",
    "mathml action",
    "mathml error",
    "mathml stack",
    "mathml long division",
    "mathml stack group",
    "mathml stack row",
    "mathml stack carries",
    "mathml stack carry",
    "mathml stack line",
    "grouping",
    "text",
    "details",
    "summary",
  };
  static_assert(std::size(kRoleNames52) == nsIAccessibleRole::ROLE_SUMMARY + 1);

  if (aRole52 >= std::size(kRoleNames52)) {
    aString.AssignLiteral("unknown");
    return;
  }
  CopyUTF8toUTF16(nsDependentCString(kRoleNames52[aRole52]), aString);
}

void GetStringEventType52(uint32_t aEventType52, nsAString& aString) {
  static const char kEventTypeNames52[][40] = {
    "unknown",
    "show",
    "hide",
    "reorder",
    "active decendent change",
    "focus",
    "state change",
    "location change",
    "name changed",
    "description change",
    "value change",
    "help change",
    "default action change",
    "action change",
    "accelerator change",
    "selection",
    "selection add",
    "selection remove",
    "selection within",
    "alert",
    "foreground",
    "menu start",
    "menu end",
    "menupopup start",
    "menupopup end",
    "capture start",
    "capture end",
    "movesize start",
    "movesize end",
    "contexthelp start",
    "contexthelp end",
    "dragdrop start",
    "dragdrop end",
    "dialog start",
    "dialog end",
    "scrolling start",
    "scrolling end",
    "minimize start",
    "minimize end",
    "document load complete",
    "document reload",
    "document load stopped",
    "document attributes changed",
    "document content changed",
    "property changed",
    "page changed",
    "text attribute changed",
    "text caret moved",
    "text changed",
    "text inserted",
    "text removed",
    "text updated",
    "text selection changed",
    "visible data changed",
    "text column changed",
    "section changed",
    "table caption changed",
    "table model changed",
    "table summary changed",
    "table row description changed",
    "table row header changed",
    "table row insert",
    "table row delete",
    "table row reorder",
    "table column description changed",
    "table column header changed",
    "table column insert",
    "table column delete",
    "table column reorder",
    "window activate",
    "window create",
    "window deactivate",
    "window destroy",
    "window maximize",
    "window minimize",
    "window resize",
    "window restore",
    "hyperlink end index changed",
    "hyperlink number of anchors changed",
    "hyperlink selected link changed",
    "hypertext link activated",
    "hypertext link selected",
    "hyperlink start index changed",
    "hypertext changed",
    "hypertext links count changed",
    "object attribute changed",
    "virtual cursor changed",
    "text value change",
  };
  static_assert(std::size(kEventTypeNames52) ==
                nsIAccessibleEvent52::EVENT_LAST_ENTRY);

  if (aEventType52 >= std::size(kEventTypeNames52)) {
    aString.AssignLiteral("unknown");
    return;
  }
  CopyUTF8toUTF16(nsDependentCString(kEventTypeNames52[aEventType52]),
                  aString);
}

}  // namespace a11y
}  // namespace mozilla
