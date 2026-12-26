//! `keyboard.c`.

use crate::exe::Exe;
use crate::exe::addresses::keyboard as at;
use crate::keytables::{key_to_scancode, scancode_to_char};
use crate::platform::clock::Work;
use crate::state::Game;
use crate::table::Table;

/// No key was pressed.
pub const NO_KEY: i16 = 0x80;
const KEYS: i16 = 128;

/// Interrupt 9: the game's handler if it is installed, or that of the BIOS.
pub fn kb_interrupt(g: &mut Game, code: u8) {
    if g.keyboard.old_int9 {
        kb_isr(g, code);
    } else {
        g.machine.bios.interrupt(code);
    }
}

pub struct State {
    pub cfg_bios_keyboard: bool,
    /// 1 = queue, 2 = keys held down
    pub kb_mode: i16,
    pub kb_head: i16,
    pub kb_tail: i16,
    /// The game's handler of interrupt 9 is installed.
    pub old_int9: bool,
    pub key_modifiers: i16,
    pub kb_hook: Option<fn(&mut Game, i16, i16) -> i16>,
    pub last_scan: i16,
    pub key_owner: Table<i16>,
    pub kb_player_keys: Option<Table<i16>>,
    pub key_down: Table<i16>,
    pub kb_scans: Table<i16>,
    pub kb_mods: Table<i16>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            cfg_bios_keyboard: exe.get(&at::CFG_BIOS_KEYBOARD) != 0,
            kb_mode: exe.get(&at::G_KB_MODE),
            kb_head: exe.get(&at::G_KB_HEAD),
            kb_tail: exe.get(&at::G_KB_TAIL),
            old_int9: false,
            key_modifiers: 0,
            kb_hook: None,
            last_scan: 0,
            key_owner: Table::new(128),
            kb_player_keys: None,
            key_down: Table::new(128),
            kb_scans: Table::new(128),
            kb_mods: Table::new(128),
        }
    }
}

/// `kb_set_hook` (31e6:0006): install a new key-filter hook and return the previous one.
pub fn kb_set_hook(
    g: &mut Game,
    new: Option<fn(&mut Game, i16, i16) -> i16>,
) -> Option<fn(&mut Game, i16, i16) -> i16> {
    std::mem::replace(&mut g.keyboard.kb_hook, new)
}

/// `kb_set_mode` (31e6:0039): returns the previous mode
pub fn kb_set_mode(g: &mut Game, mode: i16) -> i16 {
    let k = &mut g.keyboard;
    let old = k.kb_mode;
    if mode != old {
        k.kb_mode = mode;
        match mode {
            1 => (k.kb_head, k.kb_tail) = (0, 0),
            2 => k.key_down.fill(0),
            _ => {}
        }
    }
    old
}

/// `kb_queue_put` (31e6:0096): dropped if the queue is full
pub fn kb_queue_put(g: &mut Game, scan: i16, mods: i16) {
    let k = &mut g.keyboard;
    let next = (k.kb_tail + 1) % KEYS;
    if next != k.kb_head {
        k.kb_scans[k.kb_tail] = scan;
        k.kb_mods[k.kb_tail] = mods;
        k.kb_tail = next;
    }
}

/// `kb_queue_get` (31e6:00da)
pub fn kb_queue_get(g: &mut Game) -> Option<(i16, i16)> {
    let k = &mut g.keyboard;
    if k.kb_head == k.kb_tail {
        return None;
    }
    let key = (k.kb_scans[k.kb_head], k.kb_mods[k.kb_head]);
    k.kb_head = (k.kb_head + 1) % KEYS;
    Some(key)
}

/// `kb_isr` (31e6:012e): interrupt 9; also empties the BIOS key buffer
fn kb_isr(g: &mut Game, code: u8) {
    g.machine.bios.clear();
    let scan = i16::from(code);
    let k = &mut g.keyboard;
    k.key_modifiers = g.machine.bios.shift.cast_signed().into();
    if scan != k.last_scan {
        k.last_scan = scan;
        let (key, pressed) = (scan & 0x7f, scan < 0x80);
        match k.kb_mode {
            2 => {
                k.key_down[key] = pressed.into();
                let owner = k.key_owner[key];
                if let Some(keys) = &mut k.kb_player_keys {
                    if pressed {
                        keys[owner] = key;
                    } else if keys[owner] == key {
                        keys[owner] = 0;
                    }
                }
            }
            1 if pressed => {
                let mods = k.key_modifiers;
                kb_queue_put(g, scan, mods);
            }
            _ => {}
        }
    }
    g.machine.bios.interrupt(code);
}

/// `kb_poll_scan` (31e6:0220): scan code, or 80h for none
pub fn kb_poll_scan(g: &mut Game) -> i16 {
    kb_poll_key(g).map_or(NO_KEY, |(scan, _)| scan)
}

