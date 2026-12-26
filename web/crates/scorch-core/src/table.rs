//! An array as in C: the index is an `int`. An index outside of it stops the program instead of reading foreign memory.

use crate::platform::num::index;
use std::ops::{Deref, DerefMut, Index, IndexMut};

#[derive(Clone, Debug, Default, PartialEq)]
pub struct Table<T>(Vec<T>);

impl<T: Clone + Default> Table<T> {
    #[must_use]
    pub fn new(length: usize) -> Self {
        Self(vec![T::default(); length])
    }
}

impl<T> From<Vec<T>> for Table<T> {
    fn from(v: Vec<T>) -> Self {
        Self(v)
    }
}

impl<T> Index<i16> for Table<T> {
    type Output = T;

    #[track_caller]
    fn index(&self, i: i16) -> &T {
        &self.0[index(i)]
    }
}

impl<T> IndexMut<i16> for Table<T> {
    #[track_caller]
    fn index_mut(&mut self, i: i16) -> &mut T {
        &mut self.0[index(i)]
    }
}

impl<T> Deref for Table<T> {
    type Target = Vec<T>;

    fn deref(&self) -> &Vec<T> {
        &self.0
    }
}

impl<T> DerefMut for Table<T> {
    fn deref_mut(&mut self) -> &mut Vec<T> {
        &mut self.0
    }
}
