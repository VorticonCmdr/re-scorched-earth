//! The PC below the game: clock, screen, files, speaker, input devices and the connection to the outside.

use super::bios::Bios;
use super::clock::{Clock, Work};
use super::crt::CrtRand;
use super::files::{File, Files};
use super::host::{Host, InputEvent, TextCells};
use super::vga::Vga;

const MS: u64 = 1_000_000;
/// A key that is held down repeats after half a second, 10.9 times a second (AT keyboard).
const REPEAT_DELAY: u64 = 500 * MS;
const REPEAT_PERIOD: u64 = 91_743_119;
/// Frequencies of the timer chip in `sound` of the C library and in the game's `speaker_tone_on`
const SOUND_CLOCK: u32 = 1_193_181;
const TONE_CLOCK: u32 = 1_193_180;

/// What the page knows about mouse and joystick.
#[derive(Clone, Copy, Debug, Default)]
pub struct Pointer {
    /// where the system pointer is, if the game follows it
    pub target: Option<(i16, i16)>,
    /// movement that the game has not asked for yet
    pub moved: (i16, i16),
    pub buttons: u8,
    /// position and buttons, if there is a joystick
    pub joystick: Option<(i16, i16, u8)>,
}

#[derive(Clone, Copy, Debug)]
struct HeldKey {
    scan: u8,
    extended: bool,
    next: u64,
}

pub struct Machine {
    pub clock: Clock,
    pub vga: Vga,
    pub files: Files,
    /// `rand` of the C library
    pub rand: CrtRand,
    pub pointer: Pointer,
    pub bios: Bios,
    /// key codes in the order in which the keyboard sends them, for interrupt 9
    pub key_codes: std::collections::VecDeque<u8>,
    /// the 80 x 25 characters of the text mode and the place of the next one
    pub text: Box<TextCells>,
    pub cursor: usize,
    /// The screen shows text, not a picture.
    pub text_mode: bool,
    /// `NAME=value`, as `SET` in DOS
    pub environment: Vec<(String, String)>,
    /// the seed of the random numbers instead of the time
    pub seed: Option<u16>,
    host: Box<dyn Host>,
    start_time: u32,
    held: Option<HeldKey>,
    down: Vec<(u8, bool)>,
    tone: u32,
    next_ms: u64,
    next_retrace: u64,
}

impl Machine {
    #[must_use]
    pub fn new(files: Files, mut host: Box<dyn Host>) -> Self {
        let start_time = host.start_time();
        Self {
            clock: Clock::default(),
            vga: Vga::default(),
            files,
            rand: CrtRand::default(),
            pointer: Pointer::default(),
            bios: Bios::default(),
            key_codes: std::collections::VecDeque::new(),
            text: Box::new([(b' ', 7); 2000]),
            cursor: 0,
            text_mode: true,
            environment: Vec::new(),
            seed: None,
            host,
            start_time,
            held: None,
            down: Vec::new(),
            tone: 0,
            next_ms: 0,
            next_retrace: 0,
        }
    }

    /// The clock goes on. Afterwards `key_codes` may have something for interrupt 9.
    pub fn spend(&mut self, work: Work) {
        self.clock.charge(work);
        if self.clock.nanoseconds() >= self.next_ms {
            self.catch_up();
        }
    }

    /// Pictures, input and waiting for all the time that has passed.
    pub fn catch_up(&mut self) {
        let now = self.clock.nanoseconds();
        if now >= self.next_retrace {
            self.show();
            let frame = self.vga.mode().frame;
            self.next_retrace = (now / frame + 1) * frame;
        }
        self.next_ms = (now / MS + 1) * MS;
        self.host.sync(now);
        while let Some(event) = self.host.poll_input(now) {
            self.input(event, now);
        }
        while let Some(k) = self.held.filter(|k| k.next <= now) {
            self.send_key(k.scan, k.extended, true);
            self.held = Some(HeldKey { next: k.next + REPEAT_PERIOD, ..k });
        }
    }

    fn show(&mut self) {
        if self.vga.changed {
            if self.text_mode {
                self.vga.changed = false;
                self.host.present_text(&self.text);
            } else {
                self.host.present(&self.vga.frame());
            }
        }
    }

    fn input(&mut self, event: InputEvent, now: u64) {
        match event {
            InputEvent::Key { scan, extended, pressed } => {
                self.down.retain(|k| *k != (scan, extended));
                if pressed {
                    self.down.push((scan, extended));
                    self.held = Some(HeldKey { scan, extended, next: now + REPEAT_DELAY });
                } else if self.held.is_some_and(|k| (k.scan, k.extended) == (scan, extended)) {
                    self.held = None;
                }
                self.send_key(scan, extended, pressed);
            }
            InputEvent::ReleaseKeys => {
                self.held = None;
                for (scan, extended) in std::mem::take(&mut self.down) {
                    self.send_key(scan, extended, false);
                }
            }
            InputEvent::PointerAt { x, y } => self.pointer.target = Some((x, y)),
            InputEvent::PointerMoved { dx, dy } => {
                self.pointer.target = None;
                let (x, y) = self.pointer.moved;
                self.pointer.moved = (x.saturating_add(dx), y.saturating_add(dy));
            }
            InputEvent::PointerButtons(buttons) => self.pointer.buttons = buttons,
            InputEvent::Joystick { x, y, buttons } => self.pointer.joystick = Some((x, y, buttons)),
        }
    }

