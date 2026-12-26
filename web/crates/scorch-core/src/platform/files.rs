//! The game's folder in memory, and the files of the C library. Names are those of DOS: upper and lower case are the same.

use std::collections::BTreeMap;

#[derive(Clone, Debug, Default)]
pub struct Files {
    files: BTreeMap<String, Vec<u8>>,
}

/// Names are bytes in the game. The folder of the game is the only one, so a path loses its folders.
fn key(name: &[u8]) -> String {
    let name = name.rsplit(|c| matches!(c, b'\\' | b'/' | b':')).next().unwrap_or_default();
    name.iter().map(|c| char::from(c.to_ascii_uppercase())).collect()
}

impl Files {
    pub fn insert(&mut self, name: &str, data: Vec<u8>) {
        self.files.insert(key(name.as_bytes()), data);
    }

    #[must_use]
    pub fn get(&self, name: &str) -> Option<&[u8]> {
        self.files.get(&key(name.as_bytes())).map(Vec::as_slice)
    }

    /// C: `access(name, 0) == 0`
    #[must_use]
    pub fn exists(&self, name: &[u8]) -> bool {
        self.files.contains_key(&key(name))
    }

    /// In the order of the alphabet. DOS has the order on the disk.
    pub fn iter(&self) -> impl Iterator<Item = (&str, &[u8])> {
        self.files.iter().map(|(n, d)| (n.as_str(), d.as_slice()))
    }

    pub(super) fn remove(&mut self, name: &[u8]) -> Option<(String, Vec<u8>)> {
        self.files.remove_entry(&key(name))
    }

    /// C: `fopen`. `mode` is that of C: `r`, `w` or `a`, with `b` for binary files.
    pub(super) fn open(&mut self, name: &[u8], mode: &str) -> Option<File> {
        let name = key(name);
        let write = !mode.starts_with('r');
        let data = if mode.starts_with('w') { Vec::new() } else { self.files.get(&name).cloned().unwrap_or_default() };
        if name.is_empty() || (!write && !self.files.contains_key(&name)) {
            return None;
        }
        if write {
            self.files.insert(name.clone(), data.clone());
        }
        Some(File { name, at: if write { data.len() } else { 0 }, data, text: !mode.contains('b'), changed: write })
    }

    /// Keeps the written data. The result is the file if it has to be stored.
    pub(super) fn close(&mut self, file: File) -> Option<(&str, &[u8])> {
        if !file.changed {
            return None;
        }
        self.files.insert(file.name.clone(), file.data);
        self.files.get_key_value(&file.name).map(|(n, d)| (n.as_str(), d.as_slice()))
    }
}

/// An open file (C: `FILE`).
#[derive(Clone, Debug)]
pub struct File {
    name: String,
    data: Vec<u8>,
    at: usize,
    /// C changes `\n` to `\r\n` on the way out and back on the way in, and Ctrl-Z ends the file.
    text: bool,
    changed: bool,
}

impl File {
    #[must_use]
    pub fn name(&self) -> &str {
        &self.name
    }

    /// C: `fread`. Fewer bytes at the end of the file.
    pub fn read(&mut self, count: usize) -> &[u8] {
        let from = self.at;
        self.at = self.data.len().min(from + count);
        &self.data[from..self.at]
    }

    /// `N` bytes, or zeros if the file ends too early.
    pub fn read_array<const N: usize>(&mut self) -> [u8; N] {
        self.read(N).try_into().unwrap_or([0; N])
    }

    /// `fread` of an `int`; 0 at the end of the file.
    pub fn read_int(&mut self) -> i16 {
        i16::from_le_bytes(self.read_array())
    }

    /// `fread` of a `long`; 0 at the end of the file.
    pub fn read_long(&mut self) -> i32 {
        i32::from_le_bytes(self.read_array())
    }

    /// `fread` of a `double`; 0 at the end of the file.
    pub fn read_double(&mut self) -> f64 {
        f64::from_le_bytes(self.read_array())
    }

    /// C: `fgets(s, size, f)`, with the `\n` at the end. `None` at the end of the file.
    pub fn gets(&mut self, size: usize) -> Option<Vec<u8>> {
        let mut line = Vec::new();
        while line.len() + 1 < size {
            let Some(&c) = self.data.get(self.at) else { break };
            if self.text && c == 0x1a {
                break;
            }
            self.at += 1;
            if self.text && c == b'\r' {
                continue;
            }
            line.push(c);
            if c == b'\n' {
                break;
            }
        }
        (!line.is_empty()).then_some(line)
    }

    /// C: `fwrite`, `fputs`
    pub fn write(&mut self, bytes: &[u8]) {
        self.changed = true;
        for &b in bytes {
            if self.text && b == b'\n' {
                self.put(b'\r');
            }
            self.put(b);
        }
    }

    fn put(&mut self, b: u8) {
        match self.data.get_mut(self.at) {
            Some(d) => *d = b,
            None => self.data.push(b),
        }
        self.at += 1;
    }

    /// C: `fseek(f, at, SEEK_SET)`
    pub fn seek(&mut self, at: usize) {
        self.at = at.min(self.data.len());
    }

    /// C: `ftell`
    #[must_use]
    pub const fn tell(&self) -> usize {
        self.at
    }

    #[must_use]
    pub const fn length(&self) -> usize {
        self.data.len()
    }
}

#[cfg(test)]
mod tests {
    use super::Files;

    #[test]
    fn text_files() {
        let mut files = Files::default();
        assert!(files.open(b"a.txt", "r").is_none());
        let mut f = files.open(b"C:\\GAMES\\a.txt", "w").expect("new file");
        f.write(b"one\ntwo\n");
        assert_eq!(files.close(f), Some(("A.TXT", &b"one\r\ntwo\r\n"[..])));
        let mut f = files.open(b"A.txt", "rt").expect("old file");
        assert_eq!(
            (f.gets(128), f.gets(3), f.gets(9), f.gets(9)),
            (Some(b"one\n".to_vec()), Some(b"tw".to_vec()), Some(b"o\n".to_vec()), None)
        );
        assert_eq!(files.close(f), None);
    }
}
