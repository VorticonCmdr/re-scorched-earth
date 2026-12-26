//! The state of the whole program: the machine and the variables of each module.

use crate::exe::Exe;
use crate::platform::files::Files;
use crate::platform::host::Host;
use crate::platform::machine::Machine;
use crate::random::Random;

/// Where a visitor of the game is called
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Place {
    /// instead of the main menu
    MainMenu,
    /// instead of the dialog for the player whose turn it is
    PlayerSetup,
    /// before each shot
    Shot,
    /// before the rankings
    RoundOver,
}

/// For tools that play without a human: it looks at the game, and returns true if it has done the work of the place.
pub type Visitor = Box<dyn FnMut(&mut Game, Place) -> bool>;

/// Each function that needs more than its own values takes `g: &mut Game`. A global variable `g_x` of `src/m.c` is
/// `g.m.x`; players, teams, dialogs and widgets are reached with their number, as in `g[p].cash`.
pub struct Game {
    pub exe: &'static Exe,
    pub machine: Machine,
    pub visitor: Option<Visitor>,
    pub random: Random,
    pub palette: crate::palette::State,
    pub uidisc: crate::uidisc::State,
    pub clearpath: crate::clearpath::State,
    pub comments: crate::comments::State,
    pub computer: crate::computer::State,
    pub config: crate::config::State,
    pub controlpanel: crate::controlpanel::State,
    pub dbgprintf: crate::dbgprintf::State,
    pub dialog: crate::dialog::State,
    pub digger: crate::digger::State,
    pub dirtcolumns: crate::dirtcolumns::State,
    pub disc: crate::disc::State,
    pub droptanks: crate::droptanks::State,
    pub environment: crate::environment::State,
    pub filedlg: crate::filedlg::State,
    pub firewall: crate::firewall::State,
    pub flame: crate::flame::State,
    pub font: crate::font::State,
    pub funky: crate::funky::State,
    pub fuzzyblast: crate::fuzzyblast::State,
    pub game: crate::game::State,
    pub gfxvars: crate::gfxvars::State,
    pub guidance: crate::guidance::State,
    pub initgfx: crate::initgfx::State,
    pub intdist: crate::intdist::State,
    pub inventory: crate::inventory::State,
    pub itemdesc: crate::itemdesc::State,
    pub items: crate::items::State,
    pub keyboard: crate::keyboard::State,
    pub laser: crate::laser::State,
    pub lightning: crate::lightning::State,
    pub lineoff: crate::lineoff::State,
    pub liquid: crate::liquid::State,
    pub mainmenu: crate::mainmenu::State,
    pub meteor: crate::meteor::State,
    pub mirvdmg: crate::mirvdmg::State,
    pub plasma: crate::plasma::State,
    pub plasmafx: crate::plasmafx::State,
    pub play: crate::play::State,
    pub player: crate::player::State,
    pub playersetup: crate::playersetup::State,
    pub pointer: crate::pointer::State,
    pub projectiles: crate::projectiles::State,
    pub ranges: crate::ranges::State,
    pub rankings: crate::rankings::State,
    pub reassign: crate::reassign::State,
    pub retreat: crate::retreat::State,
    pub riotfire: crate::riotfire::State,
    pub roller: crate::roller::State,
    pub scatter: crate::scatter::State,
    pub screenwipe: crate::screenwipe::State,
    pub sell: crate::sell::State,
    pub shield: crate::shield::State,
    pub shop: crate::shop::State,
    pub simround: crate::simround::State,
    pub sineland: crate::sineland::State,
    pub sky: crate::sky::State,
    pub sysmenu: crate::sysmenu::State,
    pub tankpanel: crate::tankpanel::State,
    pub teams: crate::teams::State,
    pub tracer: crate::tracer::State,
    pub updatewin: crate::updatewin::State,
    pub videomodes: crate::videomodes::State,
    pub walkline: crate::walkline::State,
}

