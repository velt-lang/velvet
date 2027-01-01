#!/usr/bin/env perl
# scripts/rename/rename.pl: gives Velvet's packages their new names, in every file that Git knows: velvet-x becomes velvet/x. It is run once on
# a branch whose files are all committed, and commits nothing itself. A second run changes nothing. Before two branches are merged it is run
# on both, so that both sides have made the same change. After it: scripts/rename/after.sh, which sets the files' form and the lock file.
use strict; use warnings;
use File::Basename 'dirname';
chdir dirname($0) . '/../..' or die "rename: no repository\n";

# ---- The names: what is told apart from "velvet-x becomes velvet/x". ----
my $between = '/';                                      # '-' if the slash is not to be
my %other = (                                           # these get another name, which may have several parts
  core => 'native',
  web => 'wasm',
  'code-json' => 'code/json',
  'code-languages' => 'code/languages',
  # What the 3D engine is given beside itself.
  (map { $_ => "scene3d/$_" } qw(characters crowd figure fine game level-view levels materials particles physics plants ragdoll sequences water ways)),
);
my %folder = (core => 'native', web => 'wasm');         # these folders in packages/ get another name; the rest stay
# These modules would be in the way of a name: velvet/scene3d/fine is a package now, and can't be a file of velvet/scene3d too.
my %module = (
  'packages/scene3d/src/fine' => 'packages/scene3d/src/fine_draws',
  'packages/scene3d/src/levels' => 'packages/scene3d/src/piece_levels',
);
# A name that is in the new form already, and all below it: ('scene3d' => '3d') is all that a second run takes.
my %then = ();
my $whole = 'native';                                   # what `velvet` alone was: that package goes, and who took it takes this one
my $gone = 'ui';                                        # its folder
my @names = qw(a11y canvas3d characters code code-json code-languages core crowd devtools figure files fine game golden gpu heapcount kit layout
  level-view levels lsp materials math media packs particles physics plants platform ragdoll reactive scene scene3d sequences sound testkit
  text textmate threads tune water ways web workbench);

