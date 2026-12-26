//! Numbers with commas (`digits.c`, segment 4e50).

/// `write_long_commas` (4e50:00a7), with `write_digits_commas` (4e50:000c): a leading minus for negatives, then the digits.
#[must_use]
pub fn write_long_commas(value: i32) -> Vec<u8> {
    let digits = value.unsigned_abs().to_string();
    let mut out = if value < 0 { b"-".to_vec() } else { Vec::new() };
    for (i, d) in digits.bytes().enumerate() {
        if i > 0 && (digits.len() - i).is_multiple_of(3) {
            out.push(b',');
        }
        out.push(d);
    }
    out
}

/// `long_to_string_commas` (4e50:00f0)
#[must_use]
pub fn long_to_string_commas(value: i32) -> Vec<u8> {
    write_long_commas(value)
}
