//! Pictures of the tanks (`tankicon.cpp`, segment 49d4).

use crate::exe::addresses::tankicon as at;
use crate::exe::{Exe, FarPtr, Value};
use crate::initgfx::{draw_line, set_draw_color};
use crate::platform::num::index;
use crate::platform::x87::{X87, x87};
use crate::player::{Player, PlayerId};
use crate::sky::draw_sky_pixel;
use crate::state::Game;
use crate::walkline::{Walk, walk_line};

/// Marks the end of the pixels in the EXE
const END: i8 = 99;
/// C draws a tank in this colour to erase it.
const SKY: i16 = 0x78;

/// A pixel of a tank, for effects that take it apart.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Pixel {
    pub x: i16,
    pub y: i16,
    pub color: i16,
}

/// An entry of `g_tank_types`
#[derive(Clone, Copy, Debug)]
pub struct TankType {
    pub barrel_length: i16,
    pub turret_dx: i16,
    pub turret_dy: i16,
    pub half_width: i16,
    pub height: i16,
    pixels: FarPtr,
}

impl TankType {
    /// The colours are added to that of the player.
    pub fn pixels(self, exe: &'static Exe) -> impl Iterator<Item = Pixel> {
        let bytes = exe.bytes_at(self.pixels).as_chunks::<3>().0;
        bytes
            .iter()
            .map(|b| b.map(|b| i8::from_le_bytes([b])))
            .take_while(|p| p[0] != END)
            .map(|p| p.map(i16::from))
            .map(|[x, y, color]| Pixel { x, y, color })
    }
}

/// C: `g_tank_types[i]`
#[must_use]
pub fn tank_type(exe: &'static Exe, i: i16) -> TankType {
    let r = &exe.raw(&at::G_TANK_TYPES).as_chunks::<0x12>().0[index(i)];
    let [barrel_length, turret_dx, turret_dy, half_width, height] =
        std::array::from_fn(|i| i16::from_le_bytes([r[4 + 2 * i], r[5 + 2 * i]]));
    TankType { barrel_length, turret_dx, turret_dy, half_width, height, pixels: FarPtr::read(&r[0xe..]) }
}

/// C: `g_tank_type_count`
#[must_use]
pub fn tank_type_count(exe: &'static Exe) -> i16 {
    exe.get(&at::G_TANK_TYPE_COUNT)
}

/// `draw_tank_icon` (49d4:0007): in one colour, with the barrel at 45 degrees. `tank` need not be a player of the game.
pub fn draw_tank_icon(g: &mut Game, tank: &Player, x: i16, y: i16, color: i16) {
    const ANGLE: f64 = 45.0 * 0.017453293;
    for p in tank_type(g.exe, tank.tank_type).pixels(g.exe) {
        g.put_pixel(p.x + x, p.y + y, color);
    }
    set_draw_color(g, color);
    let (x, y, length) = (tank.turret_dx + x, tank.turret_dy + y, x87(tank.barrel_length));
    let tip_y = (x87(y) - X87::sin(ANGLE) * length).trunc_to_i16();
    let tip_x = (x87(x) + X87::cos(ANGLE) * length).trunc_to_i16();
    draw_line(g, x, y, tip_x, tip_y);
}

/// `tank_pixel_list` (49d4:0177): the pixels of a tank, barrel first, relative to its position.
/// `tank_pixels_add_barrel` (49d4:0121) is the function for each point of the line.
#[must_use]
pub fn tank_pixel_list(g: &Game, p: PlayerId) -> Vec<Pixel> {
    let p = &g[p];
    let mut list = Vec::new();
    walk_line(p.facing * p.turret_dx, p.turret_dy, p.barrel_x - p.x, p.barrel_y - p.y, |x, y| {
        list.push(Pixel { x, y, color: 4 });
        Walk::On
    });
    let mirror = if p.facing == -1 { -1 } else { 1 };
    list.extend(tank_type(g.exe, p.tank_type).pixels(g.exe).map(|q| Pixel { x: q.x * mirror, ..q }));
    for q in &mut list {
        q.color += p.index * 8;
    }
    list
}

