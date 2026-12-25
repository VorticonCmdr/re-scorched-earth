# tank_control_panel (27a8:0930) — reconstruction roadmap

Length 0x515 (1301 B), last-but-four in segment 27a8 (next: toggle_contact_trigger 0e45).
**Plain C** (no `0:0x2d25` / `ss:[0x14]` → not C++). Prologue `enter 0x18; push si; push di`
(stack check). Uses PATTERNS **pattern 15** (a separate far-ptr var per field store).
DGROUP offsets are masked by cmpfn, so global *names* below are interpretive; only the
access shape (array index, stride, field offset) and call arg order must match.

## Locals (enter 0x18 = 24 B, declaration order by slot)
- `win`      [bp-2/-4]   `struct cp_win far *`  (tk_open result)
- `label1`   [bp-6]      int   (defense-panel name label)
- `label2`   [bp-8]      int   (defense-panel 2nd label)
- `w_a`      [bp-0xa/-0xc]  cp_win far*  (pattern-15: on_draw store)
- `w_b`      [bp-0xe/-0x10] cp_win far*  (pattern-15: f0c store)
- `w_c`      [bp-0x12/-0x14] cp_win far* (pattern-15: on_change store)
- `s`        [bp-0x16/-0x18] char far*   (edit text ptr → atol)
- loop vars `w`→di, `j`→si inside the init block.

