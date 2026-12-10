// The unsafe-ffi lab: the Part 14 growable array (c/vec.c), used from Rust
// through a safe wrapper, and one small unsafe function of your own.
// Four checkpoints. make test runs the checks in tests/checkpoints.rs (do not
// edit that file); make miri runs checkpoint 4's check under Miri.
//
// Each `let _ = ...;` line only keeps the compiler from warning about an
// unused parameter while the body is a todo!(). Delete it when you write
// the body.
use std::ffi::c_int;

// Checkpoint 1: this struct must have the same layout as vec.h's Vec on
// this computer, field for field, or len() and cap() below read the wrong
// bytes. Compare each field's type with vec.h.
#[repr(C)]
pub struct RawVec {
    pub data: *mut c_int,
    pub len: c_int,
    pub cap: c_int,
}

// vec.h's functions (given). The compiler cannot check C code, so calling
// any of them needs an unsafe block.
unsafe extern "C" {
    fn vec_new() -> *mut RawVec;
    fn vec_free(v: *mut RawVec);
    fn vec_push(v: *mut RawVec, x: c_int) -> c_int;
    fn vec_get(v: *const RawVec, i: usize, out: *mut c_int) -> c_int;
}

// The safe wrapper: it owns one C Vec. Code outside this file cannot reach
// raw, so it can only use the Vec through the methods below.
pub struct CVec {
    raw: *mut RawVec,
}

impl CVec {
    // A new, empty Vec (given). None when vec_new returns NULL.
    pub fn new() -> Option<CVec> {
        let raw = unsafe { vec_new() };
        if raw.is_null() { None } else { Some(CVec { raw }) }
    }

    // Add x at the end (given). vec_push returns 0 on success, -1 when
    // there is no memory.
    pub fn push(&mut self, x: i32) -> Result<(), String> {
        let status = unsafe { vec_push(self.raw, x) };
        if status == 0 { Ok(()) } else { Err(String::from("out of memory")) }
    }

    // How many items are in use, and how many fit (given). They read the C
    // struct's fields directly, through RawVec.
    pub fn len(&self) -> usize {
        unsafe { (*self.raw).len as usize }
    }

    pub fn cap(&self) -> usize {
        unsafe { (*self.raw).cap as usize }
    }

    // Checkpoint 2: item i, or None when i is not below len. Use vec_get:
    // it returns 0 and stores the item in *out, or returns -1.
    pub fn get(&self, i: usize) -> Option<i32> {
        let _ = i;
        todo!("checkpoint 2")
    }

    // Checkpoint 3: all the items in use, as a slice that borrows self.
    // std::slice::from_raw_parts(pointer, count) makes a slice from a raw
    // pointer. Its pointer must not be null, even for 0 items, and a new
    // Vec's data is NULL until the first push.
    pub fn as_slice(&self) -> &[i32] {
        todo!("checkpoint 3")
    }
}

// Give the C Vec back when the wrapper goes away (given).
impl Drop for CVec {
    fn drop(&mut self) {
        unsafe { vec_free(self.raw) };
    }
}

// Checkpoint 4: mutable references to the first and the last item of values,
// made from values.as_mut_ptr() with raw pointers. Two &mut to one item are
// never allowed, so return None when values has fewer than 2 items.
pub fn first_last_mut(values: &mut [i32]) -> Option<(&mut i32, &mut i32)> {
    let _ = values;
    todo!("checkpoint 4")
}