# ---- What keeps its old name. ----
# Files that tell what was, or are somebody else's; and this folder.
my $kept = qr{^(?:docs/spikes/|parked/|scripts/rename/|scripts/rename-to-velvet\.py$|velt\.lock\.json$)};
# Two programs are called like their packages; people type these names, and one stands in the settings of their checkouts.
my $programs = qr{^packages/(?:levels|packs)/(?:src/command|src/list|src/file-parts|src/kind|tests/command\.test|tests/tool\.test|tools/velvet-\w+)\.velt$};
my @same = (
  qr{tools/velvet-(?:levels|packs)\b},
  qr{velvet-(?:levels|packs)(?=\s+(?:list|join|make|check|unpack)\b|`, the tool|\.driver)},
  qr{(?<=merge=)velvet-levels},
  # A folder in the user's settings: another one would lose what they have.
  qr{(?<=\$\{settings\}/)velvet-code\b},
  # What a language server is told of who asks.
  qr{(?<=client: ")velvet-code(?=")},
  qr{(?<=options\.client \?\? ")velvet-lsp(?=")},
);

my $list = join '|', map { quotemeta } sort { length $b <=> length $a } @names;
sub named { my ($n) = @_; "velvet$between" . ($other{$n} // $n) }
my $alone = "velvet$between$whole";

sub git { open my $in, '-|', 'git', @_ or die "rename: git: $!\n"; local $/ = "\0"; my @all = map { chomp; $_ } <$in>; close $in or die "rename: git @_ failed\n"; @all }
sub run { system(@_) == 0 or die "rename: @_ failed\n" }
sub text { my ($file) = @_; open my $in, '<:raw', $file or die "rename: can't read $file: $!\n"; local $/; <$in> // '' }
sub put { my ($file, $t) = @_; open my $out, '>:raw', $file or die "rename: can't write $file: $!\n"; print $out $t; close $out or die "rename: $file: $!\n" }

die "rename: commit first: there are changes\n" if grep { !m{^\?\?} } git('status', '--porcelain', '-z');

# ---- Folders. ----
run('git', 'rm', '-rq', "packages/$gone") if -e "packages/$gone/package.velt";
for my $n (sort keys %folder) {
  next if !-e "packages/$n/package.velt";
  die "rename: packages/$folder{$n} is there already\n" if -e "packages/$folder{$n}/package.velt";
  # (What a build left there isn't Git's, and would stay behind as a folder that looks like a package.)
  rename "packages/$n/target", "packages/$n.target" if -e "packages/$n/target";
  run('git', 'mv', "packages/$n", "packages/$folder{$n}");
  rename "packages/$n.target", "packages/$folder{$n}/target" if -e "packages/$n.target";
  rmdir "packages/$n";
}
for my $file (sort keys %module) { run('git', 'mv', "$file.velt", "$module{$file}.velt") if -e "$file.velt" }

# ---- Texts. ----
my $changed = 0;
for my $file (git('ls-files', '-z')) {
  next if $file =~ $kept || -l $file || !-f $file;
  my $was = text($file);
  next if $was =~ /\0/;
  my $t = $was;
  $t =~ s{\bpackages/($gone|@{[join '|', sort keys %folder]})(?![\w-])}{'packages/' . ($1 eq $gone ? $whole : $folder{$1})}ge;
  # (In the programs' own files an import is one of the package, and all else is the program.)
  my $program = $file =~ $programs;
  $t =~ s{((?:from|import)\s*\(?\s*")velvet-($list)(?=["/])}{$1 . named($2)}ge if $program;
  my @hidden;
  for my $keep (@same, $program ? qr{velvet-(?:levels|packs)\b} : ()) { $t =~ s{($keep)}{push @hidden, $1; "\x01$#hidden\x02"}ge }
  $t =~ s{(?<![\w-])velvet-($list)(?![\w-])}{named($1)}ge;
  $t =~ s{\x01(\d+)\x02}{$hidden[$1]}g;
  for my $n (sort keys %then) { $t =~ s{(?<![\w-])velvet/\Q$n\E(?![\w-])}{velvet/$then{$n}}g }
  for my $m (sort keys %module) {
    my ($in, $n, $to) = (dirname($m), $m =~ m{([^/]+)$}, $module{$m} =~ m{([^/]+)$});
    $t =~ s{\Q$m\E(?=\.velt\b)}{$module{$m}}g;
    # (An import of it, from where this file lies; and where a comment names it.)
    $t =~ s{("\.\.?/(?:[\w./-]*/)?)\Q$n\E(?=")}{ my $way = $1; under(dirname($file), substr($way, 1) . $n) eq $m ? $way . $to : "$way$n" }ge;
    $t =~ s{(?<![\w/-])\Q$n\E(?=\.velt\b)}{$to}g if index($file, "$in/") == 0;
  }
  $t = alone($file, $t);
  $t = manifest($t) if $file =~ m{(?:^|/)package\.velt$};
  # Each file begins with the name of its package.
  for my $n (sort keys %folder) { $t =~ s{\A((?:/\*\* \@jsxImportSource \S+ \*/\n\n?)?(?://|/\*) )\Q$n\E(?=[ :,])}{$1$folder{$n}} if $file =~ m{^packages/$folder{$n}/} }
  next if $t eq $was;
  put($file, $t);
  $changed++;
}
print "rename: $changed files\n";

# `velvet` as a package's whole name: where it is imported, named or told of as one.
sub alone {
  my ($file, $t) = @_;
  $t =~ s{((?:\bfrom|\bimport)\s*\(?\s*\\?")velvet(?=\\?"|/jsx-runtime)}{$1$alone}g;
  $t =~ s{(\bimportSource: \\?")velvet(?=\\?")}{$1$alone}g;
  $t =~ s{(\@jsxImportSource )velvet(?![\w/-])}{$1$alone}g;
  # (A key without quotes gets them, as the name has a slash.)
  $t =~ s{(?<![\w/"'-])velvet: (?=\\?"(?:workspace|\^|\$)|\{ path)}{"$alone": }g if $file !~ m{^scripts/velvet-version};
  $t =~ s{`velvet`}{`$alone`}g;
  # The tools that write imports into an app's files have the name as a text.
  $t =~ s{"velvet"}{"$alone"}g if $file =~ m{^packages/tune/};
  $t;
}

# The names in a list stand in the order of the alphabet, each once.
sub manifest {
  my ($t) = @_;
  $t =~ s<(\b(?:dependencies|devDependencies): \{)([^{}]*)(?=\})><$1 . ordered($2)>ge;
  # (What ships and is named for the tests as well stands among what ships alone.)
  if (my ($ships) = $t =~ /\bdependencies: \{([^{}]*)\}/) {
    my %ships = map { $_ => 1 } $ships =~ /"([^"]+)":/g;
    $t =~ s<(\bdevDependencies: \{)([^{}]*)(?=\})><my ($a, $in) = ($1, $2); $a . without($in, \%ships)>ge;
  }
  $t =~ s<(\ballowNative: \[)([^\[\]]*)(?=\])><$1 . ordered($2)>ge;
  $t;
}
sub ordered {
  my ($in) = @_;
  return $in if $in =~ m{//};
  my ($before, $after) = $in =~ /^(\s*).*?(,?\s*)$/s;
  my %seen;
  my @all = grep { /\S/ && !$seen{$_}++ } map { s/^\s+|\s+$//gr } split /,/, $in;
  my $lines = $in =~ /\n/;
  my $key = sub { $_[0] =~ s/^"//r };
  $before . join($lines ? ",$before" : ', ', sort { $key->($a) cmp $key->($b) } @all) . $after;
}
sub without {
  my ($in, $ships) = @_;
  for my $n (keys %$ships) { $in =~ s{\s*"\Q$n\E": "[^"]*"(?:,|(?=\s*$))}{} }
  $in;
}

# Where `way` leads from folder `at`.
sub under {
  my ($at, $way) = @_;
  my @at = split m{/}, $at;
  for (split m{/}, $way) { if ($_ eq '..') { pop @at } elsif ($_ ne '.') { push @at, $_ } }
  join '/', @at;
}
