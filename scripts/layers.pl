#!/usr/bin/env perl
# scripts/layers.pl [folder]: whether every package keeps to docs/layers.md, whose table this reads. The faults of the day it came are in
# scripts/layer-faults.txt, each with what takes it away: that list only gets shorter. `folder`: another repository than this one.
# What it looks at is what stands in the text: a `package.velt`, an import, `@jsxImportSource`, a folder's name. It builds nothing.
use strict; use warnings;
use File::Basename 'dirname';
use File::Find 'find';
my $root = @ARGV ? shift : dirname($0) . '/..';
chdir $root or die "layers: no folder $root\n";
my ($page, $list) = ('docs/layers.md', 'scripts/layer-faults.txt');

my (%fault, @wrong);
# A fault: its line in the list is "<rule> <folder> <what>".
sub fault { my ($key, $says) = @_; $fault{$key} //= $says }
sub text { my ($file) = @_; open my $in, '<:raw', $file or die "layers: can't read $file: $!\n"; local $/; my $t = <$in>; $t =~ s/\r//g; $t }

# The table: | number | ... | `package` ... | numbers it may use |. A package after the word "later" has its place, and needn't be there yet.
my (%row, %may, @rows, %order, $apps, %later_on);
my $called = qr{`([\w-]+(?:/[\w-]+)*)`};
for (split /\n/, text($page)) {
  my @cell = split /\s*\|\s*/;
  next unless @cell == 5 && $cell[1] =~ /^\w{1,2}$/ && $cell[1] ne '#';
  my ($at, $names, $uses) = @cell[1, 3, 4];
  push @rows, $at;
  $order{$at} = $#rows;
  $may{$at} = $uses;
  $apps = $at if $names =~ m{`apps/`};
  my ($now, $to_come) = split /\blater\b/, $names;
  $later_on{$_} = 1 for ($to_come // '') =~ /$called/g;
  for ($names =~ /$called/g) { push @wrong, "$page: $_ stands in two rows" if exists $row{$_}; $row{$_} = $at }
}
die "layers: no table in $page, or no row in it for `apps/`\n" if !defined $apps;
# "1 to 3, 4a, not `platform`" as what may be used; "all" is everything. "`a` also `b`": that one of the row may use that one of any row.
my %also;
for my $at (@rows) {
  my ($says, %is) = ($may{$at});
  $also{$1}{$2} = 1 while $says =~ s/,? *$called also $called//;
  $is{"not $_"} = 1 for $says =~ /not $called/g;
  $says =~ s/,? *not `.*//;
  for my $part (split /,\s*/, $says) {
    my ($from, $to) = $part eq 'all' ? @rows[0, -1] : $part =~ /^(\w+)(?: to (\w+))?$/;
    $to //= $from;
    die "layers: row $at of $page: what is \"$part\"?\n" if !defined $from || !exists $order{$from} || !exists $order{$to};
    $is{$rows[$_]} = 1 for $order{$from} .. $order{$to};
  }
  $may{$at} = \%is;
}

# A text and a template, in groups of groups: a group is repeated 65,534 times at most, and then Perl stops there with a warning.
my $quoted = qr/"(?:(?:[^"\\\n]++|\\.){1,9999}+)*+"/s;
my $template = qr/`(?:(?:[^`\\]++|\\.){1,9999}+)*+`/s;

# Every package and app: what it names, and what its files use.
# (`page`: it is for `velt build --host`: it is named, and never imported.)
my (%of, %page, %named, %later, %native, %src, %else, %has_c, %paths, %leaves);
for my $file (sort glob('packages/*/package.velt'), glob('apps/*/package.velt')) {
  my $folder = dirname $file;
  my $t = bare(text($file));
  my ($name) = $t =~ /\bname:\s*"([^"]+)"/ or die "layers: $file has no name\n";
  $of{$name} = $folder;
  $named{$folder} = { map { $_ => 1 } names($t, 'dependencies') };
  $later{$folder} = { map { $_ => 1 } names($t, 'devDependencies') };
  my ($allowed) = $t =~ /\ballowNative:\s*\[([^\]]*)\]/;
  $page{$name} = 1 if $t =~ /^  host:\s*\{/m;
  $native{$folder} = [ ($allowed // '') =~ /"([^"]+)"/g ];
  my ($tags) = $t =~ /\bimportSource:\s*"([a-z][^"]*)/;
  my $shows = 0;
  find({ no_chdir => 1, wanted => sub {
    if (-d && m{/(?:target|node_modules|velt_modules)$}) { $File::Find::prune = 1; return }
    return if !-f;
    $has_c{$name} = 1 if /\.(?:c|m|h)$/;
    # (A .ts or .tsx in src is one source for Velt and for a page's script; another is the page's alone.)
    return if !(/\.velt$/ || m{^\Q$folder\E/src/.*\.tsx?$}) || m{/package\.velt$};
    my $ships = m{^\Q$folder\E/src/} && !/\.test\.velt$/;
    my $all = text($_);
    my $code = bare($all);
    my $into = $ships ? \%src : \%else;
    # (What stands in a template is a text that is shown, or a program that a test writes: no import of this file.)
    (my $plain = $code) =~ s/$template/``/gs;
    # (Nor what stands between ' and ': a sentence that names a package, 'import "velvet/x" where …', is a text. An import's own name is
    # between " and ", which is gone past first, so that an apostrophe inside one begins nothing.)
    $plain =~ s/($quoted)|'(?:[^'\\\n]|\\.)*'/defined $1 ? $1 : "''"/ge;
    $into->{$folder}{$_} = 1 for $plain =~ /\b(?:from|import)\s*\(?\s*"([a-z][^"]*)"/g, $all =~ /\@jsxImportSource\s+([a-z][\w\/-]*)/g;
    # (A tag's end: only who has tags uses the package that they are from.)
    $shows ||= $ships && $plain =~ m{</[\w>]|/>};
    # An import of an app that leaves its folder; and what a package reads of an app, by an import or as a file. (The tests of packages
    # may share a file with each other: they stay in one repository.)
    my $here = dirname $_;
    my %import = map { $_ => 1 } $plain =~ /\b(?:from|import)\s*\(?\s*"(\.\.?\/[^"]+)"/g;
    for my $said (keys %import, $folder =~ m{^packages/} ? map { substr $_, 1, -1 } $code =~ /($quoted|$template)/g : ()) {
      next if $said !~ m{^(?:\.\.?/)+[\w-]};
      # (A program that is started reads from the folder of its package, an import from that of its file.)
      my $to = under($import{$said} ? $here : $folder, $said);
      next if !defined $to || $to =~ m{^\Q$folder\E(?:/|$)} || $to !~ m{^(apps|packages)/[\w-]};
      $leaves{$folder}{substr $_, 1 + length $folder} //= $said if $1 eq 'apps' || $folder =~ m{^apps/};
    }
    return if !$ships;
    # (velvet/core/wire lies below the core, for velvet/rpc too, though it has no package of its own.)
    if (m{^packages/core/src/wire(/|\.velt$)}) {
      my $own = $1 eq '/' ? qr{^\./} : qr{^\./wire/};
      $_ !~ $own and fault("packages/core/src/wire", "names $_, which isn't its own") for keys %import;
    }
    while ($code =~ /($quoted|$template)/gs) {
      my $said = substr $1, 1, -1;
      $paths{$folder}{substr $_, 1 + length $folder} //= $said
        if $said =~ m~(?:^|[\s"]|\.\./|\}/)(?:apps|packages|third_party|native-libs)/[\w\$.]~;
    }
  } }, $folder);
  ($shows ? \%src : \%else)->{$folder}{$tags} = 1 if defined $tags;
}
die "layers: no packages in $root\n" if !%of;
# An import names a package and then a module of it: the package is the longest name that it begins with, as for velt.
# (One that isn't ours is the longest that the folder's package.velt names.)
for my $by (\%src, \%else) {
  for my $folder (keys %$by) {
    my $into = $by->{$folder};
    my %theirs = map { $_ => 1 } grep { !exists $of{$_} } keys %{ $named{$folder} // {} }, keys %{ $later{$folder} // {} };
    for my $said (keys %$into) {
      my $name = $said;
      $name =~ s{/[^/]*$}{} while !exists $of{$name} && !$theirs{$name} && $name =~ m{/};
      delete $into->{$said};
      $into->{$name} = 1;
    }
  }
}
# Without comments, texts stay.
sub bare { my ($t) = @_; $t =~ s{($quoted|$template)|//[^\n]*|/\*.*?\*/}{$1 // ''}gse; $t }
# (A package of somebody else may be named by an object, `{ git: …, rev: …, path: … }`: what stands in it is no name.)
sub names { my ($t, $field) = @_; my ($in) = $t =~ /\b$field:\s*\{((?:[^{}]|\{[^{}]*\})*)\}/ or return; $in =~ s/\{[^{}]*\}/0/g; $in =~ m{(?:^|[,\s])"?([\w/-]+)"?\s*:}g }
# Where `way` leads from folder `at`, from the root on; nothing when that is outside of it.
sub under {
  my ($at, $way) = @_;
  my @at = split m{/}, $at;
  for (split m{/}, $way) { if ($_ eq '..') { return if !@at; pop @at } elsif ($_ ne '.') { push @at, $_ } }
  join '/', @at;
}
sub short { my ($n) = @_; $n =~ s{^velvet/}{}; $n }
sub row { my ($name) = @_; $of{$name} =~ m{^apps/} ? $apps : $row{short($name)} }

# (The last row is that of the packages for tests.)
my $tests = $rows[-1];
for my $name (sort keys %of) {
  my $folder = $of{$name};
  my $at = row($name);
  if (!defined $at) { push @wrong, "$folder has no place in the table of $page"; next }
  my ($src, $else, $named, $later) = map { $_->{$folder} // {} } \%src, \%else, \%named, \%later;
  for my $n (sort grep { exists $of{$_} && $_ ne $name } keys %{ { %$src, %$else } }) {
    my ($to, $s) = (row($n), short($n));
    next if !defined $to;
    my $ok = $also{short($name)}{$s} || ($may{$at}{$to} && !$may{$at}{"not $s"});
    if ($page{$n}) {
      fault("page $folder $n", "$folder imports $n, which is a page for velt build --host");
    } elsif ($folder =~ m{^packages/} && $of{$n} =~ m{^apps/}) {
      fault("app $folder $n", "$folder uses $n, which is an app");
    } elsif ($to eq $tests && $at ne $tests) {
      fault("ships $folder $n", "$folder: src uses $n, which is for tests") if $src->{$n};
    } elsif (!$ok) {
      fault("upward $folder $n", "$folder (row $at) uses $n (row $to), which is not below it");
    }
    if (!$named->{$n} && !($later->{$n} && !$src->{$n})) {
      fault("unnamed $folder $n", "$folder uses $n, and its package.velt doesn't name it" . ($later->{$n} ? ' but for tests' : ''));
    }
  }
  for my $n (sort keys %{ { %$named, %$later } }) {
    if (!$src->{$n} && !$else->{$n}) { fault("unused $folder $n", "$folder names $n and doesn't use it") if !$page{$n} }
    # (Those for tests may ship each other.)
    elsif ($named->{$n} && !$src->{$n} && $at ne $tests) { fault("ships $folder $n", "$folder: only tests, benches or tools use $n, and it is among what ships") }
  }
  for my $n (grep { exists $of{$_} && !$has_c{$_} } @{ $native{$folder} }) {
    fault("native $folder $n", "$folder: allowNative names $n, which has no code of a system");
  }
  fault("path $folder $_", "$folder/$_ knows a folder of this repository: \"" . substr($paths{$folder}{$_}, 0, 60) . '"') for sort keys %{ $paths{$folder} // {} };
  fault("leaves $folder $_", "$folder/$_ reads what lies in another's folder: \"" . substr($leaves{$folder}{$_}, 0, 60) . '"') for sort keys %{ $leaves{$folder} // {} };
}
for (sort keys %row) { push @wrong, "$page: there is no package $_" if !exists $of{"velvet/$_"} && !exists $of{$_} && !$later_on{$_} }

# A circle in what ships.
my (%done, @way);
sub walk {
  my ($n) = @_;
  if (grep { $_ eq $n } @way) {
    my @round = @way; shift @round while $round[0] ne $n;
    my ($first) = sort @round; push @round, shift @round while $round[0] ne $first;
    fault("circle $of{$first} $round[-1]", 'a circle: ' . join(' > ', @round, $first));
    return;
  }
  return if $done{$n};
  push @way, $n; walk($_) for sort grep { exists $of{$_} && $_ ne $n } keys %{ $src{$of{$n}} // {} }; pop @way;
  $done{$n} = 1;
}
walk($_) for sort keys %of;

my %listed;
for (-f $list ? split /\n/, text($list) : ()) {
  next if /^#|^\s*$/;
  if (!/^(\w+ \S+ [^\s:]+): \S/) { push @wrong, "$list: not \"<rule> <folder> <what>: <what takes it away>\": $_"; next }
  push @wrong, "$list: $1 is there twice" if $listed{$1}++;
}
print "$_\n" for @wrong;
my $bad = @wrong;
for (sort keys %fault) { if (!delete $listed{$_}) { print "$fault{$_}  [$_]\n"; $bad++ } }
for (sort keys %listed) { print "$list: \"$_\" is no fault any more: take it off the list\n"; $bad++ }
exit($bad ? 1 : 0);
