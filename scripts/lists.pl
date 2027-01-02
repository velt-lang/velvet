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

# What a class has that others may use: [name, type, what the comment before it says]. What is said to be its package's own is left out, and so is a name with #. Anything else that
# isn't read here ends this, as all that stands in such a class is somebody's.
sub members {
  my ($body) = @_; my ($at, $doc, @all) = (0, '');
  while ($at < length $body) {
    pos($body) = $at;
    if ($body =~ m{\G\s+}gc) { $at = pos $body; next }
    if ($body =~ m{\G(/\*\*.*?\*/)}gcs) { ($doc) = words($1); $at = pos $body; next }
    if ($body =~ m{\G(?://[^\n]*|/\*.*?\*/)}gcs) { $at = pos $body; next }
    my ($name, $type, $own);
    if ($body =~ m{\G(?:readonly )?(#?\w+)\??: }gc) {
      ($name, my $from) = ($1, pos $body); $at = ends(\$body, $from, ';'); my $all = substr $body, $from, $at++ - $from; my $end = ends(\$all, 0, '='); $type = substr $all, 0, $end;
    }
    elsif ($body =~ m{\G(get )?(#?\w+)(?=\()}gc) {
      my ($get, $is, $from) = ($1, $2, pos $body); my $open = ends(\$body, $from, '{'); my $head = substr $body, $from, $open - $from;
      $head =~ /^(\(.*\))(?:: (.*?))?\s*$/s or stop("what is this of a class? $is$head"); ($name, $type) = ($get ? $is : "$is$1", $2 // 'void');
      # (To the brace that ends it.)
      my $inside = ends(\$body, $open + 1, '}'); $at = $inside + 1; $own = $is eq 'constructor';
    }
    else { stop('what is this of a class? ' . substr $body, $at, 60) }
    my $said = $doc; $doc = ''; $type =~ s/\s+/ /g; $type =~ s/^ | $//g;
    push @all, [$name =~ s/\s+/ /gr, $type, $said] unless $own || $name =~ /^#/ || $said =~ /this package only|^\(Core's own/;
  }
  @all;
}
# Where a name comes from. A place is a file, as `kit/table`: two files may each have a `LookProps` of their own, so a name is looked up where it stands, and along the
# imports and exports from there. what(place): its text, its types, and for a name that it has from elsewhere where from and as what.
my %what;
sub what {
  my ($place) = @_; my ($package, $file) = split m{/}, $place, 2;
  $what{$place} //= do {
    my $t = text("$root/packages/$package/src/$file.velt"); my (%types, %from);
    while ($t =~ /^(?:export )?type (\w+)(?:<[^=]*>)? =\s/mg) { my ($name, $at) = ($1, pos $t); $types{$name} = substr $t, $at, ends(\$t, $at, ';') - $at; pos($t) = $at }
    while ($t =~ /^(?:import|export)(?: type)? \{([^}]*)\} from "([^"]+)";/mg) {
      my ($names, $of) = ($1, $2);
      my $there = $of =~ m{^\./([\w-]+)$} ? "$package/$1" : $of =~ m{^velvet/(native|platform|scene)$} ? "$1/lib" : next;
      $from{$2 // $1} //= [$there, $1] while $names =~ /(\w+)(?: as (\w+))?/g;
    }
    { text => $t, types => \%types, from => \%from };
  };
}
# Where `$name` is declared that somebody writes in `$place`: (place, its name there), or nothing for what none of these packages has.
sub origin {
  my ($place, $name) = @_;
  for (1 .. 9) {
    my $it = what($place);
    return ($place, $name) if exists $it->{types}{$name} || $it->{text} =~ /^(?:export )?(?:const|function|class|struct) \Q$name\E\b/m;
    my $next = $it->{from}{$name} or return; ($place, $name) = @$next;
  }
  stop("$name goes round in circles");
}
# The fields of a type made of others, `A & B<T> & { … }`, as it stands in `$place`. Each ends with the place where it is declared.
sub made {
  my ($place, $type) = @_; my @all; my $at = 0;
  while ($at < length $type) {
    my $end = ends(\$type, $at, '&');
    my $part = substr $type, $at, $end - $at; $part =~ s/^\s+|\s+$//g; $at = $end + 1;
    my ($where, $name) = $part =~ /^(\w+)(?:<.*>)?$/s ? origin($place, $1) : ();
    if ($part =~ /^\{(.*)\}$/s) { push @all, map { [@$_, $place] } fields($1) }
    elsif ($where && exists what($where)->{types}{$name}) { push @all, made($where, what($where)->{types}{$name}) }
    # (What a component of the core or of a window declares beside its props: a value that it shows and changes, a place for what the app shows, and what a `ref` gets.)
    elsif ($part =~ /^IntrinsicElements\["(\w+)"\]$/) { push @all, ["<$1>", '', "All that a `<$1>` can have ([the list](styles.md)).", $place] }
    elsif ($part =~ /^Define\.Model<(?:"(\w+)", )?(.+)>$/s) { push @all, [defined $1 ? "model:$1" : 'model', "() => $2", 'It shows this and changes it: a signal, or a function that reads one field.', $place] }
    elsif ($part =~ /^Define\.Slot<"(\w+)"(?:, (.+))?>$/s) { push @all, ["slots.$1", defined $2 ? "(value: $2) => Child" : '() => Child', '', $place] }
    elsif ($part =~ /^Define\.Expose<(\w+)>$/s) { push @all, ['ref', "Ref<$1>", 'What the app can ask it for later.', $place] }
    elsif ($part ne '') { stop("what is the type \"$part\" in $place?") }
  }
  @all;
}
# A type of a file, without the first of its parts where that is shown by itself.
sub of { my ($place, $name, $but) = @_; my $type = what($place)->{types}{$name} // stop("$place has no type $name"); $type =~ s/^\s*\Q$but\E & // or stop("$name doesn't begin with $but") if $but; made($place, $type) }
sub cell { my ($it) = @_; $it =~ s/\|/\\|/g; $it }
# Those of the types named in a page's tables that are one of some words, or a number or one of them: what may be written there.
my %words;
sub named {
  my ($type, $place) = @_;
  for my $name ($type =~ /\b([A-Z]\w+)\b/g) {
    my ($where, $real) = origin($place, $name) or next; my $is = what($where)->{types}{$real} // next;
    # (A name for another name: what that one is.)
    while ($is =~ /^\s*([A-Z]\w*)\s*$/) { ($where, $real) = origin($where, $1) or last; $is = what($where)->{types}{$real} // last }
    $is =~ s/\s+/ /g; $is =~ s/^ ?\| | $//g;
    next unless $is =~ /^(?:"[^"]*"|[a-z]\w*)(?: \| (?:"[^"]*"|[a-z]\w*))*$/ || $is =~ /^f64 \| \w+$/;
    stop("$name means two things on one page") if defined $words{$name} && $words{$name} ne $is; $words{$name} = $is;
  }
}
sub choices { my $out = join '', map { "- `$_`: `$words{$_}`\n" } sort keys %words; %words = (); "What the types' words stand for:\n\n$out\n" }
# (Of two fields of one name the later part of the type has the last word, as in the language; its place is the first one's.)
sub table {
  my (@given) = @_; my (%at, @all);
  for (@given) { if (defined $at{$_->[0] =~ s/ .*//r}) { $all[$at{$_->[0] =~ s/ .*//r}] = $_ } else { $at{$_->[0] =~ s/ .*//r} = @all; push @all, $_ } }
  my $out = "| | Takes | |\n|---|---|---|\n";
  for (@all) { my ($name, $type, $doc, $place) = @$_; named($type, $place) if $place; $out .= "| `$name` | " . ($type eq '' ? '' : '`' . cell($type) . '`') . ' | ' . cell($doc) . " |\n" }
  $out =~ s/^\| `(\w+) \(has to be there\)` \|/| **`$1`** |/mg;
  $out;
}

my $made = "<!-- Made by scripts/lists.pl out of the code's own comments. Change those, and run it. -->\n";

# A window's.
my $runtime = text("$root/packages/native/src/jsx-runtime.velt");
$runtime =~ /^export type IntrinsicElements = \{\n(.*?)^\};/ms or stop('there are no tags'); my %tag = map { $_->[0] =~ s/ .*//r => $_ } fields($1);
sub own { my ($tag) = @_; my ($rest) = $tag{$tag}[1] =~ /(\{.*\})$/s or stop("<$tag> has nothing of its own"); made('native/jsx-runtime', $rest) }
# (Each tag has a part of the page below, and what it takes is what that part shows.)
my %shown = (view => 'Valued', text => 'Common', textarea => 'Edited', input => 'Edited & {');
for my $tag (sort keys %tag) { ($tag{$tag}[1] =~ s/^(Edited & \{).*/$1/sr) eq ($shown{$tag} // '') or stop("<$tag> takes $tag{$tag}[1]: docs/styles.md has no part for that") }
keys %tag == keys %shown or stop('a tag has gone that docs/styles.md has a part for');
my ($event) = text("$root/packages/native/src/event.velt") =~ /^export class UiEvent \{\n(.*?)^\}/ms or stop('there is no UiEvent'); my @event = map { [@$_, 'native/event'] } members($event);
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

${\table(of('native/style', 'Style'))}
### What moves from one value to the next

`transition: {}` in a style is a spring that suits most; or it says how:

${\table(of('native/style', 'Transition'))}
## What every tag can have

${\table(of('native/jsx-runtime', 'Common'))}
## `<view>`, `<input>` and `<textarea>`

${\table(of('native/jsx-runtime', 'Box', 'Common'))}
## `<view>` as a slider or a progress bar

${\table(of('native/jsx-runtime', 'Valued', 'Box'))}
## `<input>` and `<textarea>`

${\table(of('native/jsx-runtime', 'Edited', 'Box'))}
And `<input>` alone. @{[ $tag{input}[2] ]}

${\table(own('input'))}
## What a handler is given

`onPress={(e) => …}`: which of these mean something depends on the handler.

${\table(@event)}
END
$styles =~ s/CHOICES\n/choices()/e;

# The kit's.
my $comment = qr{((?:/\*\*(?:(?!\*/).)*\*/\n)?)}s;
my $props = qr{component(?:<((?:[^()<>]|<[^<>]*>|=>)*)>)?\(};
# component(place, its name): what its comment says, its example, and its parts: [name, the type of its props ('' where it takes none), what is said of it, what it is the same as,
# where its type stands]. Nothing for what is no component.
my %found;
sub component {
  my ($from, $name) = @_; my ($place, $real) = origin($from, $name) or return 0;
  $found{"$place $real"} //= do {
    my $t = what($place)->{text}; my $is;
    if ($t =~ /^${comment}export const $real = $props/m || $t =~ /^${comment}export function $real(?:<[^(]*>)?\(\w+: (\w+)(?:<[^)]*>)?\): Element/m) {
      my ($doc, $type) = ($1, $2 // ''); $is = [words($doc), [['', $type, '', '', $place]]];
    }
    elsif ($t =~ /^${comment}export const $real = \{([^}]*)\};/m) {
      my ($doc, $list) = ($1, $2); my @said = words($doc); my @parts;
      for (split /,\s*/, $list =~ s/^\s+|[\s,]+$//gr) {
        my ($part, $of) = /^(\w+)(?:: ([\w.]+))?$/ or stop("what is $real\'s part \"$_\"?"); $of //= $part;
        if ($of =~ /^(\w+)\.(\w+)$/) {
          my ($whose, $which) = ($1, $2); my $there = component($place, $whose) or stop("what is $of in $place?");
          my ($one) = grep { $_->[0] eq ".$which" } @{ $there->[2] } or stop("there is no $of");
          my ($home) = origin($place, $whose);
          push @parts, [".$part", $one->[1], $one->[2], $home =~ /^kit/ ? "$whose.$which" : '', $one->[4]];
        }
        elsif ($t =~ /^${comment}const $of = $props/m) { my ($doc, $type) = ($1, $2 // ''); push @parts, [".$part", $type, (words($doc))[0], '', $place] }
        else { stop("what is $real.$part?") }
      }
      $is = [@said, \@parts];
    }
    $is // 0;
  };
}
my $lib = text("$root/packages/kit/src/lib.velt"); my $sections = ''; my @names;
while ($lib =~ /^export \{(.*?)\} from/msg) {
  for my $name ($1 =~ /\w+/g) {
    # (A component begins with a capital and a small letter. What else does is a type, a class or a struct.)
    next unless $name =~ /^[A-Z][a-z]/; my $it = component('kit/lib', $name);
    if (!$it) {
      my ($where, $real) = origin('kit/lib', $name) or stop("where does the kit have $name from?");
      next if exists what($where)->{types}{$real} || what($where)->{text} =~ /^export (?:class|struct|interface) $real\b/m;
      stop("what is the kit's $name, in $where? It is no component that this can read, and no type");
    }
    my ($said, $example, $parts) = @$it; push @names, $name;
    $sections .= "## $name\n\n" . ($said ? "$said\n\n" : '') . ($example ? "```tsx\n$example```\n\n" : '');
    my %had;
    for (@$parts) {
      my ($part, $type, $what, $same, $place) = @$_; my $tag = "**`<$name$part>`**" . ($what ? " $what" : '');
      if ($same) { $sections .= "**`<$name$part>`** is [`<$same>`](#" . lc($same =~ s/\..*//r) . ").\n\n" }
      elsif ($type eq '') { $sections .= "$tag Takes nothing.\n\n" }
      elsif (defined $had{$type}) { $sections .= "$tag Takes what `<$name$had{$type}>` takes.\n\n" }
      else { $had{$type} = $part; $sections .= (@$parts > 1 ? "$tag\n\n" : '') . table(made($place, $type)) . "\n" }
    }
  }
}
@names or stop('the kit has no component');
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
$components =~ s/CHOICES\n/choices()/e; s/\n+\z/\n/ for $styles, $components;

my $bad = 0;
for (['docs/styles.md', $styles], ['docs/kit.md', $components]) {
  my ($file, $new) = @$_;
  if ($check) { next if -e "$root/$file" && text("$root/$file") eq $new; print "lists: $file isn't what the code says: run scripts/lists.pl\n"; $bad = 1 }
  else { open my $out, '>:raw:encoding(UTF-8)', "$root/$file" or stop("can't write $file: $!"); print $out $new; close $out or stop("can't write $file: $!") }
}
exit $bad;