## Body, in address order
```
0941  g_shield_anim[1c18] = 1;
0947  if (g_panel_geom_dirty[1c1a] != 0) {
0956      w = text_width(g_lbl_move[2284far]) - 0x17;   // 4589:0b87, 1 far arg; add ax,0xffe9
0963      g_panel_geom_dirty = 0;
0969  for(j=1; j<=g_guidance_base[1be4]; j++) g_widoff_a[1be6][j] += w;  // add word[bx+1be6],di
097d  for(j=1; j<=g_shield_count[61e4]; j++) g_widoff_b[1bfe][j] += w;
      }
0991  g_control_panel_active[1c16] = 1;
0997  panel_backdrop(0xa0,0x14,0x3c,0x14);              // 456b:0005, 4 int args
09a8  win = tk_open(0x1e,0x32,0xb4,0x8e);               // 3f19:00e2
09c6  g_panel_win[ce4c] = win;
09d9  w_a = win; w_a->on_draw[+14/16] = control_panel_draw      (27a8:023e);
09f4  w_b = win; w_b->f0c[+c] = 1;
0a09  w_c = win; w_c->on_change[+18/1a] = control_panel_after_action (27a8:067f);
0a18  panel_update_guidance_stops();                    // 27a8:01e9 (backward near call)
0a1c  if (g_panel_mode[5108] != 0) {                     // Auto-Defense panel
0a23      label1 = tk_add_label(win, 0, 5, g_current_player->name[+b6far], tk_default);  // 2577, 8w
0a4c      label2 = tk_add_label(win, 0, 0x13, g_str_2390far, tk_default);
          // jmp 0b21
      } else {                                           // normal panel (0a72)
0a72      g_ce40 = tk_add_label(win, 6, 5, g_str_227cfar, tk_default);
0a95      win->items[g_ce40]->f50 = win->items[g_ce40]->f4c + 5;   // item stride 4 (shl 2); f4c+5 -> f50
0abf      g_ce4a = tk_add_button(win, 6, 0x13, g_str_2038far, panel_battery_enabled(27a8:bc), 1, control_panel_action(27a8:76e)); // 26c2, 11w (sp 0x16)
0aea      win->items[g_ce4a]->f50 += 5;
0afe      win->items[g_ce4a]->f4c += text_width(g_buf_1c29 as ds:near) + 0xa;   // text_width 4589:b87 (near str via push ds;push 0x1c29)
0b21      sprintf(g_text_buf[e05e], g_fmt_1c2c(near), g_str_2330far, g_current_player->inv[g_item_parachute d554]);  // 0:5754, sp 0x0e (dest near, fmt near, 1 far, 1 int)
0b4c      g_ce46 = tk_add_button(win, 6, 2, g_str_013a... );  // 26c2 — FUEL button; verify args (push 0x17a8:76e action; 2; 0x17a8:13a enabled=panel_fuel_enabled 27a8:13a? check; ds:e05e text; 0x22; 6; win)
0b73      win->items[g_ce46]->f50 += 5;
0b87      win->items[g_ce46]->f4c += (text_width(g_buf_1c33 near))*2 ... + text_width(g_str_2220far) ... +5;  // two text_width calls, see 0b87-0bbb
0bbf      sprintf(g_text_buf, g_fmt_1c35(near), g_str_2334far, inv[g_item_contact_trigger d566]);  // 0:5754
0bea      g_ce42 = tk_add_X(win, 0x5f, 0x59, g_str_0169..., ...);  // 3f19:2f39, sp 0x12 (9w) — TRIGGER toggle; reads player->f2a[+2a]
0c11      sprintf(g_text_buf, g_fmt_1c3c(near), g_str_... , player->f2c[+2c]);  // 0:5754
0c29      g_ce44 = tk_add_edit?(win, 0xb5, 0x22, 0,0, g_str_1c5(near), key_is_digit?(27a8:1c5), g_str_19f..., 3);  // 3f19:30be, sp 0x1a (13w) — threshold EDIT
0c52      win->items[g_ce44]->f0c = 0x76;
0c6a      tk_add_label(win, 0x59, 6, g_str_2338far, tk_default);   // 2577
0c8a      g_ce3c = tk_add_slider(win, player->f9a[+9a]-g_item_no_guidance[d548], g_widoff_a[1be6]&, 0x72, 0xd, g_str_2338far, 0x17a8:... );  // 3f19:3dfa, sp 0x16 (11w) GUIDANCE slider; count=g_guidance_base+1
0cc2      win->items[g_ce3c]->f4a -= 0x11;
0cd6      g_ce3e = tk_add_slider(win, g_current_shield->id[e1de->0], g_widoff_b[1bfe]&, 0x4c, ?, g_str_1c3f(near), tk_default, count=g_shield_count+1); // 3f19:3dfa SHIELD slider
0d03      win->items[g_ce3e]->f4a -= 0x11;
0d17      g_ce3a = tk_add_button(win, 6, 0x30, g_str_2394far, panel_shield_can_engage?(27a8:4f), 4, control_panel_action(76e)); // 26c2 SHIELD engage button (0x17a8:4f = panel_shield_can_engage)
0d42      g_ce48 = tk_add_button(win, 0x7f, 3, g_str_228cfar, ?(27a8:f2), ..., control_panel_action); // 26c2 PARACHUTE?
0d6a      win->items[g_ce48]->f50 += 5;
0d81      win->items[g_ce48]->f4c += text_width(g_buf_1c42 near) + 0xa;
0da4      tk_set_font(win, 0xa);                          // 3f19:36db
0db4      if (g_panel_mode != 0) { tk_show(win, label1); tk_show(win, label2); }  // 2c62
0ddd      tk_run(win, 1);                                 // 3f19:045d
0ded      s = win->items[g_ce44]->f16[+16/18];            // the threshold edit's text far ptr
0e0a      g_current_player->f2c[+2c] = atol(s);           // 0:3f49 (returns long→int)
0e20      tk_free(win);                                   // 3f19:024c
0e2e      redraw_main();                                  // 3912:0465
0e33      g_control_panel_active[1c16] = 0;
0e39      g_shield_anim[1c18] = 0;
0e41  return;                                             // trailing eb00
```

## Open items to verify at reconstruction time
- Exact arg values/order of the `26c2`/`2f39`/`30be`/`3dfa` widget calls (each 9–13 words):
  read each push sequence with `tools/exe.py disfp` and match L-to-R = reverse of push order.
- Which `panel_*_enabled` predicate pairs with each button (the 0x17a8:off far ptr names the fn).
- The two `0:5754` vs `sprintf` format-call shapes (dest near, fmt near, far str arg, int arg).
- `text_width` is 4589:0b87 (1 far/near-via-ds arg → int). `0:3f49` is atol-like (far str → long).
- Reuse controlpanel.c's `struct cp_win`/`cp_item`/`player`, `g_current_player`, `g_panel_mode`,
  `g_shield_anim`, `g_control_panel_active`, item ids, and the `g_wid_*` indices where they match
  (g_wid_trigger=ce42, g_wid_guidance=ce3c, g_wid_shield=ce3e, g_wid_parachute=ce46,
  g_wid_pchute_icon=ce44); add g_ce40/ce48/ce4a and the format/label strings as new externs.
- Verify at the prologue's obj_off (find `c8 18 00 56 57` in CONTROLP_TEXT), length 0x515.
