// scope.rs: a reference to a variable that has gone out of scope.
fn main() {
    let p;
    {
        let n = 42;
        p = &n;
    }
    println!("{}", *p);
}