impl Game {
    /// Everything as it is when the program starts. The EXE stays in memory until the program ends.
    #[must_use]
    pub fn new(exe: Exe, files: Files, host: Box<dyn Host>) -> Self {
        let exe: &'static Exe = Box::leak(Box::new(exe));
        Self {
            exe,
            machine: Machine::new(files, host),
            visitor: None,
            random: Random::default(),
            palette: crate::palette::State::default(),
            uidisc: crate::uidisc::State::default(),
            clearpath: crate::clearpath::State::new(exe),
            comments: crate::comments::State::new(exe),
            computer: crate::computer::State::new(exe),
            config: crate::config::State::new(exe),
            controlpanel: crate::controlpanel::State::new(exe),
            dbgprintf: crate::dbgprintf::State::new(exe),
            dialog: crate::dialog::State::new(exe),
            digger: crate::digger::State::new(exe),
            dirtcolumns: crate::dirtcolumns::State::new(exe),
            disc: crate::disc::State::new(exe),
            droptanks: crate::droptanks::State::new(exe),
            environment: crate::environment::State::new(exe),
            filedlg: crate::filedlg::State::new(exe),
            firewall: crate::firewall::State::new(exe),
            flame: crate::flame::State::new(exe),
            font: crate::font::State::new(exe),
            funky: crate::funky::State::new(exe),
            fuzzyblast: crate::fuzzyblast::State::new(exe),
            game: crate::game::State::new(exe),
            gfxvars: crate::gfxvars::State::new(exe),
            guidance: crate::guidance::State::new(exe),
            initgfx: crate::initgfx::State::new(exe),
            intdist: crate::intdist::State::new(exe),
            inventory: crate::inventory::State::new(exe),
            itemdesc: crate::itemdesc::State::new(exe),
            items: crate::items::State::new(exe),
            keyboard: crate::keyboard::State::new(exe),
            laser: crate::laser::State::new(exe),
            lightning: crate::lightning::State::new(exe),
            lineoff: crate::lineoff::State::new(exe),
            liquid: crate::liquid::State::new(exe),
            mainmenu: crate::mainmenu::State::new(exe),
            meteor: crate::meteor::State::new(exe),
            mirvdmg: crate::mirvdmg::State::new(exe),
            plasma: crate::plasma::State::new(exe),
            plasmafx: crate::plasmafx::State::new(exe),
            play: crate::play::State::new(exe),
            player: crate::player::State::new(exe),
            playersetup: crate::playersetup::State::new(exe),
            pointer: crate::pointer::State::new(exe),
            projectiles: crate::projectiles::State::new(exe),
            ranges: crate::ranges::State::new(exe),
            rankings: crate::rankings::State::new(exe),
            reassign: crate::reassign::State::new(exe),
            retreat: crate::retreat::State::new(exe),
            riotfire: crate::riotfire::State::new(exe),
            roller: crate::roller::State::new(exe),
            scatter: crate::scatter::State::new(exe),
            screenwipe: crate::screenwipe::State::new(exe),
            sell: crate::sell::State::new(exe),
            shield: crate::shield::State::new(exe),
            shop: crate::shop::State::new(exe),
            simround: crate::simround::State::new(exe),
            sineland: crate::sineland::State::new(exe),
            sky: crate::sky::State::new(exe),
            sysmenu: crate::sysmenu::State::new(exe),
            tankpanel: crate::tankpanel::State::new(exe),
            teams: crate::teams::State::new(exe),
            tracer: crate::tracer::State::new(exe),
            updatewin: crate::updatewin::State::new(exe),
            videomodes: crate::videomodes::State::new(exe),
            walkline: crate::walkline::State::new(exe),
        }
    }

    /// True if a visitor has done the work of this place. Without a visitor nothing happens.
    pub fn visit(&mut self, place: Place) -> bool {
        let Some(mut visitor) = self.visitor.take() else { return false };
        let done = visitor(self, place);
        self.visitor = Some(visitor);
        done
    }
}

#[cfg(test)]
pub mod tests {
    use super::Game;
    use crate::exe::Exe;
    use crate::initgfx::{draw_line, exit_graphics, init_graphics};
    use crate::platform::files::Files;
    use crate::platform::host::{Frame, Host, InputEvent, TextCells};

    struct Nobody;

    impl Host for Nobody {
        fn sync(&mut self, _: u64) {}
        fn present(&mut self, _: &Frame) {}
        fn present_text(&mut self, _: &TextCells) {}
        fn poll_input(&mut self, _: u64) -> Option<InputEvent> {
            None
        }
        fn speaker(&mut self, _: u64, _: u32) {}
        fn store(&mut self, _: &str, _: Option<&[u8]>) {}
        fn start_time(&mut self) -> u32 {
            0
        }
        fn exit(&mut self, code: i16) -> ! {
            panic!("exit({code})")
        }
    }

    /// The program before its first line, or nothing without the original files.
    pub fn game() -> Option<Game> {
        let mut files = Files::default();
        for f in std::fs::read_dir(concat!(env!("CARGO_MANIFEST_DIR"), "/../../../game")).ok()?.flatten() {
            files.insert(&f.file_name().to_string_lossy(), std::fs::read(f.path()).ok()?);
        }
        let exe = Exe::load(files.get("SCORCH.EXE")?).ok()?;
        Some(Game::new(exe, files, Box::new(Nobody)))
    }

    #[test]
    fn all_graphics_modes() {
        let Some(mut g) = game() else { return };
        let mut sizes = Vec::new();
        for mode in 0..9 {
            g.gfxvars.graphics_mode = mode;
            init_graphics(&mut g);
            let (right, bottom) = (g.gfxvars.screen_right, g.gfxvars.screen_bottom);
            sizes.push((right + 1, bottom + 1));
            g.gfxvars.draw_color = 9;
            draw_line(&mut g, 0, 0, right, bottom);
            assert_eq!((g.get_pixel(0, 0), g.get_pixel(right, bottom), g.get_pixel(right, 0)), (9, 9, 0));
            g.fill_rect(20, 30, 40, 50, 7);
            let image = g.save_rect(15, 25, 45, 55);
            g.restore_rect(right - 30, bottom - 30, &image);
            assert_eq!((g.get_pixel(right - 5, bottom - 5), g.get_pixel(right - 4, bottom - 5)), (7, 0));
            let frame = g.machine.vga.frame();
            assert_eq!(frame.pixels.len(), usize::from(frame.width) * usize::from(frame.height));
            exit_graphics(&mut g);
        }
        sizes.sort_unstable();
        let expected = [
            (320, 200),
            (320, 240),
            (320, 400),
            (320, 480),
            (360, 480),
            (640, 400),
            (640, 480),
            (800, 600),
            (1024, 768),
        ];
        assert_eq!(sizes, expected);
    }
}
