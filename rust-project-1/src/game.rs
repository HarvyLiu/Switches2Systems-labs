// game.rs: the Snake game. This is the one file you write.
// main.rs plays it from the command line; tests.rs holds the 16 checks.
// make test runs them all; cargo test cp1 runs only checkpoint 1's.
//
// The cells are bytes, row by row, as in the C version (C's CELL(g, r, c)).
// b'#' is the byte value of #:
//     b'#' wall    b'.' empty    b'@' head    b'o' body    b'*' food
//
// Each `let _ = ...;` line only keeps the compiler from warning about an
// unused parameter while the body is a todo!(). Delete it when you write
// the body. Until the bodies are written, cargo also warns that parse,
// rand's next and some variants are never used; those warnings go away as
// your code starts to use them.

use std::io;

// crate:: starts at main.rs, the root of this program: crate::rand is the
// module that main.rs made from src/rand.rs with mod rand;.
use crate::rand::Rand;

#[derive(Debug, Clone, Copy, PartialEq)]
pub enum Status {
    Playing,
    Dead,
    Won,
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Point {
    pub row: usize,
    pub col: usize,
}

/// What one call to step did. main.rs places new food after Ate.
#[derive(Debug, PartialEq)]
pub enum Outcome {
    Ignored,
    Moved,
    Ate,
    Died,
}

pub struct Game {
    pub rows: usize,
    pub cols: usize,
    pub cells: Vec<u8>,   // rows * cols bytes, row by row
    pub body: Vec<Point>, // the snake, head first
    pub status: Status,
}

impl Game {
    // Checkpoint 1: read the file at path into a String, then return what
    // parse makes of it. A file that cannot be read gives the io::Error
    // that reading it returned: use ? (you will need a use line for std::fs).
    pub fn load(path: &str) -> Result<Game, io::Error> {
        let _ = path;
        todo!("checkpoint 1: read the file, then parse it")
    }

    // Checkpoint 1: turn a board's text into a Game. The rules and the
    // messages are the C version's:
    //   - skip empty lines; each other line is one row of cells
    //   - every row as long as the first: else
    //       "the rows are not all the same length"
    //   - only # . and @: else
    //       "the board has a character other than # . and @"
    //   - no rows at all: "the board is empty"
    //   - exactly one @: else "the board needs exactly one @"
    // The snake starts as one point, where the @ is, and the status is
    // Playing. Make each error with
    //   io::Error::new(io::ErrorKind::InvalidData, "<the message>")
    pub fn parse(text: &str) -> Result<Game, io::Error> {
        let _ = text;
        todo!("checkpoint 1: turn the text into a Game")
    }

    /// The byte at row, col.
    pub fn cell(&self, row: usize, col: usize) -> u8 {
        self.cells[row * self.cols + col]
    }

    /// Change the byte at row, col.
    pub fn set(&mut self, row: usize, col: usize, ch: u8) {
        self.cells[row * self.cols + col] = ch;
    }

    // Checkpoint 2: move the head one cell: 'U' up, 'D' down, 'L' left,
    // 'R' right.
    //   - a game that is not Playing, or any other letter: Ignored
    //   - off the edge of the board, into a wall or into the body: the
    //     status becomes Dead, and the result is Died
    //   - else the head moves: the old tail cell becomes empty, the new
    //     cell becomes @, and the result is Moved
    // Checkpoint 3: moving onto food is Ate: the snake grows by one (the
    // tail stays), and the old head cell becomes body.
    // body.insert(0, p) puts p first; body.pop() takes the last point off.
    pub fn step(&mut self, mv: char) -> Outcome {
        let _ = mv;
        todo!("checkpoint 2: move the head")
    }

    // Checkpoint 3: put one food on an empty cell. Count the empty cells; if
    // there are none, the status becomes Won. Else pick = rand.next() as
    // usize % (the number of empty cells), and the food goes on the pick-th
    // empty cell, counting from 0 in row-major order (C's food_random).
    pub fn place_food(&mut self, rand: &mut Rand) {
        let _ = rand;
        todo!("checkpoint 3: place the food")
    }

    /// Print the board, one row per line.
    pub fn print(&self) {
        for row in 0..self.rows {
            for col in 0..self.cols {
                print!("{}", self.cell(row, col) as char);
            }
            println!();
        }
    }
}
