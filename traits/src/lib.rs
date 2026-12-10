// lib.rs (provided): the root of the library crate pixels.
//
// Each pub mod line makes the file of that name a module of the library, and
// pub lets other crates, such as the filter program in main.rs, use it.
pub mod filter;
pub mod hexfile;
pub mod pixel;

// The checks, in src/tests.rs. #[cfg(test)] builds them only for cargo test.
#[cfg(test)]
mod tests;