/// `kb_poll_key` (31e6:02d1): scan code and shift state; 0 if no key
pub fn kb_poll_key(g: &mut Game) -> Option<(i16, i16)> {
    g.spend(Work::PollKey);
    let (scan, mods) = if g.keyboard.cfg_bios_keyboard {
        let key = match g.machine.bios.getch()? {
            0 => 0x100 + i16::from(g.machine.bios.getch()?),
            c => c.into(),
        };
        let scan = key_to_scancode(g, key);
        if scan == 0 {
            return None;
        }
        (scan, g.machine.bios.shift.cast_signed().into())
    } else if g.keyboard.kb_mode == 1 {
        kb_queue_get(g)?
    } else {
        (g.keyboard.last_scan, g.keyboard.key_modifiers)
    };
    if g.keyboard.kb_mode != 1 && !g.keyboard.cfg_bios_keyboard && scan > 0x7f {
        return None;
    }
    let scan = match g.keyboard.kb_hook {
        Some(hook) => hook(g, scan, mods),
        None => scan,
    };
    (scan != NO_KEY).then_some((scan, mods))
}

/// `kb_poll_ascii` (31e6:03ab): next key that has a character, or 0
pub fn kb_poll_ascii(g: &mut Game) -> i16 {
    while let Some((scan, mods)) = kb_poll_key(g) {
        let c = scancode_to_char(g, scan, mods);
        if c != 0 {
            return c;
        }
    }
    0
}

/// `kb_install` (31e6:03f3)
pub fn kb_install(g: &mut Game) {
    if !g.keyboard.cfg_bios_keyboard {
        g.keyboard.old_int9 = true;
        g.dialog.raw_key_fn = Some(kb_poll_scan);
    }
    g.dialog.menu_get_key = kb_poll_ascii;
}

/// `kb_restore` (31e6:0451)
pub fn kb_restore(g: &mut Game) {
    if g.keyboard.old_int9 {
        g.machine.bios.clear();
        g.keyboard.old_int9 = false;
    }
}

/// `kb_clear_key_owners` (31e6:0498)
pub fn kb_clear_key_owners(g: &mut Game) {
    g.keyboard.key_owner.fill(0);
}

/// `kb_assign_key` (31e6:04bb)
pub fn kb_assign_key(g: &mut Game, scan: i16, player: i16) {
    if (0..KEYS).contains(&scan) {
        g.keyboard.key_owner[scan] = player + 1;
    }
}

/// `kb_finish_key_owners` (31e6:04e8): keys nobody uses go to `nobody`
pub fn kb_finish_key_owners(g: &mut Game, nobody: i16) {
    for owner in g.keyboard.key_owner.iter_mut() {
        *owner = if *owner == 0 { nobody } else { *owner - 1 };
    }
}

/// `kb_set_player_keys` (31e6:0525)
pub fn kb_set_player_keys(g: &mut Game, keys: Option<Table<i16>>) {
    g.keyboard.kb_player_keys = keys;
}

#[cfg(test)]
mod tests {
    use super::{NO_KEY, kb_install, kb_interrupt, kb_poll_key, kb_poll_scan, kb_set_mode};
    use crate::state::tests::game;

    #[test]
    fn queue_and_held_keys() {
        let Some(mut g) = game() else { return };
        kb_install(&mut g);
        kb_set_mode(&mut g, 1);
        // a held letter counts once, a held arrow key repeats because of its E0
        for code in [0x1e, 0x1e, 0x9e, 0xe0, 0x48, 0xe0, 0x48, 0x2a, 0x1f] {
            kb_interrupt(&mut g, code);
        }
        let keys: Vec<_> = std::iter::from_fn(|| kb_poll_key(&mut g)).collect();
        // the shift state is that before the key
        assert_eq!(keys, [(0x1e, 0), (0x48, 0), (0x48, 0), (0x2a, 0), (0x1f, 2)]);
        kb_set_mode(&mut g, 2);
        assert_eq!(kb_poll_scan(&mut g), 0x1f);
        kb_interrupt(&mut g, 0x9f);
        assert_eq!(kb_poll_scan(&mut g), NO_KEY);
        kb_interrupt(&mut g, 0x1c);
        assert_eq!((g.keyboard.key_down[0x1c], g.keyboard.key_down[0x1f]), (1, 0));
    }

    #[test]
    fn bios_keyboard() {
        let Some(mut g) = game() else { return };
        g.keyboard.cfg_bios_keyboard = true;
        kb_install(&mut g);
        for code in [0xe0, 0x48, 0xe0, 0xc8, 0x3b, 0x1e] {
            kb_interrupt(&mut g, code);
        }
        let keys: Vec<_> = std::iter::from_fn(|| kb_poll_key(&mut g)).map(|k| k.0).collect();
        assert_eq!(keys, [0x48, 0x3b, 0x1e]);
    }
}
