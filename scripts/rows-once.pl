#!/usr/bin/env perl
# scripts/rows-once.pl [--mend] [folder]: refuses a row that stands twice in a list of breaks (mutations.txt, breaks.txt and those that end so, in the
# whole repository). A merge of two branches that both hold it puts it there twice, without a conflict, and its break is then tried twice.
# --mend: takes the later ones out. `folder`: another repository than this one.
use strict; use warnings;
use File::Basename 'dirname';
use File::Find 'find';
my $mend = @ARGV && $ARGV[0] eq '--mend' ? shift : '';
my $root = @ARGV ? shift : dirname($0) . '/..';
chdir $root or die "rows-once: no folder $root\n";
my @lists;
find({ no_chdir => 1, preprocess => sub { sort grep { !/^(target|node_modules|third_party|\.git)$/ } @_ }, wanted => sub {
  push @lists, s{^\./}{}r if /(?:mutations|breaks)\.txt$/ && -f;
} }, '.');
my $bad = 0;
for my $list (@lists) {
  open my $in, '<:raw', $list or die "rows-once: can't read $list: $!\n";
  my (%first, @kept, $out);
  while (my $line = <$in>) {
    my $row = $line =~ s/\s+$//r;
    if ($row ne '' && $row !~ /^#/) {
      if (my $at = $first{$row}) {
        if ($mend) { $out++; next }
        print "$list:$.: this row stands in line $at already (scripts/rows-once.pl --mend takes it out)\n";
        $bad = 1;
      }
      $first{$row} //= $.;
    }
    push @kept, $line;
  }
  close $in;
  next if !$out;
  open my $to, '>:raw', $list or die "rows-once: can't write $list: $!\n";
  print $to @kept;
  close $to or die "rows-once: can't write $list: $!\n";
}
exit $bad;
