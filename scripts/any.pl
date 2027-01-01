#!/usr/bin/env perl
# scripts/any.pl [--count | --places | --write | --since <commit>] [folder]: no `any` in the packages' own source, so that the types say what is meant. The places of
# the day this came are in scripts/any-places.txt, a file and how many it has: that list only gets SHORTER. A file with more than its line says, or
# one without a line, is red; so is a line that says more than the file has, so that nothing can come back where something went.
# What is looked at: `.velt`, `.ts` and `.tsx` in each package's `src` and `browser`, without folders called `tests` and without `.d.ts`: so no test,
# no bench and no tool. A comment, a text, a word between JSX's tags and a variable or a method called `any` are no place; neither is `unknown`.
# It reads the text, not the types: an `any` written in a way it doesn't know is missed, and a word of prose in JSX may be taken for one.
# What it can NOT tell: whether an `any` is a package's own or what an app hands in (a prop, a context's value, JSON). Such a place stays in
# the list for good, with a word of why after its number: "<file> <number>: <why>". Nobody has to clear those, and a new one of that
# kind is the one thing that may be added to the list, with its why.
# --count: a table for each package. --places: every place with its line. --write: lowers the numbers of the list and takes out the lines
# of files that have none, keeping each why; it never raises a number and adds no file, and writes nothing when a line is wrong or a
# package of the list isn't here. --since <commit>: what the list allows MORE than at the commit HEAD shares with that one: red without
# a why, named for the reader with one. (The check itself compares the source with the list as it is; only this sees a number that was
# raised by hand.) `folder`: another repository.
use strict; use warnings;
use File::Basename 'dirname';
use File::Find 'find';
my $mode = @ARGV && $ARGV[0] =~ /^--(count|places|write|since)$/ ? substr(shift, 2) : 'check';
my $since = $mode eq 'since' ? (shift // die "any: --since <commit>\n") : '';
my $root = @ARGV ? shift : dirname($0) . '/..';
chdir $root or die "any: no folder $root\n";
my $list = 'scripts/any-places.txt';

# The text without comments and texts; its lines stay. What stands in `${…}` of a text is code and stays too.
sub code {
  my ($t) = @_;
  my ($out, @open) = ('');
  pos($t) = 0;
  while (pos($t) < length $t) {
    if (@open && $open[-1] eq '`') {
      if ($t =~ /\G`/gc) { pop @open; $out .= '`' }
      elsif ($t =~ /\G\$\{/gc) { push @open, '{'; $out .= '${' }
      elsif ($t =~ /\G(\\.|[^`\\\$]+|.)/gcs) { $out .= $1 =~ s/[^\n]/ /gr }
      next;
    }
    if ($t =~ m{\G(//[^\n]*|/\*.*?\*/)}gcs) { $out .= $1 =~ s/[^\n]/ /gr }
    # (Piece by piece, not as one pattern: a Mac's perl 5.34 gives up after 65534 turns of a group, and a grammar's text is longer.)
    elsif ($t =~ /\G(["'])/gc) {
      my ($q, $from) = ($1, pos($t));
      1 while $q eq '"' ? $t =~ /\G(?:[^"\\\n]+|\\.)/gcs : $t =~ /\G(?:[^'\\\n]+|\\.)/gcs;
      if ($t =~ /\G$q/gc) { $out .= '""' . ' ' x (pos($t) - $from - 1) }
      else { pos($t) = $from; $out .= $q }
    }
    elsif ($t =~ /\G`/gc) { push @open, '`'; $out .= '`' }
    elsif ($t =~ /\G\{/gc) { push @open, '{' if @open; $out .= '{' }
    elsif ($t =~ /\G\}/gc) { pop @open if @open; $out .= '}' }
    elsif ($t =~ m{\G([^/"'`{}]+|.)}gcs) { $out .= $1 }
  }
  $out;
}

# Every `any` that is a type: [line, kind]. A kind is `as` (a cast), `holds` (any[], Map<string, any>: what a container or a type
# parameter is given) or `type` (all others). A name `any` (x.any, any(…), any: 1 in an object) is none. In a file with a variable or a
# parameter of that name (`let any = false`) only what follows `:` or `as`, what holds, and what stands in a `type Name = …` is taken for a type.
sub places {
  my ($t) = @_;
  my @found;
  # The text after a tag of JSX, up to the next tag or `{`, is prose. (`<T>(x: T) => …` is no tag: what follows begins with a bracket.)
  # Again until nothing changes: a tag that stands right behind a word of prose is known as one only when that word is gone.
  for (my $was = ''; $was ne $t;) {
    $was = $t;
    $t =~ s{((?<![\w)\]])<[A-Za-z][\w.-]*(?:\s[^<>]*)?>|</[\w.-]*>|/>)(?!\s*\()([^<>{}]*)(?=<[A-Za-z/]|\{)}{ my ($tag, $text) = ($1, $2); $text =~ s/[^\n]/ /g; $tag . $text }ge;
  }
  my $named = $t =~ /\b(?:let|const|var)\s+any\b|[(,]\s*any\s*\??\s*:(?!:)/;
  while ($t =~ /(?<![\w.\$#])any\b(?!\s*[(.]|\s*:(?!:))/g) {
    my ($from, $to) = ($-[0], $+[0]);
    my $before = substr($t, $from > 300 ? $from - 300 : 0, $from > 300 ? 300 : $from);
    my $after = substr($t, $to, 40);
    my $kind = $after =~ /^\s*\[\s*\]/ || ($before =~ /[<,]\s*$/ && $after =~ /^\s*[>,]/) ? 'holds' : $before =~ /\bas\s+$/ ? 'as' : 'type';
    # A word follows a word in prose alone: "one, any size".
    next if $after =~ /^[ \t]+(?!(?:as|extends|is)\b)[A-Za-z_]/;
    # In `type Name = …` everything is a type, also after `=` and `(`.
    my $alias = ($before =~ /([^;]*)$/)[0] =~ /(?:^|\s)type\s+\w+\s*(?:<[^=;]*>)?\s*=[^;]*$/;
    if ($kind eq 'type' && !$alias) {
      # Elsewhere a type stands after one of these; a variable that is read doesn't. `=`: a type parameter's own, <T = any>.
      next if $before !~ /(?:[:<,\[]|(?<!\|)\||(?<!&)&|=>|[<,]\s*\w+(?:\s+extends\s+[^=,<>;]+)?\s*=|\b(?:extends|keyof|readonly|is))\s*$/;
      next if $named && $before !~ /:\s*$/;
    }
    push @found, [1 + (substr($t, 0, $from) =~ tr/\n//), $kind];
  }
  @found;
}

my %found;
my @folders = grep { -d } map { ("$_/src", "$_/browser") } glob('packages/*');
find({ no_chdir => 1, wanted => sub {
  if (-d && m{/tests$}) { $File::Find::prune = 1; return }
  return unless /\.(velt|tsx?)$/ && !/\.d\.ts$/ && -f;
  open my $in, '<:raw', $_ or die "any: can't read $_: $!\n";
  local $/; my $t = <$in>;
  my @p = places(code($t));
  $found{$_} = \@p if @p;
} }, @folders) if @folders;

my (%allowed, %why, @wrong);
if (open my $in, '<', $list) {
  while (<$in>) {
    next if /^\s*(#|$)/;
    if (/^(\S+) (\d+)(?:: (.+))?$/ && $2 > 0) {
      push @wrong, "$list:$.: $1 stands twice" if exists $allowed{$1};
      $allowed{$1} = $2; $why{$1} = $3 if defined $3;
    } else { push @wrong, "$list:$.: not \"<file> <number>\" or \"<file> <number>: <why it stays>\"" }
  }
}

if ($mode eq 'places') {
  for my $file (sort keys %found) { print "$file:$_->[0]: $_->[1]\n" for @{$found{$file}} }
  exit 0;
}
if ($mode eq 'count') {
  my (%n, %sum);
  for my $file (keys %found) {
    my ($package) = $file =~ m{^packages/([^/]+)/};
    for (@{$found{$file}}) { $n{$package}{$_->[1]}++; $n{$package}{all}++; $n{$package}{stays}++ if $why{$file} }
  }
  printf "%-16s %5s %5s %5s %5s %7s\n", 'package', 'type', 'as', 'holds', 'all', 'an app\'s';
  for my $package (sort { $n{$b}{all} <=> $n{$a}{all} || $a cmp $b } keys %n) {
    $sum{$_} += $n{$package}{$_} // 0 for qw(type as holds all stays);
    printf "%-16s %5d %5d %5d %5d %7d\n", $package, map { $n{$package}{$_} // 0 } qw(type as holds all stays);
  }
  printf "%-16s %5d %5d %5d %5d %7d\n", 'all', map { $sum{$_} // 0 } qw(type as holds all stays);
  exit 0;
}
if ($mode eq 'since') {
  # What the list allows more than it did at `ref`: with a why it is for the reader to judge, without one it is refused.
  my $base = `git merge-base HEAD $since 2>/dev/null`; chomp $base;
  die "any: no commit $since here, or none that HEAD shares with it\n" if $base eq '';
  my (%was, $more);
  # (No list there: it comes with this change. An empty one is a list that allows nothing.)
  my $then = `git show $base:$list 2>/dev/null`;
  exit 0 if $? != 0;
  for (split /\n/, $then) { $was{$1} = $2 if /^(\S+) (\d+)/ }
  # A file that was moved since keeps what the list allowed it where it was: git says which that was.
  for (split /\n/, `git diff --name-status -M $base 2>/dev/null`) { $was{$2} //= $was{$1} if /^R\d*\t(\S+)\t(\S+)$/ && defined $was{$1} }
  for (sort keys %allowed) {
    next if $allowed{$_} <= ($was{$_} // 0);
    my $says = "$_: the list allows $allowed{$_}, and " . ($was{$_} // 'none') . " at $since";
    if (defined $why{$_}) { print "for the reader: $says, because: $why{$_}\n" }
    else { print "$says. The list only gets shorter; what an app hands in may come new with its why behind the number\n"; $more = 1 }
  }
  exit($more ? 1 : 0);
}
if ($mode eq 'write') {
  # From a list that is wrong, or a checkout without a package the list names, nothing is written: the lines of what isn't here would go.
  my @lacking = grep { !-d } map { m{^(packages/[^/]+)/} ? $1 : () } sort keys %allowed;
  # So would those of a file that git has and the folder hasn't.
  push @lacking, grep { !-e && `git ls-files -- "$_" 2>/dev/null` ne '' } sort keys %allowed;
  if (@wrong || @lacking) {
    print "$_\n" for @wrong;
    print "$lacking[0] isn't in this checkout: $list is written from a whole one only\n" if @lacking;
    exit 2;
  }
  open my $in, '<', $list; my @head = $in ? grep { /^#/ } <$in> : ();
  open my $out, '>', $list or die "any: can't write $list: $!\n";
  print $out @head;
  # Only down: a number that would rise and a file that would come new stay as they are, and the check stays red for them.
  for (sort keys %allowed) {
    my $has = $found{$_} ? scalar @{$found{$_}} : 0;
    print $out "$_ " . ($has < $allowed{$_} ? $has : $allowed{$_}) . (defined $why{$_} ? ": $why{$_}" : '') . "\n" if $has;
  }
  exit 0;
}

for my $file (sort keys %found) {
  my ($has, $may) = (scalar @{$found{$file}}, $allowed{$file} // 0);
  next if $has == $may;
  if ($has > $may) {
    my $lines = join ', ', map { $_->[0] } @{$found{$file}};
    push @wrong, "$file: $has `any`, " . ($may ? "$list allows $may" : 'and none is allowed') . " (lines $lines). Give the type or a type parameter; "
      . "if it is an app's own value (a prop, JSON), say so behind the number in the list. If Velt's types can't say it, don't bend the code: "
      . "report the smallest example";
  } else {
    push @wrong, "$file: $has `any` now, $list says $may: well done, now " . ($has ? "write $has there" : 'take its line out') . " (scripts/any.pl --write does it)";
  }
}
for (sort keys %allowed) { push @wrong, "$_: no `any` left, or no such file: take its line out of $list (scripts/any.pl --write does it)" if !$found{$_} }
print "$_\n" for @wrong;
exit(@wrong ? 1 : 0);
