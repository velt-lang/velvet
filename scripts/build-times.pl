#!/usr/bin/perl
# build-times.pl: reads what scripts/build-times.sh measured. Its first form is for that script, the second for people:
#   --read <log> <velt> <program> <run> <step> <exit code> <seconds>   one line of TSV from what `velt … --timings` printed
#   --head                                                             the names of its columns
#   <a.tsv> [b.tsv …]                                                  one table, the compilers below each other for each step
# In the table are the seconds of the faster run, and by how many percent the slower one took longer. The memory is the most that
# the compiler had taken by the end of the check, of lowering (with the optimizer) and of all; not zig's, clang's or the linker's.
use strict; use warnings;
my @columns = qw(velt program run step code seconds cpu check rounds over lower code_s link peak_check peak_lower peak functions cached std_lines our_lines);
my $mode = $ARGV[0] // '';
if ($mode eq '--head') { print join("\t", @columns), "\n"; exit }
if ($mode eq '--read') { shift; print join("\t", map { $_ // '' } one(@ARGV)), "\n"; exit }
die "build-times.pl: which file?\n" unless @ARGV;
table(@ARGV);

sub one {
  my ($log, $velt, $program, $run, $step, $code, $seconds) = @_;
  my (%ms, %peak, %n); my ($over, $most) = (0, 0);
  open my $f, '<', $log or die "$log: $!";
  while (<$f>) {
    $over++ if /^velt-sema: started over for:/;
    $n{told}++ if /^velt-sema:   round: / && !/ x\d+$/;
    $n{std} = $1 if /^velt: (\d+) std lines loaded/;
    $n{ours} = $1 if /^velt: (\d+) other lines loaded/;
    $n{rounds} = $1 if /^velt: (\d+) sema rounds/;
    # A stage; what it is made of stands further in, and isn't added.
    next unless /^velt: ([a-z][a-z ]*?)\s+([\d.]+) ms\s*(?:\((.*)\))?/;
    my ($stage, $ms, $more) = ($1, $2, $3 // '');
    $ms{$stage} += $ms;
    ($n{cached}, $n{functions}) = ($1, $2) if $more =~ /(\d+) of (\d+) functions/;
    $n{functions} = $1 if $stage eq 'codegen' && !defined $n{functions} && $more =~ /(\d+) functions/;
    $n{cpu} = $1 if $stage eq 'total' && $more =~ /cpu (\d+) ms/;
    $most = $1 if $more =~ /peak (\d+) MB/ && $1 > $most;
    $peak{$stage} = $most;
  }
  my $s = sub { my $sum; for (@_) { $sum = ($sum // 0) + $ms{$_} if defined $ms{$_} } defined $sum ? sprintf('%.1f', $sum / 1000) : undef };
  return ($velt, $program, $run, $step, $code, sprintf('%.1f', $seconds), defined $n{cpu} ? sprintf('%.1f', $n{cpu} / 1000) : undef,
    $s->('sema'), $n{rounds} // $n{told}, $over, $s->('lower', 'verify', 'optimize'), $s->('codegen'), $s->('link'),
    $peak{sema}, $peak{optimize} // $peak{lower}, $most || undef, @n{qw(functions cached std ours)});
}

sub table {
  my (%rows, @order, @velts, %seen);
  for my $file (@_) {
    open my $f, '<', $file or die "$file: $!";
    while (<$f>) {
      print and next if /^#/;
      chomp; my %r; @r{@columns} = split /\t/, $_, -1;
      next if $r{velt} eq 'velt';
      my $key = "$r{program}\t$r{step}";
      push @order, $key unless $seen{$key}++;
      push @velts, $r{velt} unless $seen{"velt $r{velt}"}++;
      push @{ $rows{$key}{$r{velt}} }, \%r;
    }
  }
  my @names = ('program', 'step', 'velt', 's', 'apart', 'check', 'rounds', 'over', 'lower', 'code', 'link', 'GB check', 'GB lower', 'GB', 'functions', 'cached', 'std', 'ours');
  my @out = (\@names);
  for my $key (@order) {
    for my $velt (@velts) {
      my @runs = sort { $a->{seconds} <=> $b->{seconds} } @{ $rows{$key}{$velt} // next };
      my ($r, $last) = @runs[0, -1];
      my $gb = sub { length $r->{$_[0]} ? sprintf('%.2f', $r->{$_[0]} / 1024) : '' };
      push @out, [split(/\t/, $key), $velt, $r->{seconds} . ($r->{code} ? ' REFUSED' : ''),
        @runs > 1 && $r->{seconds} > 0 ? sprintf('%.0f %%', 100 * ($last->{seconds} / $r->{seconds} - 1)) : '',
        @$r{qw(check rounds over lower code_s link)}, $gb->('peak_check'), $gb->('peak_lower'), $gb->('peak'), @$r{qw(functions cached std_lines our_lines)}];
    }
  }
  my @wide = map { my $c = $_; my $w = 0; for (@out) { my $l = length($_->[$c] // ''); $w = $l if $l > $w } $w } 0 .. $#names;
  for my $row (@out) {
    my $text = join '  ', map { sprintf($_ < 3 ? "%-$wide[$_]s" : "%$wide[$_]s", $row->[$_] // '') } 0 .. $#names;
    $text =~ s/\s+$//; print "$text\n";
  }
}