    fn send_key(&mut self, scan: u8, extended: bool, pressed: bool) {
        if extended {
            self.key_codes.push_back(0xe0);
        }
        self.key_codes.push_back(if pressed { scan } else { scan | 0x80 });
    }

    /// The next vertical retrace (port 3DAh).
    pub fn wait_retrace(&mut self) {
        let frame = self.vga.mode().frame;
        let next = (self.clock.nanoseconds() / frame + 1) * frame;
        self.clock.wait_until(next);
        self.catch_up();
    }

    /// C: `delay`
    pub fn delay(&mut self, ms: u16) {
        self.clock.delay(ms);
        self.catch_up();
    }

    /// C: `sound`. It ignores 18 Hz and less.
    pub fn sound(&mut self, frequency: u16) {
        if frequency > 18 {
            self.set_tone(SOUND_CLOCK / u32::from(frequency));
        }
    }

    /// `speaker_tone_on` (5571:0111): at least 19 Hz
    pub fn tone_on(&mut self, frequency: u16) {
        self.set_tone(TONE_CLOCK / u32::from(frequency.max(19)));
    }

    /// C: `nosound`, and `speaker_off` (5571:0168)
    pub fn nosound(&mut self) {
        self.set_tone(0);
    }

    fn set_tone(&mut self, divisor: u32) {
        if self.tone != divisor {
            self.tone = divisor;
            self.host.speaker(self.clock.nanoseconds(), divisor);
        }
    }

    /// C: `time`, in local time
    pub fn time(&mut self) -> i32 {
        let seconds = u64::from(self.start_time) + self.clock.nanoseconds() / 1_000_000_000;
        self.spend(Work::ReadTicks);
        i32::try_from(seconds).unwrap_or(i32::MAX)
    }

    /// C: `biostime(0)`, ticks since midnight
    pub fn bios_time(&mut self) -> i32 {
        let midnight = u64::from(self.start_time % 86_400) * 1_193_182 / 65_536;
        let ticks = midnight + self.clock.bios_ticks();
        self.spend(Work::ReadTicks);
        i32::try_from(ticks).unwrap_or(i32::MAX)
    }

    #[must_use]
    pub fn getenv(&self, name: &str) -> Option<&str> {
        self.environment.iter().find(|(n, _)| n == name).map(|(_, v)| v.as_str())
    }

    /// C: `fopen`
    pub fn fopen(&mut self, name: &[u8], mode: &str) -> Option<File> {
        self.files.open(name, mode)
    }

    /// C: `fclose`
    pub fn fclose(&mut self, file: File) {
        if let Some((name, data)) = self.files.close(file) {
            self.host.store(name, Some(data));
        }
    }

    /// C: `unlink`
    pub fn unlink(&mut self, name: &[u8]) {
        if let Some((name, _)) = self.files.remove(name) {
            self.host.store(&name, None);
        }
    }

    /// C: `rename`. It does nothing if there is a file with the new name.
    pub fn rename(&mut self, from: &[u8], to: &[u8]) {
        if self.files.exists(to) {
            return;
        }
        if let Some((name, data)) = self.files.remove(from) {
            self.host.store(&name, None);
            if let Some(mut f) = self.fopen(to, "wb") {
                f.write(&data);
                self.fclose(f);
            }
        }
    }

    /// C: `printf` and `puts` to the text screen
    pub fn print(&mut self, text: &[u8]) {
        for &c in text {
            match c {
                b'\n' => self.cursor = (self.cursor / 80 + 1) * 80,
                b'\r' => self.cursor = self.cursor / 80 * 80,
                _ => {
                    self.text[self.cursor] = (c, 7);
                    self.cursor += 1;
                }
            }
            if self.cursor >= self.text.len() {
                self.text.copy_within(80.., 0);
                self.text[1920..].fill((b' ', 7));
                self.cursor -= 80;
            }
        }
        self.vga.changed = true;
    }

    /// INT 10h mode 3: the text screen, empty
    pub fn set_text_mode(&mut self) {
        self.text_mode = true;
        self.text.fill((b' ', 7));
        self.cursor = 0;
        self.vga.changed = true;
    }

    /// C: `exit`
    pub fn exit(&mut self, code: i16) -> ! {
        self.nosound();
        self.vga.changed = true;
        self.show();
        self.host.exit(code)
    }
}
