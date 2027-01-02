#!/usr/bin/env perl
# scripts/publish/until.pl [--packages] [folder]: the places in our texts that are true only until Velvet and Velt 0.7.0 are out (docs/epics/E15-publish-day.md): each
# with its file and line, and 1 where there is one. 2: it couldn't look everywhere, which says nothing. --packages: in the README.md of each published package alone. Those go out with the package and are
# never changed again, so they have to be right before the commit is frozen; all others follow when it is out.
use strict; use warnings;
my $packages = @ARGV && $ARGV[0] eq '--packages' ? shift : 0;
# (What `die` ends with is the system's last fault, which may be 1 as well.)
$SIG{__DIE__} = sub { print STDERR @_; exit 2 };
chdir(shift // '.') or die "until: no such folder\n";
sub text { my ($file) = @_; open my $in, '<:raw', $file or die "until: can't read $file: $!\n"; local $/; my $t = <$in>; $t =~ s/\r//g; $t }
my @said = (
  qr/isn't in the package yet/, qr/checkout of (?:Velvet's|this) repository/, qr/until Velvet's packages are in/i, qr/in no registry (?:before|yet)/,
  qr/until (?:it is in Velt's registry|Velt 0\.7\.0)/i, qr/(?:Velt's next compiler|a coming Velt|a later Velt)/, qr/nothing is released/i,
);
my @files = map { s/package\.velt$/README.md/r } grep { text($_) !~ /^  private: true,/m } glob 'packages/*/package.velt';
@files or die "until: no published package here\n";
push @files, 'README.md', glob('docs/*.md'), 'docs/framework/README.md', glob('apps/*/README.md') if !$packages;
my $found = 0;
for my $file (@files) {
  my $text = text($file);
  # (A sentence may go on in the next line.)
  my %at;
  for my $one (@said) {
    my $form = "$one" =~ s/ /\\s+/gr;
    while ($text =~ /($form)/g) {
      my ($from, $words) = ($-[0], $1);
      $at{1 + (substr($text, 0, $from) =~ tr/\n//)} = $words =~ s/\s+/ /gr;
    }
  }
  for (sort { $a <=> $b } keys %at) { print "$file:$_: \"$at{$_}\"\n"; $found++ }
}
print "until: nothing is said that ends on the day\n" if !$found;
exit($found ? 1 : 0);
