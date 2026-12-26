//! The PC speaker (`speaker.c`, segment 5571).

use crate::state::Game;

/// `beep` (5571:0007): a tone for some time, if `SOUND` is on.
pub fn beep(g: &mut Game, freq: u16, ms: u16) {
    if g.gfxvars.cfg_sound {
        g.machine.sound(freq);
        g.delay(ms);
        speaker_off(g);
    }
}

// speaker_buzz (5571:0033), speaker_noise (5571:0067) and speaker_sweep (5571:00c8) have no caller.

/// `speaker_tone_on` (5571:0111): timer channel 2, at least 19 Hz
pub fn speaker_tone_on(g: &mut Game, freq: u16) {
    g.machine.tone_on(freq);
}

/// `speaker_off` (5571:0168)
pub fn speaker_off(g: &mut Game) {
    g.machine.nosound();
}
