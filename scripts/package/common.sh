# (internal) What the systems' parts of scripts/package.sh share: sourced by them. They get from it $root, $source (the commit's
# files, where it was built), $built (the program), $out, $app, $name, $version, $about, $title, $id, $category and $opens.

# Refuses a program that names a folder of the machine it was built on: such a path tells who made it. Also one that couldn't be
# searched: only 3 says that nothing was found. (Not by grep -iF: Git Bash's crashes on many a program, which looks like "not found".)
# Windows keeps many names with two bytes a letter, so each is looked for in both ways.
names_no_folder() {
  local path code all=("$root/" "$HOME/")
  # (Git Bash says /c/Users/…, a program there C:/Users/… or C:\Users\….)
  if command -v cygpath > /dev/null; then all+=("$(cygpath -m "$root")/" "$(cygpath -w "$root")\\" "$(cygpath -m "$HOME")/" "$(cygpath -w "$HOME")\\"); fi
  for path in "${all[@]}"; do
    code=0; LOOK_FOR=$path perl -MEncode -e 'local $/; open(my $f, "<:raw", $ARGV[0]) or exit 2; my $all = lc <$f>;
      my $name = lc $ENV{LOOK_FOR}; my $wide = encode("UTF-16LE", decode("UTF-8", "$name"));
      exit(index($all, $name) < 0 && index($all, $wide) < 0 ? 3 : 0)' "$built" || code=$?
    case $code in
      3) ;;
      0) echo "package: the program names a folder of this machine: $path" >&2; exit 1 ;;
      *) echo "package: the program couldn't be searched for folders of this machine" >&2; exit 1 ;;
    esac
  done
}

part() { printf '\n%s\n%s\n\n' "$(printf '=%.0s' {1..80})" "$1"; }

# licences <file>: the licences of what every package holds. Refused when their list was made for another graphics library than
# the one that goes along: then scripts/package/licences.py writes it anew.
licences() {
  local texts=$root/scripts/package/licences has made
  has=$(cat "$source/third_party/bin/VERSION")
  has=${has%-small-blocks} # (Our build of it holds the same crates: docs/wgpu-native.md.)
  made=$(sed -n '1s/^wgpu-native \([^,]*\),.*/\1/p' "$texts/wgpu-native.txt")
  [ "$has" = "$made" ] || { echo "package: the licences are those of wgpu-native $made, and $has goes along: run scripts/package/licences.py" >&2; exit 1; }
  {
    echo "$title is made with Velvet, https://github.com/velt-lang/velvet: MIT or Apache 2.0. These are its licence and those of"
    echo "what is inside it."
    part Velvet; cat "$source/LICENSE-MIT"; echo; cat "$source/LICENSE-APACHE"
    part Velt; cat "$texts/velt.txt"
    part wgpu-native
    if grep -q -e '-small-blocks$' "$source/third_party/bin/VERSION"; then
      echo "Not as its makers released it: built for Velvet from their source of $has with one later change of their own,"
      echo "https://github.com/gfx-rs/wgpu-native/pull/619, by which a program can ask for small blocks of memory."
      echo
    fi
    cat "$texts/wgpu-native.txt"
    if grep -q '"velvet-sound"' "$source/apps/$app/package.velt"; then
      part "dr_libs, https://github.com/mackron/dr_libs"; cat "$source/packages/sound/native/common/dr_libs/LICENSE"
    fi
  } > "$1"
}
