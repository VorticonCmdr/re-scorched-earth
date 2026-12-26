//! What the tanks say (`comments.cpp`, segment 2144).

use crate::choices::Talking;
use crate::exe::addresses::comments as at;
use crate::exe::addresses::game::G_REGISTERED;
use crate::exe::{At, Exe, FarPtr};
use crate::font::{draw_text, text_width};
use crate::initgfx::set_draw_color;
use crate::platform::num::{index, int};
use crate::player::{PlayerId, Target};
use crate::pointer::{pointer_hide, pointer_show};
use crate::savearea::{restore_screen_area, save_screen_area};
use crate::state::Game;

/// The lines of a talk file.
#[derive(Clone, Debug, Default)]
pub struct CommentGenerator {
    pub lines: Vec<Vec<u8>>,
}

impl CommentGenerator {
    /// `comment_list_load` (2144:0110). Without the file there are no lines.
    fn load(g: &mut Game, file: &[u8]) -> Self {
        let Some(mut f) = g.machine.fopen(file, "rt") else { return Self::default() };
        let lines = std::iter::from_fn(|| f.gets(80))
            .map(|line| line.split(|c| *c == b'\n').next().unwrap_or_default().to_vec())
            .collect();
        g.machine.fclose(f);
        Self { lines }
    }
}

/// `comment_list_random` (2144:00c9)
fn random_line(g: &mut Game, list: fn(&State) -> &CommentGenerator) -> Vec<u8> {
    let count = int(list(&g.comments).lines.len());
    if count == 0 {
        return Vec::new();
    }
    let i = g.random.random_below(count);
    list(&g.comments).lines[index(i)].clone()
}

pub struct State {
    pub comments_not_loaded: bool,
    pub attack_comments: CommentGenerator,
    pub die_comments: CommentGenerator,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            comments_not_loaded: exe.get(&at::G_COMMENTS_NOT_LOADED) != 0,
            attack_comments: CommentGenerator::default(),
            die_comments: CommentGenerator::default(),
        }
    }
}

/// `load_comment_files` (2144:02c7)
fn load_comment_files(g: &mut Game) {
    g.comments.comments_not_loaded = false;
    let (attack, die) = (g.mainmenu.cfg_attack_comments.clone(), g.mainmenu.cfg_die_comments.clone());
    g.comments.attack_comments = CommentGenerator::load(g, &attack);
    g.comments.die_comments = CommentGenerator::load(g, &die);
}

fn load_once(g: &mut Game) {
    if g.comments.comments_not_loaded {
        load_comment_files(g);
    }
}

/// `say_die_comment` (2144:0315)
pub fn say_die_comment(g: &mut Game, p: PlayerId) {
    load_once(g);
    let line = random_line(g, |c| &c.die_comments);
    tank_say(g, p, &line);
}

/// Is the target of a player a human? The original looks into foreign memory if the target is no player: without a
/// target it finds the segment of an interrupt routine, which is never 0, and with a place on the ground it finds
/// green and blue of a colour in `g_shadow_palette`.
fn target_is_human(g: &Game, p: PlayerId) -> bool {
    match g[p].target {
        Some(Target::Player(q)) => g[q].computer_type == 0,
        Some(Target::Ground) => g.game.shadow_palette[5][1..] == [0, 0],
        None => false,
    }
}

/// `say_attack_comment` (2144:0361): in the shareware version sometimes a request to register
pub fn say_attack_comment(g: &mut Game, p: PlayerId) {
    const REGISTER_LINES: At<FarPtr> = At::new(at::NUM_00.offset, 10);
    load_once(g);
    if g.exe.get(&G_REGISTERED) == 0
        && g[p].computer_type != 0
        && target_is_human(g, p)
        && g.random.random_below(100) == 2
    {
        let saved = std::mem::replace(&mut g.game.cfg_talking_tanks, Talking::Computers);
        let i = g.random.random_below(10);
        tank_say(g, p, g.exe.text_at(g.exe.all(&REGISTER_LINES)[index(i)]));
        g.game.cfg_talking_tanks = saved;
        return;
    }
    let line = random_line(g, |c| &c.attack_comments);
    tank_say(g, p, &line);
}

/// `draw_speech_box` (2144:042c)
fn draw_speech_box(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    let (black, white) = (g.gfxvars.color_black, g.gfxvars.color_white);
    g.vline(x1, y1 + 1, y2 - 1, black);
    g.vline(x2, y1 + 1, y2 - 1, black);
    g.hline(x1 + 1, x2 - 1, y1, black);
    g.hline(x1 + 1, x2 - 1, y2, black);
    g.fill_rect(x1 + 1, y1 + 1, x2 - 1, y2 - 1, white);
}

/// `tank_say` (2144:04bd): a line in a box above the tank. An empty line uses up no random number.
fn tank_say(g: &mut Game, p: PlayerId, s: &[u8]) {
    let probability = g.game.cfg_talk_probability;
    if s.is_empty() || g.game.cfg_talking_tanks == Talking::Off || probability == 0 || g.game.fast_mode {
        return;
    }
    if g.random.random_below(100) >= probability {
        return;
    }
    let width = text_width(g, s);
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let mut x = g[p].x - width / 2;
    let y = g[p].y - 19;
    if left + 4 >= x {
        x = left + 5;
    } else if x + width > right - 10 {
        x = right - width - 11;
    }
    pointer_hide(g);
    let (x1, y1, x2, y2) = (x - 3, y - 1, x + width + 2, y + 12);
    let background = save_screen_area(g, x1, y1, x2, y2);
    draw_speech_box(g, x1, y1, x2, y2);
    set_draw_color(g, g.gfxvars.color_black);
    draw_text(g, x, y, s);
    wait_bios_ticks(g, g.game.cfg_talk_delay);
    restore_screen_area(g, background);
    pointer_show(g);
}

/// `wait_bios_ticks` (2144:05f3)
fn wait_bios_ticks(g: &mut Game, n: i16) {
    let end = g.machine.bios_time() + i32::from(n);
    while g.machine.bios_time() < end {}
}
