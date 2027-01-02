#!/usr/bin/env perl
# scripts/lists.pl [--check] [root]: writes docs/styles.md (a window's tags, styles and events) and docs/kit.md (the kit's components and their props) out of the types of
# packages/native and packages/kit and the comments that stand there, so the two can't grow old: the words are the code's own. --check: writes nothing, says which of
# them is another than the code says, and ends with 1 then. What is changed is the code's comment, and then this runs.
use strict; use warnings; use utf8;
use File::Basename 'dirname';
my $check = @ARGV && $ARGV[0] eq '--check' ? shift : undef;
my $root = shift // dirname($0) . '/..';
sub text { my ($file) = @_; open my $in, '<:raw:encoding(UTF-8)', $file or die "lists: no $file\n"; local $/; my $t = <$in>; $t =~ s/\r//g; $t }
sub stop { print STDERR "lists: $_[0]\n"; exit 2 }

# The end of what begins at `$at` and ends with one of `$ends` that stands in no bracket, no text and no comment.
sub ends {
  my ($t, $at, $ends) = @_; my $deep = 0;
  pos($$t) = $at;
  while (pos($$t) < length $$t) {
    if ($$t =~ m{\G(?:/\*.*?\*/|//[^\n]*|"(?:[^"\\]|\\.)*"|=>)}gcs) { next }
    my $c = substr $$t, pos($$t), 1;
    return pos($$t) if $deep == 0 && index($ends, $c) >= 0;
    $deep++ if $c =~ /[\{\(\[<]/; $deep-- if $c =~ /[\}\)\]>]/;
    pos($$t) = pos($$t) + 1;
  }
  # (The last field of an inline type has nothing behind it, and so has the last part of a sum.)
  $deep == 0 ? length $$t : stop("something doesn't end: " . substr $$t, $at, 60);
}
# A comment's words on one line, without its example, and that.
sub words {
  my ($raw) = @_; my $example = '';
  $raw =~ s{^/\*\*|\*/\s*$}{}g; $raw =~ s{^[ \t]*\* ?}{}gm;
  $example = $1 if $raw =~ s{```tsx?\n(.*?)```}{}s;
  $raw =~ s/\s+/ /g; $raw =~ s/^ | $//g;
  ($raw, $example);
}
# The fields between two braces: [name, type, what the comment before it says].
sub fields {
  my ($body) = @_; my ($at, $doc, @all) = (0, '');
  while ($at < length $body) {
    pos($body) = $at;
    if ($body =~ m{\G\s+}gc) { $at = pos $body; next }
    if ($body =~ m{\G(/\*\*.*?\*/)}gcs) { ($doc) = words($1); $at = pos $body; next }
    if ($body =~ m{\G(?://[^\n]*|/\*.*?\*/)}gcs) { $at = pos $body; next }
    $body =~ m{\G(?:readonly )?("[^"]+"|\w+)(\??): }gc or stop("what is this field? " . substr $body, $at, 60);
    my ($name, $maybe, $from) = ($1, $2, pos $body);
    $at = ends(\$body, $from, ';'); my $type = substr $body, $from, $at - $from; $at++;
    $type =~ s{/\*.*?\*/}{}gs; $type =~ s/\s+/ /g; $type =~ s/^ ?\| //; $type =~ s/^ | $//g; $name =~ s/"//g;
    push @all, [$name . ($maybe ? '' : ' (has to be there)'), $type, $doc]; $doc = '';
  }
  @all;
}

# All types of a package by their names, with the names of what they take.
sub types {
  my %all;
  for my $file (glob "$root/packages/$_[0]/src/*.velt") {
    my $t = text($file);
    while ($t =~ /^(?:export )?type (\w+)(?:<[^=]*>)? =\s/mg) { my ($name, $at) = ($1, pos $t); $all{$name} //= substr $t, $at, ends(\$t, $at, ';') - $at; pos($t) = $at }
  }
  \%all;
}
# (And what a window's types take from the packages under it.)
our ($native, $kit) = ({ %{ types('platform') }, %{ types('scene') }, %{ types('native') } }); $kit = { %$native, %{ types('kit') } };
# What the kit's files call something of velvet/native: `Dialog as CoreDialog`.
our %also; for my $file (glob "$root/packages/kit/src/*.velt") { my $t = text($file); while ($t =~ /^import \{(.*?)\} from "velvet\/native";/msg) { my $names = $1; $also{$2} = $1 while $names =~ /(\w+) as (\w+)/g } }
# The fields of a type made of others: `A & B<T> & { … }`.
sub made {
  my ($type, $types) = @_; my @all; my $at = 0;
  while ($at < length $type) {
    my $end = ends(\$type, $at, '&');
    my $part = substr $type, $at, $end - $at; $part =~ s/^\s+|\s+$//g; $at = $end + 1;
    if ($part =~ /^\{(.*)\}$/s) { push @all, fields($1) }
    elsif ($part =~ /^(\w+)(?:<.*>)?$/s && $also{$1} && $native->{$also{$1}}) { push @all, made($native->{$also{$1}}, $native) }
    elsif ($part =~ /^(\w+)(?:<.*>)?$/s && $types->{$1}) { push @all, made($types->{$1}, $types) }
    # (What a component of the core or of a window declares beside its props: a value that it shows and changes, a place for what the app shows, and what a `ref` gets.)
    elsif ($part =~ /^IntrinsicElements\["(\w+)"\]$/) { push @all, ["<$1>", '', "All that a `<$1>` can have ([the list](styles.md))."] }
    elsif ($part =~ /^Define\.Model<(?:"(\w+)", )?(.+)>$/s) { push @all, [defined $1 ? "model:$1" : 'model', "() => $2", 'It shows this and changes it: a signal, or a function that reads one field.'] }
    elsif ($part =~ /^Define\.Slot<"(\w+)"(?:, (.+))?>$/s) { push @all, ["slots.$1", defined $2 ? "(value: $2) => Child" : '() => Child', ''] }
    elsif ($part =~ /^Define\.Expose<(\w+)>$/s) { push @all, ['ref', "Ref<$1>", 'What the app can ask it for later.'] }
    elsif ($part ne '') { stop("what is the type \"$part\"?") }
  }
  @all;
}
sub cell { my ($it) = @_; $it =~ s/\|/\\|/g; $it }
# (A name by itself reads better than one in a table of one column more; what is said of none is left empty.)
# Those of the types named in a page that are one of some words, or a number or one of them: what may be written there.
sub choices {
  my ($page, $types) = @_; my %used; $used{$_}++ for map { /\b([A-Z]\w+)\b/g } $page =~ /^\|[^|]*\| `((?:[^`\\]|\\.)*)` \|/mg;
  my $out = '';
  for my $name (sort keys %used) {
    my $is = $types->{$name} // next; $is =~ s/\s+/ /g; $is =~ s/^ ?\| | $//g;
    $out .= "- `$name`: `$is`\n" if $is =~ /^(?:"[^"]*"|[a-z]\w*)(?: \| (?:"[^"]*"|[a-z]\w*))*$/ || $is =~ /^f64 \| \w+$/;
  }
  $out;
}
sub table {
  my (@all) = @_; my %seen; my $out = "| | Takes | |\n|---|---|---|\n";
  for (@all) { my ($name, $type, $doc) = @$_; next if $seen{$name}++; $out .= "| `$name` | " . ($type eq '' ? '' : '`' . cell($type) . '`') . ' | ' . cell($doc) . " |\n" }
  $out =~ s/^\| `(\w+) \(has to be there\)` \|/| **`$1`** |/mg;
  $out;
}

my $made = "<!-- Made by scripts/lists.pl out of the code's own comments. Change those, and run it. -->\n";

# A window's.
my $runtime = text("$root/packages/native/src/jsx-runtime.velt");
$runtime =~ /^export type IntrinsicElements = \{\n(.*?)^\};/ms or stop('there are no tags'); my %tag = map { $_->[0] =~ s/ .*//r => $_ } fields($1);
sub own { my ($tag) = @_; my ($rest) = $tag{$tag}[1] =~ /(\{.*\})$/s or stop("<$tag> has nothing of its own"); made($rest, $native) }
my ($event) = text("$root/packages/native/src/event.velt") =~ /^export class UiEvent \{\n(.*?)^\}/ms or stop('there is no UiEvent'); my ($doc, $ours, @event) = ('', 0);
while ($event =~ m~(/\*\*.*?\*/)|^  (?:readonly )?([a-zA-Z]\w*)(?:\?)?: ([^=;\n]+)(?: = [^\n]*)?;$|^  (?:get )?([a-zA-Z]\w*)\(([^\n]*)\)(?:: ([^\n{]+))? \{$~gms) {
  if (defined $1) { ($doc) = words($1); next }
  my ($name, $type) = defined $2 ? ($2, $3) : ("$4($5)", $6 // 'void'); my $it = $doc; $doc = '';
  # (What is said to be the package's own, and what stands behind that without a word.)
  $ours = $it =~ /this package only|^\(Core's own/ ? 1 : 0 if $it ne '';
  push @event, [$name, $type =~ s/ $//r, $it] unless $ours || $name =~ /^constructor|^stopped|ForTest/;
}
my $styles = <<"END";
$made
# A window's tags, styles and events

What `<view>`, `<text>`, `<input>` and `<textarea>` of [`velvet/native`](../packages/native/README.md) can have, each with what its type says and what the code says of it. The kit's components
are in [a list of their own](kit.md). To see most of this at work: [the gallery](../apps/gallery), `velt run` in its folder in a checkout.

- **A number of points** is written with a point in it, `12.0`; `i32` and `i64` are whole numbers, `2`.
- **A colour** is `rgb(0x3355aa)`, or one of the theme's.
- **What isn't said of a field here** is said of the one above it, or is what CSS means by that name.

CHOICES
## Styles

`style={{ padding: 12.0, hover: { background: rgb(0xeeeeee) } }}`.

${\table(made($native->{Style}, $native))}
### What moves from one value to the next

`transition={{}}` in a style is a spring that suits most; or it says how:

${\table(made($native->{Transition}, $native))}
## What every tag can have

${\table(made($native->{Common}, $native))}
## `<view>`, `<input>` and `<textarea>`

${\table(made($native->{Box} =~ s/^\s*Common & //r, $native))}
## `<view>` as a slider or a progress bar

${\table(made($native->{Valued} =~ s/^\s*Box & //r, $native))}
## `<input>` and `<textarea>`

${\table(made($native->{Edited} =~ s/^\s*Box & //r, $native))}
And `<input>` alone. @{[ $tag{input}[2] ]}

${\table(own('input'))}
## What a handler is given

`onPress={(e) => …}`: which of these mean something depends on the handler.

${\table(@event)}
END

# The kit's.
my $comment = qr{((?:/\*\*(?:(?!\*/).)*\*/\n)?)}s;
my $props = qr{component(?:<((?:[^()<>]|<[^<>]*>|=>)*)>)?\(};
# component(package, its name): what its comment says, its example, and its parts: [name, the type of its props ('' where it takes none), what is said of it, or what it is the same as].
my %found;
sub component {
  my ($package, $name) = @_;
  $found{"$package $name"} //= do {
    my $is;
    for my $file (sort glob "$root/packages/$package/src/*.velt") {
      my $t = text($file); my ($doc, $type, $list);
      if ($t =~ /^${comment}export const $name = $props/m || $t =~ /^${comment}export function $name(?:<[^(]*>)?\(\w+: (\w+)(?:<[^)]*>)?\): Element/m) {
        ($doc, $type) = ($1, $2 // ''); $is = [words($doc), [['', $type, '', '']]]; last;
      }
      next unless $t =~ /^${comment}export const $name = \{([^}]*)\};/m; ($doc, $list) = ($1, $2); my @parts; my @said = words($doc);
      for (split /,\s*/, $list =~ s/^\s+|[\s,]+$//gr) {
        my ($part, $of) = /^(\w+)(?:: ([\w.]+))?$/ or stop("what is $name\'s part \"$_\"?"); $of //= $part;
        if ($of =~ /^(\w+)\.(\w+)$/) {
          my ($whose, $which) = ($1, $2); my $there = component($also{$whose} ? 'native' : 'kit', $also{$whose} // $whose) or stop("what is $of?");
          my ($one) = grep { $_->[0] eq ".$which" } @{ $there->[2] } or stop("there is no $of");
          push @parts, [".$part", $one->[1], $one->[2], $also{$whose} ? '' : "$whose.$which"];
        }
        elsif ($t =~ /^${comment}const $of = $props/m) { ($doc, $type) = ($1, $2 // ''); push @parts, [".$part", $type, (words($doc))[0], ''] }
        else { stop("what is $name.$part?") }
      }
      $is = [@said, \@parts]; last;
    }
    $is // 0;
  };
}
my $lib = text("$root/packages/kit/src/lib.velt"); my $sections = ''; my @names;
while ($lib =~ /^export \{(.*?)\} from/msg) {
  for my $name ($1 =~ /\w+/g) {
    my $it = $name =~ /^[A-Z]/ && component('kit', $name) or next;
    my ($said, $example, $parts) = @$it; push @names, $name;
    $sections .= "## $name\n\n" . ($said ? "$said\n\n" : '') . ($example ? "```tsx\n$example```\n\n" : '');
    my %had;
    for (@$parts) {
      my ($part, $type, $what, $same) = @$_; my $tag = "**`<$name$part>`**" . ($what ? " $what" : '');
      if ($same) { $sections .= "**`<$name$part>`** is [`<$same>`](#" . lc($same =~ s/\..*//r) . ").\n\n" }
      elsif ($type eq '') { $sections .= "$tag Takes nothing.\n\n" }
      elsif (defined $had{$type}) { $sections .= "$tag Takes what `<$name$had{$type}>` takes.\n\n" }
      else { $had{$type} = $part; $sections .= (@$parts > 1 ? "$tag\n\n" : '') . table(made($type, $kit)) . "\n" }
    }
  }
}
@names > 30 or stop('only ' . @names . ' components of the kit were found');
my $components = <<"END";
$made
# The kit's components

What [`velvet/kit`](../packages/kit/README.md) has for a window, and what each takes. What has to be there is in bold, all else may be left out. To see them, light and dark:
[the gallery](../apps/gallery), `velt run` in its folder in a checkout. What a `style` can say is in [a list of its own](styles.md). What stands between a component's two tags is
what is in it.

CHOICES
@{[ join ' · ', map { '[' . $_ . '](#' . lc($_) . ')' } @names ]}

$sections
END
for (\$styles, \$components) { $$_ =~ s/CHOICES\n/"What the types' words stand for:\n\n" . choices($$_, $kit) . "\n"/e; $$_ =~ s/\n+\z/\n/ }

my $bad = 0;
for (['docs/styles.md', $styles], ['docs/kit.md', $components]) {
  my ($file, $new) = @$_;
  if ($check) { next if -e "$root/$file" && text("$root/$file") eq $new; print "lists: $file isn't what the code says: run scripts/lists.pl\n"; $bad = 1 }
  else { open my $out, '>:raw:encoding(UTF-8)', "$root/$file" or stop("can't write $file: $!"); print $out $new; close $out or stop("can't write $file: $!") }
}
exit $bad;
