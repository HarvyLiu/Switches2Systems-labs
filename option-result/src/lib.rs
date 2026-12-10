// The option-result lab: the first pieces of a Snake board loader that
// reports what went wrong instead of crashing. Five functions, each a todo!()
// to replace. make test runs the checks in tests/checkpoints.rs (do not edit
// that file). The test boards are in the boards/ folder.
//
// Checkpoints 3, 4 and 5 read a file. Add `use std::fs;` under the
// `use std::io;` line when you write the first of them.
// Each `let _ = ...;` line only keeps the compiler from warning about an
// unused parameter while the body is a todo!(). Delete it when you write
// the body.

use std::io;

// Checkpoint 1: the snake is `length` cells long and eats food worth `by`
// cells. Its length is a u8, and the board has room for `max` cells.
// Return the new length, or None when it would not fit in a u8 or would be
// more than max.
// grow(3, 2, 20) is Some(5); grow(3, 2, 4) is None; grow(250, 10, 255) is None.
pub fn grow(length: u8, by: u8, max: u8) -> Option<u8> {
    let _ = (length, by, max);
    todo!("checkpoint 1")
}

// Checkpoint 2: the column of the head '@' in one row of a board, counting
// from 0. A C version returns -1 when there is none:
//
//     int find_head(const char *row) {
//         for (int i = 0; row[i] != '\0'; i++)
//             if (row[i] == '@')
//                 return i;
//         return -1;
//     }
//
// Return Some(column), or None when the row has no '@'. b'@' is the byte
// value of '@'. find_head("#@...#") is Some(1); find_head("#....#") is None.
pub fn find_head(row: &str) -> Option<usize> {
    let _ = row;
    todo!("checkpoint 2")
}

// Checkpoint 3: how many rows the board file at `path` has. Every row ends
// with a newline, b'\n'. boards/tiny.txt has 4. When the file cannot be
// read, return the io::Error that reading it gave.
pub fn count_rows(path: &str) -> Result<usize, io::Error> {
    let _ = path;
    todo!("checkpoint 3")
}

// Checkpoint 4: the width of the board at `path`: the number of bytes in a
// row, without its newline. boards/tiny.txt is 6 wide. Return an error
// of kind io::ErrorKind::InvalidData with the message
//     "the board is empty"                      when the file has no rows
//     "the rows are not all the same width"     when a row differs
// and, as in checkpoint 3, the io::Error from reading when there is one.
pub fn board_width(path: &str) -> Result<usize, io::Error> {
    let _ = path;
    todo!("checkpoint 4")
}

// Checkpoint 5 (challenge): where the head is on the board at `path`, as
// (row, column), both counted from 0. boards/tiny.txt gives (1, 1).
// Use find_head on each row. Return an error of kind InvalidData with the
// message
//     "the board has no head"      when no row has an '@'
//     "the board has two heads"    when two rows have one
// and the io::Error from reading when there is one. (A row with two '@' in
// it is not tested.)
pub fn find_head_in(path: &str) -> Result<(usize, usize), io::Error> {
    let _ = path;
    todo!("checkpoint 5")
}
