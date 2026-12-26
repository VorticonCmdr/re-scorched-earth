//! `sprintf` of the C library, as far as the game uses it. The formats are in `SCORCH.EXE`.

use std::borrow::Cow;

#[derive(Clone, Copy, Debug)]
pub enum Arg<'a> {
    /// `%d %u %ld %c`, and `*`
    Int(i32),
    /// `%lf`
    Double(f64),
    /// `%s`
    Text(&'a [u8]),
}

macro_rules! from {
    ($($t:ty => $v:ident),+) => {$(
        impl From<$t> for Arg<'_> {
            fn from(v: $t) -> Self {
                Self::$v(v.into())
            }
        }
    )+};
}
from!(i16 => Int, u16 => Int, u8 => Int, i32 => Int, f64 => Double);

impl<'a> From<&'a [u8]> for Arg<'a> {
    fn from(v: &'a [u8]) -> Self {
        Self::Text(v)
    }
}

impl<'a> From<&'a Vec<u8>> for Arg<'a> {
    fn from(v: &'a Vec<u8>) -> Self {
        Self::Text(v)
    }
}

/// `format(b"%d of %s", &[3.into(), name.into()])`. It stops the program if an argument is missing or has the wrong type.
#[must_use]
#[track_caller]
pub fn format(fmt: &[u8], args: &[Arg<'_>]) -> Vec<u8> {
    let mut out = Vec::new();
    let mut args = args.iter();
    let mut next = || *args.next().expect("printf: an argument is missing");
    let mut f = fmt.iter().copied().peekable();
    while let Some(c) = f.next() {
        if c != b'%' {
            out.push(c);
            continue;
        }
        let (mut left, mut zero, mut plus) = (false, false, false);
        while let Some(flag) = f.next_if(|c| b"-0+".contains(c)) {
            left |= flag == b'-';
            zero |= flag == b'0';
            plus |= flag == b'+';
        }
        let mut number = |f: &mut std::iter::Peekable<_>| -> Option<usize> {
            if f.next_if_eq(&b'*').is_some() {
                let Arg::Int(n) = next() else { panic!("printf: * needs a number") };
                left |= n < 0;
                return usize::try_from(n.unsigned_abs()).ok();
            }
            let mut value = None;
            while let Some(d) = f.next_if(u8::is_ascii_digit) {
                value = Some(value.unwrap_or(0) * 10 + usize::from(d - b'0'));
            }
            value
        };
        let width = number(&mut f).unwrap_or(0);
        let precision = if f.next_if_eq(&b'.').is_some() { Some(number(&mut f).unwrap_or(0)) } else { None };
        while f.next_if_eq(&b'l').is_some() {}
        let Some(kind) = f.next() else { break };
        let text: Cow<'_, [u8]> = match (kind, if kind == b'%' { Arg::Int(0) } else { next() }) {
            (b'%', _) => Cow::Borrowed(b"%"),
            (b'd' | b'u', Arg::Int(n)) => {
                let digits = format!("{:0>1$}", n.unsigned_abs(), precision.unwrap_or(1));
                let sign = if n < 0 {
                    "-"
                } else if plus {
                    "+"
                } else {
                    ""
                };
                format!("{sign}{digits}").into_bytes().into()
            }
            (b'c', Arg::Int(n)) => vec![n.to_le_bytes()[0]].into(),
            (b'f', Arg::Double(v)) => format!("{v:.*}", precision.unwrap_or(6)).into_bytes().into(),
            (b's', Arg::Text(t)) => Cow::Borrowed(&t[..precision.unwrap_or(t.len()).min(t.len())]),
            (k, a) => panic!("printf: %{} does not fit to {a:?}", char::from(k)),
        };
        let fill = width.saturating_sub(text.len());
        if left {
            out.extend_from_slice(&text);
            out.resize(out.len() + fill, b' ');
        } else if zero && kind != b's' {
            let sign = usize::from(text.starts_with(b"-"));
            out.extend_from_slice(&text[..sign]);
            out.resize(out.len() + fill, b'0');
            out.extend_from_slice(&text[sign..]);
        } else {
            out.resize(out.len() + fill, b' ');
            out.extend_from_slice(&text);
        }
    }
    out
}

#[cfg(test)]
mod tests {
    use super::format;

    #[test]
    fn formats_of_the_game() {
        let s = |f: &[u8], a: &[super::Arg<'_>]| String::from_utf8_lossy(&format(f, a)).into_owned();
        assert_eq!(
            s(
                b"%d%% %4.4u|%*s|%-3d|%c",
                &[(-5_i16).into(), 42_i16.into(), 5_i16.into(), b"ab"[..].into(), 7_i16.into(), b'x'.into()]
            ),
            "-5% 0042|   ab|7  |x"
        );
        assert_eq!(s(b"%lf %.2lf %.*lf", &[0.05.into(), 0.5.into(), 1_i16.into(), 2.25.into()]), "0.050000 0.50 2.2");
    }
}
