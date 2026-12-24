# Menus and dialogs: the toolkit

Read from the machine code. Points marked **[live]** were seen in the running game.

All menus use one small toolkit in segment `4f19`: the options menus, the shop, the player setup, the Tank Control Panel, the sell dialog and others. The game code only describes a dialog. The toolkit draws it, reads keys and mouse, and calls the game back.

## Life of a dialog

1. `dialog_create` (`4f19:00e2`) makes an empty dialog.
2. One `dialog_add_...` call per widget. Each returns the widget's index: 0, 1, 2 and so on.
3. Layout helpers set the size and positions.
4. `dialog_run` (`4f19:045d`) draws the dialog and handles input until it closes.
5. The caller reads the results directly from the widget records.
6. `dialog_destroy` (`4f19:024c`) frees everything.

The toolkit has no OK/Cancel logic of its own. Changed values stay in the widget records however the dialog closes. The caller decides what to do with them. The options menus compare each value with the setting and copy it if it differs, so Esc also keeps the changes there.

## The dialog record

Size 0x14c bytes. Coordinates of the dialog are screen pixels.

| Offset | Meaning |
|---|---|
| 0, 2, 4, 6 | Left, top, right, bottom |
| 8 | Number of widgets |
| 0x0a | 1: Esc and clicks outside do not close it |
| 0x0c | 1: cannot be moved with the mouse |
| 0x0e | 1: draw frame and background (default) |
| 0x10 | Saved screen under the dialog |
| 0x14 | Callback: draw extra things |
| 0x18 | Callback: after every action |
| 0x1c | Callback: called all the time while waiting |
| 0x20 | Pointers to the widgets, room for 50 |
| 0xe8 | One flag per widget: 1 = borrowed from another dialog, do not free |

The add functions do not check the limit of 50.

## The widget record

Size 0x5a bytes. Coordinates are relative to the dialog. All pointers are far pointers.

| Offset | Meaning |
|---|---|
| 0 | Type, see below |
| 2 | Enabled; result of the callback at 4 |
| 4 | Callback: is the widget enabled? |
| 8 | Callback: is this key allowed? (types 4 and 10) |
| 0x0c | Hotkey |
| 0x0e | Value: on/off, index of the choice, maximum text length, scan code, target widget, or a number for the callback |
| 0x12 | Label (own copy) |
| 0x16 | Text of a text field |
| 0x1a | List of strings (types 3 and 8) |
| 0x1e | Slider stops or radio positions |
| 0x22 | Hotkeys of the radio options |
| 0x26 | Spinner: value (double) |
| 0x2e, 0x36, 0x3e | Spinner: minimum, maximum, step (doubles). Types 3, 6 and 8 keep their number of entries at 0x36 |
| 0x46 | Spinner: decimals |
| 0x48, 0x4a, 0x4c, 0x4e | Left, top, right, bottom |
| 0x50 | x position of the value, after the label |
| 0x52 | Callback: action |
| 0x56 | Callback: click area |

## Widget types

| Type | Widget | Added by | On hotkey or click |
|---|---|---|---|
| 0 | Label | `4f19:2577`, `4f19:26c2` | Calls its action, if it has one |
| 1 | Button | `4f19:2a9b` | Draws itself pressed, calls its action |
| 2 | Spinner (number) | `4f19:2cd1` | One step up or down |
| 3 | Choice (list of strings) | `4f19:34ff` | Next or previous string |
| 4 | Text field | `4f19:30be` | Opens the line editor |
| 5 | Checkbox | `4f19:2f39` | Switches on or off |
| 6 | Slider | `4f19:3dfa` | Key: next enabled stop. Mouse: drag the knob |
| 7 | Click area (invisible) | `4f19:298b` | Mouse only; the callback gets the position |
| 8 | Radio group | `4f19:3a81` | Selects one option |
| 9 | Key binding (invisible) | `4f19:2862` | Key only; see "Hotkeys" |
| 10 | Key field | `4f19:333b` | Waits for one key and stores its scan code |

Types 6, 8 and 10 are not in the options menus. The slider is used in the shop, the Tank Control Panel and the player setup. Types 8 and 10 are used only in the player setup, where type 10 records the six keys for simultaneous play.

## Drawing

`dialog_open` (`4f19:17da`) works in this order: save the screen, draw the frame, ask each widget if it is enabled and draw it, call the draw callback.

`dialog_run` has a mode argument. With 1, the screen under the dialog is saved and put back at the end. With 0, neither happens. The shop uses 0.

| Variable | Use |
|---|---|
| `5f38:ef28` | Background; also used to erase text |
| `5f38:ef22` | Text (black) |
| `5f38:ef24` | Text of disabled widgets |
| `5f38:ef2e`, `ef26`, `ef30`, `ef32` | Top, left, right and bottom edge of the frame. Swapped around, they give the pressed look |
| `5f38:ef20` | Caret; it blinks by changing this palette entry |

`dialog_update_enabled` (`4f19:37bc`) asks all "enabled" callbacks again and redraws only what changed. Game code calls it when an action can change what is possible.

