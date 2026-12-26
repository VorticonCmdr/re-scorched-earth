//! `comments.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::comments as at;
use crate::player::PlayerId;
use crate::state::Game;

/// The lines of a talk file.
#[derive(Clone, Debug, Default)]
pub struct CommentGenerator {
    pub lines: Vec<Vec<u8>>,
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

// class: CXXConstructorDecl comment_list_construct 2144:0009 [] -> void

// class: CXXDestructorDecl comment_list_destruct 2144:004d [] -> void

// class: CXXMethodDecl comment_list_random 2144:00c9 [] -> char *

// class: CXXMethodDecl comment_list_load 2144:0110 [('file', 'char *')] -> int

/// `load_comment_files` (2144:02c7)
pub fn load_comment_files(g: &mut Game) {
    todo!()
}

/// `say_die_comment` (2144:0315)
pub fn say_die_comment(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `say_attack_comment` (2144:0361)
pub fn say_attack_comment(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `draw_speech_box` (2144:042c)
pub fn draw_speech_box(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `tank_say` (2144:04bd)
pub fn tank_say(g: &mut Game, p: PlayerId, s: &[u8]) {
    todo!()
}

/// `wait_bios_ticks` (2144:05f3)
pub fn wait_bios_ticks(g: &mut Game, n: i16) {
    todo!()
}
