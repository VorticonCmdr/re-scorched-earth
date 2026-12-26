//! Scorched Earth 1.5 for DOS, translated function by function from the C sources in `src/`.
//!
//! One Rust module for each C module, with the same function names in the same order. `web/PORTING.md`
//! has the rules, `port-plan.md` the reasons.
#![forbid(unsafe_code)]

pub mod bigint;
pub mod bigintio;
pub mod drawicon;
pub mod exe;
pub mod font;
pub mod gallery;
pub mod guidance;
pub mod platform;
pub mod projectiles;
pub mod random;
pub mod ranges;
pub mod walkline;
