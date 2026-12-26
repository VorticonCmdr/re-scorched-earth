//! walkline.cpp -- lines and circles that call a function for each point (271b).

/// What the function of a walk wants next. C: 1 and 0.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Walk {
    On,
    Stop,
}

/// `walk_line` (271b:0733): Bresenham from (x0, y0) to (x1, y1), both included.
///
/// 16-bit integers wrap in the original, and shots do fly that far, so they wrap here too.
pub fn walk_line(x0: i16, y0: i16, x1: i16, y1: i16, mut step: impl FnMut(i16, i16) -> Walk) {
    let (mut x, mut y) = (x0, y0);
    let mut dx = x1.wrapping_sub(x0);
    let mut dy = y1.wrapping_sub(y0);
    let sx = if dx < 0 { -1 } else { 1 };
    let sy = if dy < 0 { -1 } else { 1 };
    dx = dx.wrapping_abs();
    dy = dy.wrapping_abs();
    // the step along the longer side
    let (ax, ay) = if dx < dy {
        std::mem::swap(&mut dx, &mut dy);
        (0, sy)
    } else {
        (sx, 0)
    };
    let straight = dy.wrapping_add(dy);
    let mut d = straight.wrapping_sub(dx);
    let diagonal = d.wrapping_sub(dx);
    let mut i: i16 = 0;
    while i <= dx {
        if step(x, y) == Walk::Stop {
            return;
        }
        if d < 0 {
            x = x.wrapping_add(ax);
            y = y.wrapping_add(ay);
            d = d.wrapping_add(straight);
        } else {
            x = x.wrapping_add(sx);
            y = y.wrapping_add(sy);
            d = d.wrapping_add(diagonal);
        }
        i = i.wrapping_add(1);
    }
}
