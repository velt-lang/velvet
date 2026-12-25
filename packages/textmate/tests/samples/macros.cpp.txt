#include <vector>
#include "a/b.h" // comment
#define MAX(a, b) \
  ((a) > (b) ? (a) : (b)) /* over
  lines */
#if defined(X) && !(__cplusplus >= 201703L)
#  error "no" 'x'
#endif
#pragma once
namespace a::b::inline c { using namespace std; }
template <typename T, class... Ts, int N = (1 > 2)> requires std::integral<T> && (sizeof...(Ts) > 0)
[[nodiscard]] constexpr auto f(T&& x, Ts const&... xs) noexcept(true) -> decltype(auto) { return (x + ... + xs); }
const char* raw = R"tag(a )" \n )tag"; auto s = u8"\u00e9\x41" L"wide" "%d\n"sv; char c = '\'';
class D final : public virtual B<int>, private A { public: explicit D(int x = 0) : a{x}, b(x) {} virtual ~D() = default;
  D& operator=(const D&) = delete; bool operator<=>(const D&) const = default; operator bool() const { return !!a; }
  static inline int a = 0b1'000 + 0xFF'FFull + 1.5e-3f + 0x1.8p3; int b : 3; friend class E; };
int main(int argc, char** argv) {
  auto l = [&, x = std::move(y)]<class T>(T a) mutable -> int { return a << 2 >> 1; };
  std::vector<std::pair<int, std::vector<int>>> v{{1, {2, 3}}};
  for (auto& [k, w] : v) { if (k < 3 && w.size() > 1) goto end; }
  asm volatile("mov %0, %%eax" : "=r"(x) : "r"(y) : "eax");
  do { switch (x) { case 1 ... 3: break; default:; } } while (0);
end: return static_cast<int>(a->b.*c) ? co_await x : throw std::runtime_error("x");
}
enum class E : unsigned char { A = 1, B = A << 2 }; typedef struct { int x; } T; extern "C" { void g(...); }
