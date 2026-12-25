// wgsl.h.
#include "wgsl.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int is(wgsl_token t, const char *word) {
  return (size_t)t.length == strlen(word) && !memcmp(t.at, word, (size_t)t.length);
}
static int starts(wgsl_token t, const char *word) {
  return (size_t)t.length >= strlen(word) && !memcmp(t.at, word, strlen(word));
}
static int same(wgsl_token a, wgsl_token b) { return a.length == b.length && !memcmp(a.at, b.at, (size_t)a.length); }
static int inside(int c) { return isalnum(c) || c == '_' || c >= 128; }

static void wrong(wgsl *w, wgsl_token t, const char *what) {
  if (w->error[0]) return;
  snprintf(w->error, sizeof w->error, "Shader '' parsing error: %s `%.*s`\n  \u250c\u2500 wgsl:%d:%d\n", what,
           t.length < 60 ? t.length : 60, t.at, t.line, t.column);
}

static void split(wgsl *w) {
  int32_t line = 1, room = 0;
  const char *p = w->text, *start = p;
  while (*p) {
    if (*p == '\n') { line++; start = ++p; continue; }
    if (isspace((unsigned char)*p)) { p++; continue; }
    if (p[0] == '/' && p[1] == '/') { while (*p && *p != '\n') p++; continue; }
    if (p[0] == '/' && p[1] == '*') {
      int deep = 0;
      do {
        if (p[0] == '/' && p[1] == '*') { deep++; p += 2; }
        else if (p[0] == '*' && p[1] == '/') { deep--; p += 2; }
        else { if (*p == '\n') { line++; start = p + 1; } p++; }
      } while (*p && deep);
      continue;
    }
    const char *from = p++;
    if (inside((unsigned char)*from)) while (inside((unsigned char)*p)) p++;
    if (w->count == room) {
      room = room ? room * 2 : 256;
      w->tokens = realloc(w->tokens, (size_t)room * sizeof *w->tokens);
    }
    w->tokens[w->count++] = (wgsl_token){from, (int32_t)(p - from), line, (int32_t)(from - start) + 1};
  }
}

// Every bracket has its other one.
static void brackets(wgsl *w) {
  int32_t *open = malloc(((size_t)w->count + 1) * sizeof *open), n = 0;
  for (int32_t i = 0; i < w->count; i++) {
    wgsl_token t = w->tokens[i];
    if (is(t, "(") || is(t, "[") || is(t, "{")) {
      open[n++] = i;
    } else if (is(t, ")") || is(t, "]") || is(t, "}")) {
      const char *mine = is(t, ")") ? "(" : is(t, "]") ? "[" : "{";
      if (!n || !is(w->tokens[open[n - 1]], mine)) { wrong(w, t, "nothing opened before"); break; }
      n--;
    }
  }
  if (n) wrong(w, w->tokens[open[n - 1]], "never closed:");
  free(open);
}

// The token after the bracket that closes the one at `i`.
static int32_t past(const wgsl *w, int32_t i) {
  int32_t deep = 0;
  do {
    wgsl_token t = w->tokens[i++];
    if (is(t, "(") || is(t, "[") || is(t, "{")) deep++;
    if (is(t, ")") || is(t, "]") || is(t, "}")) deep--;
  } while (deep && i < w->count);
  return i;
}

// `binding_array<type, count>`, whose `<` is at `i`: the place of `type`, and in `list` the count.
static int32_t listed(const wgsl *w, int32_t i, int32_t *list) {
  int32_t type = i + 1, deep = 0;
  *list = -1;
  for (i = type; i < w->count && !is(w->tokens[i], ";"); i++) {
    if (is(w->tokens[i], ">") && !deep--) break;
    if (is(w->tokens[i], "<")) deep++;
    if (deep || !is(w->tokens[i], ",") || i + 2 >= w->count) continue;
    wgsl_token n = w->tokens[i + 1];
    if (isdigit((unsigned char)*n.at) && is(w->tokens[i + 2], ">") && atoi(n.at) > 0) *list = atoi(n.at);
    break;
  }
  return type;
}