`dialog_dim_others` (`4f19:5260`) greys the other buttons and spinners while a sub-menu is open. Other widget types are not greyed.

## The input loop

Each pass of the loop in `4f19:045d`:

1. Call the idle callback. If it returns non-zero, the dialog closes.
2. If the global stop variable `5f38:50f6` is set, close.
3. Move the mouse pointer.
4. Read one key, upper case turned to lower case. A key set with `dialog_push_key` (`4f19:4d6a`) comes first.
5. Without a key, look at the mouse or joystick buttons.
6. Find the widget. Disabled widgets are skipped. The first match wins.
7. Do the action, then wait until the keyboard is empty and the buttons are released. So holding a mouse button gives only one step.
8. Call the after-action callback. If it returns non-zero, the dialog closes.

### Input

| Input | Effect |
|---|---|
| Hotkey | Uses the widget; spinners and choices go forward |
| Alt + hotkey | Spinners and choices go back |
| Left button | Uses the widget; spinners and choices go **back** |
| Right button | Uses the widget; spinners and choices go **forward** |
| Esc, click outside | Closes the dialog, unless switched off at 0x0a |
| Mouse button on the left 12 pixels | Moves the dialog, unless switched off at 0x0c |

The manual contradicts itself about the buttons. "Brief Summary of On-screen Controls" says the left button counts up. The text for the power control says the right button does. The code tests bit 0 of the mouse state, which is the left button, and counts down (`4f19:0672`).

Spinners and choices wrap around. A spinner step that passes the maximum gives the minimum, and the other way round.

Arrow keys do not move between widgets. There is no focus. The sell dialog (`40f5:0350`) binds the up and down arrows itself.

### The text editor (`4f19:43c2`)

| Input | Effect |
|---|---|
| Allowed key | Added at the end; a beep if the text is full |
| Backspace | Deletes the last character |
| Enter | Accepts |
| Left button | Accepts |
| Right button, Esc | Cancels, the old text comes back |

The editor starts with an empty line, not with the old text. Accepting an empty line also brings the old text back. The limit is 99 characters.

The manual says that a click anywhere is the same as Enter. For the right button this is wrong (`4f19:4475`).

### Key fields (`4f19:4fcb`)

The box blinks until a key is pressed. The next key field then opens at once, so one click asks for all six keys. A mouse click stops this and keeps the old key. Esc is not special here. The filter of the player setup (`3014:0c11`) refuses keys that are already taken.

### Sliders (`4f19:3ffd`)

The knob follows the pointer while the button is held. On release it moves to the nearest enabled stop. The list at 0x1e holds the x positions of all stops and then one flag per stop, 1 = enabled.

## Hotkeys

A `~` in a label marks the next character as hotkey: `S~hooter` reacts to H.

- `label_hotkey` (`4f19:2535`) finds the first `~`. A table at `5f38:6ee8` turns the character into lower case and removes accents.
- **A label without `~` gets the space bar as hotkey.** Plain labels made by `4f19:2577` get none.
- The text routine (`5589:0684`) does not print the `~`. It draws the hotkey in the highlight colour, but only in normal text. That is why grey entries show no highlighted letter.
- Each radio option has its own `~`. A click on an option is turned into its hotkey first. So two options of one group must not share a hotkey.
- In texts, `@` followed by a character draws that character as a small framed key.

A key binding (type 9) handles keys without a label. If its value is 0 or more, it is the index of another widget, and the key works like that widget. This is how Enter presses the "Done" button. If the value is negative, the binding's own action is called and can read the value to see which key it was.

## Callbacks

| Callback | Arguments | Result |
|---|---|---|
| Enabled | none | 0 = disabled |
| Key filter | key | 0 = refused |
| Action | dialog, widget index | Non-zero closes the dialog |
| Click area | dialog, x, y (relative) | Non-zero closes the dialog |
| After action | dialog | Non-zero closes the dialog |
| Idle | none | Non-zero closes the dialog |
| Draw | dialog | not used |

A button is drawn again in its normal state after its action. If the action returns 2, it is not.

Two small stock functions are used everywhere: `4f19:17d0` returns 1 and means "always enabled". `4f19:5c8d` returns 1 and means "close the dialog".

## Two dialogs that take turns

A callback can call `dialog_switch_to` (`4f19:466b`) or `dialog_switch_to_redraw` (`4f19:467d`). The running loop then goes on with the other dialog. The saved background moves along. The player setup uses this for its human and computer versions, and the player/team screen in `3cc4` for its two pages.

`dialog_borrow_widget` (`4f19:4695`) puts one widget into two dialogs, so both share its value.

## Layout helpers

| Address | Effect |
|---|---|
| `4f19:36db` | Dialog size = widgets plus margin |
| `4f19:019c` | Centre the dialog on the screen or in the field |
| `4f19:2c62`, `4f19:3d91` | Centre one widget |
| `4f19:4808` | Spread several widgets evenly |
| `4f19:381d`, `38a0`, `39b5` | Line up text fields, checkboxes and buttons |