/// `draw_tank_body` (49d4:0335)
pub fn draw_tank_body(g: &mut Game, p: PlayerId, erase: bool) {
    let color = if erase { SKY } else { g[p].color };
    let shape = tank_type(g.exe, g[p].tank_type);
    draw_tank_shape(g, shape, color, p);
}

/// Where a pixel is if the walls wrap around; `None` outside.
fn wrapped(g: &Game, x: i16, y: i16) -> Option<i16> {
    let c = &g.gfxvars;
    if y < c.field_top || c.field_bottom < y {
        None
    } else if (c.field_left..=c.field_right).contains(&x) {
        Some(x)
    } else if !g.game.walls_wrap {
        None
    } else if x < c.field_left {
        Some(c.field_right - (c.field_left - x - 1))
    } else {
        Some(x - c.field_right + c.field_left - 1)
    }
}

/// `put_pixel_wrap` (49d4:037b): g_put_pixel with wrap-around walls
pub fn put_pixel_wrap(g: &mut Game, x: i16, y: i16, color: i16) {
    if let Some(x) = wrapped(g, x, y) {
        g.put_pixel(x, y, color);
    }
}

// get_pixel_wrap (49d4:03f3) has no caller.

/// `draw_sky_pixel_wrap` (49d4:0463)
pub fn draw_sky_pixel_wrap(g: &mut Game, x: i16, y: i16) {
    if let Some(x) = wrapped(g, x, y) {
        draw_sky_pixel(g, x, y);
    }
}

/// `draw_tank_shape` (49d4:04d9): colour 0x78 erases
fn draw_tank_shape(g: &mut Game, shape: TankType, color: i16, p: PlayerId) {
    let (x, y) = (g[p].x, g[p].y);
    let mirror = if g[p].facing == 1 { 1 } else { -1 };
    for q in shape.pixels(g.exe) {
        let (x, y) = (x + mirror * q.x, y + q.y);
        if color == SKY {
            draw_sky_pixel_wrap(g, x, y);
        } else {
            put_pixel_wrap(g, x, y, q.color + color);
        }
    }
}

/// `walk_tank_outline` (49d4:0636): `plot` for the 4 neighbours of every tank pixel.
/// `outline_barrel_pixel` (49d4:05e7) is the function for each point of the barrel.
pub fn walk_tank_outline(g: &mut Game, p: PlayerId, mut plot: impl FnMut(&mut Game, i16, i16)) {
    let tank = &g[p];
    let base = (tank.facing * tank.turret_dx + tank.x, tank.y + tank.turret_dy);
    let tip = (tank.barrel_x, tank.barrel_y);
    let (facing, tank_x, tank_y) = (tank.facing, tank.x, tank.y);
    for q in tank_type(g.exe, tank.tank_type).pixels(g.exe) {
        let (x, y) = (q.x * facing + tank_x, tank_y + q.y);
        for (dx, dy) in [(-1, 0), (1, 0), (0, 1), (0, -1)] {
            plot(g, x + dx, y + dy);
        }
    }
    walk_line(base.0, base.1, tip.0, tip.1, |x, y| {
        for (dx, dy) in [(-1, 0), (1, 0), (0, -1), (0, 1)] {
            plot(g, x + dx, y + dy);
        }
        Walk::On
    });
}

#[cfg(test)]
mod tests {
    use super::{tank_type, tank_type_count};
    use crate::state::tests::game;

    #[test]
    fn all_types_have_pixels() {
        let Some(g) = game() else { return };
        let counts: Vec<_> = (0..tank_type_count(g.exe)).map(|i| tank_type(g.exe, i).pixels(g.exe).count()).collect();
        assert_eq!(counts, [35, 24, 31, 34, 36, 17, 36]);
    }
}