static wgsl_resource resource_of(wgsl_token space, wgsl_token type) {
  wgsl_resource r = {.kind = WGSL_STORAGE};
  if (is(space, "uniform")) r.kind = WGSL_UNIFORM;
  if (is(type, "sampler")) r.kind = WGSL_SAMPLER;
  if (is(type, "sampler_comparison")) r.kind = WGSL_COMPARISON;
  r.named = !space.length && r.kind == WGSL_STORAGE && !starts(type, "texture_");
  if (!starts(type, "texture_")) return r;
  char name[64];
  snprintf(name, sizeof name, "%.*s", type.length, type.at);
  r.kind = starts(type, "texture_storage_") ? WGSL_STORAGE_TEXTURE : WGSL_TEXTURE;
  r.depth = starts(type, "texture_depth_");
  r.many = strstr(name, "multisampled") != NULL;
  r.shape = strstr(name, "cube_array") ? WGSL_CUBE_ARRAY
            : strstr(name, "cube")     ? WGSL_CUBE
            : strstr(name, "2d_array") ? WGSL_ARRAY
            : strstr(name, "2d")       ? WGSL_FLAT
                                       : WGSL_OTHER_SHAPE;
  return r;
}

static void declarations(wgsl *w) {
  static const wgsl_token none = {"", 0, 0, 0};
  static const char *const others[] = {"enable", "requires", "diagnostic", "const", "override", "struct", "alias",
                                       "const_assert", ";"};
#define AT(i) ((i) < w->count ? w->tokens[i] : none)
  for (int32_t i = 0; i < w->count;) {
    int32_t number[2] = {-1, -1}, has[2] = {0, 0}, stage = 0;
    while (is(AT(i), "@")) {
      wgsl_token name = AT(i + 1);
      i += 2;
      if (is(name, "vertex")) stage = WGSL_VERTEX;
      if (is(name, "fragment")) stage = WGSL_FRAGMENT;
      if (is(name, "compute")) stage = WGSL_COMPUTE;
      if (!is(AT(i), "(")) continue;
      int32_t end = past(w, i), which = is(name, "group") ? 0 : is(name, "binding") ? 1 : -1;
      if (which >= 0) {
        has[which] = 1;
        if (end == i + 3 && isdigit((unsigned char)AT(i + 1).at[0])) number[which] = atoi(AT(i + 1).at);
      }
      i = end;
    }
    wgsl_token t = AT(i);
    if (is(t, "fn")) {
      wgsl_function f = {.name = AT(i + 1), .stage = stage, .from = i};
      while (i < w->count && !is(AT(i), "{")) i = is(AT(i), "(") ? past(w, i) : i + 1;
      if (i >= w->count) { wrong(w, f.name, "no body of the function"); return; }
      f.to = i = past(w, i);
      if (w->functions == WGSL_MOST) { wrong(w, f.name, "too many functions to check, from"); return; }
      w->function[w->functions++] = f;
      continue;
    }
    if (is(t, "var")) {
      wgsl_token space = none;
      int32_t writes = 0, list = 0;
      i++;
      if (is(AT(i), "<")) {
        space = AT(i + 1);
        while (i < w->count && !is(AT(i), ">")) writes |= is(AT(i++), "read_write");
        i++;
      }
      if (has[0] && has[1]) {
        int32_t type = i + 2;
        if (is(AT(type), "binding_array")) type = listed(w, type + 1, &list);
        wgsl_resource r = resource_of(space, AT(type));
        r.list = list;
        r.writes = writes;
        r.numbers = r.kind == WGSL_TEXTURE && !r.depth && is(AT(type + 1), "<") ? *AT(type + 2).at : 'f';
        snprintf(r.name, sizeof r.name, "%.*s", AT(i).length, AT(i).at);
        r.group = number[0];
        r.binding = number[1];
        if (w->resources == WGSL_MOST) { wrong(w, AT(i), "too many resources to check, from"); return; }
        w->resource[w->resources++] = r;
      }
    } else {
      int known = i >= w->count;
      for (size_t k = 0; k < sizeof others / sizeof *others; k++) known |= is(t, others[k]);
      if (!known) { wrong(w, t, "expected a declaration, found"); return; }
    }
    // To its end: a `;`, or a struct's `}`.
    while (i < w->count) {
      int struct_body = is(t, "struct") && is(AT(i), "{");
      if (is(AT(i), ";")) { i++; break; }
      i = is(AT(i), "(") || is(AT(i), "[") || is(AT(i), "{") ? past(w, i) : i + 1;
      if (struct_body) break;
    }
  }
#undef AT
}

