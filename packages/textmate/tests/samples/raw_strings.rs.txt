//! Crate doc with `code` and [link](x)
#![allow(dead_code, clippy::all)]
#[derive(Debug, Clone)] #[cfg(any(unix, feature = "x"))]
pub(crate) struct S<'a, T: ?Sized + 'static, const N: usize = { 1 + 2 }> where T: Fn(&'a str) -> u8 { a: &'a T, b: [u8; N] }
/* outer /* inner */ still outer */
const RAW: &str = r##"a "# \n "quoted" "##; const B: &[u8] = br"\x"; const C: char = '\''; const D: u8 = b'\n';
fn life<'a>(x: &'a mut dyn Trait) -> impl Iterator<Item = &'a str> + '_ { 'outer: loop { break 'outer; } }
macro_rules! m { ($($x:expr),* $(,)?) => { $( println!("{:>8.3} {name} {{}}", $x, name = 1); )* }; }
unsafe extern "C" fn f(n: i32, ...) -> ! { let x = 1_000u64 + 0xFFu8 as u64 + 1.5e-3f32 as u64 + 0b11 + 0o7; panic!("{x:?}") }
async move |x: u8| -> Result<(), Box<dyn Error>> { x?.await?; Ok(()) };
match n { 0..=9 | 11 => {}, ref y @ Some(_) if y > 1 => (), _ => unreachable!() }
let s = "over
lines \
 \u{1F600}"; let t = a::<Vec<_>>::new(); let c = 'a'..'z'; let r#type = 1;
impl<T> From<T> for S<'_, T> { type X = Self; fn from(self: Box<Self>) {} }