static wgsl *words(const char *text, size_t length) {
  wgsl *w = calloc(1, sizeof *w);
  w->text = malloc(length + 1);
  memcpy(w->text, text, length);
  w->text[length] = 0;
  split(w);
  return w;
}

// naga still has room at 1000, on a thread of the pool too, and has none at 10,000.
enum { DEEPEST = 500 };
int32_t wgsl_deep(const char *text, size_t length, int32_t *line, int32_t *column) {
  wgsl *w = words(text, length);
  // By level of brackets, how deep the tree is of what was read there: `now` since the last `,` or `;`, where
  // each operator may put what was before it one deeper, and `most` of all before that.
  int32_t now[DEEPEST + 1] = {0}, most[DEEPEST + 1] = {0}, level = 0, above = 0, found = 0;
  for (int32_t i = 0; i < w->count && !found; i++) {
    wgsl_token t = w->tokens[i];
    if (is(t, "(") || is(t, "[") || is(t, "{")) {
      above += now[level++] + 1; // what is read before it is done
      now[level] = most[level] = 0;
    } else if (is(t, ")") || is(t, "]") || is(t, "}")) {
      if (!level) continue; // naga says what is wrong with that
      int32_t inside = now[level] > most[level] ? now[level] : most[level];
      above -= now[--level] + 1;
      if (inside + 1 > now[level]) now[level] = inside + 1;
      int more = i + 1 < w->count && is(w->tokens[i + 1], "else");
      if (!is(t, "}") || more) continue;
      if (now[level] > most[level]) most[level] = now[level];
      now[level] = 0;
    } else if (is(t, ",") || is(t, ";")) {
      if (now[level] > most[level]) most[level] = now[level];
      now[level] = 0;
    } else if (is(t, "else") || (t.length == 1 && strchr("+-*/%&|^!~<>=.", *t.at))) {
      now[level]++;
    }
    found = above + now[level] >= DEEPEST;
    *line = t.line;
    *column = t.column;
  }
  wgsl_free(w);
  return found;
}

wgsl *wgsl_read(const char *text, size_t length) {
  wgsl *w = words(text, length);
  brackets(w);
  if (!w->error[0]) declarations(w);
  return w;
}
void wgsl_free(wgsl *w) {
  free(w->tokens);
  free(w->text);
  free(w);
}

static void walk(const wgsl *w, int32_t f, uint8_t used[WGSL_MOST], uint8_t seen[WGSL_MOST]) {
  if (seen[f]) return;
  seen[f] = 1;
  for (int32_t i = w->function[f].from; i < w->function[f].to; i++) {
    wgsl_token t = w->tokens[i];
    if (i > 0 && is(w->tokens[i - 1], ".")) continue; // a field
    for (int32_t k = 0; k < w->resources; k++) used[k] |= (uint8_t)is(t, w->resource[k].name);
    for (int32_t k = 0; k < w->functions; k++) if (same(t, w->function[k].name)) walk(w, k, used, seen);
  }
}
int32_t wgsl_uses(const wgsl *w, const char *entry, size_t length, int32_t stage, uint8_t used[WGSL_MOST]) {
  wgsl_token name = {entry, (int32_t)length, 0, 0};
  for (int32_t f = 0; f < w->functions; f++) {
    if (w->function[f].stage != stage || !same(w->function[f].name, name)) continue;
    uint8_t seen[WGSL_MOST] = {0};
    walk(w, f, used, seen);
    return 1;
  }
  return 0;
}
