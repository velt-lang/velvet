#!/usr/bin/perl
# limit.pl <seconds> <command …>: runs the command in a process group of its own and kills the whole
# group once the time is up (exit 124), so a hung test never outlives its run. It first waits for one of
# the machine's $VELVET_SLOTS (3) places, which all worktrees share, in the order they came; the wait
# doesn't count as time. With VELVET_FIRST=1 it goes before all who wait: for the integrator's full check.
# A program of the group that takes more than $VELVET_MEMORY (1.5) GB ends it too (exit 125), before the whole machine
# stands still; a compiler may take 8, for release builds and for the tests of core, the kit and heapcount 10. On Windows
# it takes more: 10 for every build and for tune.sh's tests, 14 for release builds and core's tests, which start there only
# with 20 GB free. That is until the pinned Velt has #6744 mended, a spread of a style with many optional fields (dev.sh never
# runs two of those tests at once); $VELVET_COMPILER_MEMORY is another number for all of these. Nor may anything the command
# started be there when it ended: what is still in the group a second later is named and ended (exit 126, whatever the command's
# was). On Windows limit-windows.cs does the looking and the ending, and has all of the group run at full speed,
# not on the cores that save power; VELVET_FULL_SPEED=0 leaves that to Windows.
use strict; use warnings; use Cwd (); use Digest::SHA 'sha1_hex'; use Fcntl ':flock'; use IPC::Open2; use POSIX ':sys_wait_h'; use Time::HiRes 'time';
$SIG{CHLD} = 'DEFAULT'; # a caller that ignores it would leave nothing to wait for
$SIG{PIPE} = 'IGNORE';
my $windows = $^O =~ /^(?:msys|cygwin)$/; my ($told, $tell); # what limit-windows says, and is told
# (velt-compile: veltc's thread, whose name a program that it starts has for a moment, with all of veltc's memory.)
# (opt and llc: LLVM's, in a release build.)
my $compilers = 'veltc?|velt-compile|opt|llc|zig|cc|ld|lld|lld-link|ld\\.lld|ld64\\.lld|clang(?:\\+\\+)?(?:-\\d+)?';
# What runs, and of which package: by its name, or by the folder where it is started.
my $what = "@ARGV" . (Cwd::getcwd() =~ m{/packages/([\w-]+)$} ? " -p velvet/$1" : '');
# (On the Mac a test of velvet/files reads 2 GB at once and has them twice for a moment.)
my $most = $ENV{VELVET_MEMORY} // ($^O eq 'darwin' && $what =~ m{-p velvet/files\b|\btests/files\.test\.velt} ? 5 : 1.5); my $largest = $windows && $what =~ m{-p velvet/native\b|--release\b};
my $large = $largest ? 14 : $what =~ m{-p velvet/(?:native|kit|heapcount)\b|--release\b} ? 10 : 8;
$large = 10 if $windows && $large < 10 && $what =~ /\bvelt build\b|\btune\.sh test\b/;
$large = $ENV{VELVET_COMPILER_MEMORY} // $large;
my $s = shift; my $helper = $windows && helper(); my $slot = slot();
if ($largest && open my $f, '<', '/proc/meminfo') {
  my ($kb) = map { /^MemFree:\s+(\d+)/ } <$f>;
  if (defined $kb && $kb < 20 * 1048576) {
    printf STDERR "limit: not started, %.1f GB free, it needs 20: @ARGV\n", $kb / 1048576; exit 125;
  }
}
pipe my $wait, my $go or die;
my $pid = fork // die;
if (!$pid) {
  setpgrp; close $go; defined <$wait> or exit 130; # nobody is there to watch it
  $SIG{PIPE} = 'DEFAULT'; # what is ignored stays so in what is started
  close $wait; exec @ARGV or die "limit: $ARGV[0]: $!";
}
close $wait; watch() if $helper; syswrite $go, "\n"; close $go; # all that it starts is watched
$SIG{ALRM} = sub { print STDERR "limit: killed after ${s}s: @ARGV\n"; end(); waitpid $pid, 0; exit 124 };
$SIG{INT} = $SIG{TERM} = sub { end(); exit 130 };
alarm $s; my $look = time + 2;
until (waitpid($pid, WNOHANG) > 0) {
  select undef, undef, undef, 0.05;
  if (!$windows && time > $look) { too_large(); $look = time + 2 }
}
my $code = $? & 127 ? 128 + ($? & 127) : $? >> 8;
if ($told) {
  print $tell "done\n"; close $tell;
  if ((<$told> // '') =~ /^large (\d+) (.*\S)/) { say_large($1, $2); $code = 125 }
}
elsif (my @left = left()) { print STDERR "limit: left running: $_\n" for @left; end(); $code = 126 }
exit $code;

sub end { close $tell if $tell; kill 'KILL', -$pid }
sub say_large { my ($mb, $name) = @_; print STDERR "limit: killed, too large: $mb MB ($name): @ARGV\n" }

# Who is in the group though the command ended, and doesn't go in a second. One that ended and that nobody asked about, as in
# a container without an init, is there no longer.
sub left {
  for (my $until = time + 1; kill 0, -$pid; select undef, undef, undef, 0.05) {
    my @left = map { /^\s*(\d+)\s+(\d+)\s+([^Z\s]\S*)\s+(\S+)\s+(.*\S)/ && $1 == $pid ? "$2, for $4, $5" : () }
      `ps -axo pgid=,pid=,stat=,etime=,command= 2>/dev/null` or return;
    return @left if time > $until;
  }
  return;
}

# limit-windows, built once for each of its versions.
sub helper {
  (my $source = $0) =~ s/limit\.pl$/limit-windows.cs/;
  open my $f, '<', $source or return 0; my $text = do { local $/; <$f> };
  my $dir = "$ENV{HOME}/.cache/velvet-slots"; my $exe = sprintf '%s/limit-%s.exe', $dir, substr sha1_hex($text), 0, 12;
  return $exe if -e $exe;
  system 'mkdir', '-p', $dir; my $new = "$dir/new-$$.exe";
  my ($csc) = glob '/c/Windows/Microsoft.NET/Framework64/v4*/csc.exe';
  chomp(my ($out, $in) = map { `cygpath -w '$_'` } $new, $source);
  my $said = $csc ? `'$csc' -nologo -optimize '-out:$out' '$in' 2>&1` : 'no csc.exe';
  return $exe if -e $new && rename($new, $exe) || -e $exe;
  print STDERR "limit: no limit of memory: $said\n"; return 0;
}
sub watch {
  open my $f, '<', "/proc/$pid/winpid" or return; chomp(my $id = <$f>);
  open2($told, $tell, $helper, $id, $most, $large, $compilers);
  return if (<$told> // '') =~ /^ready/;
  print STDERR "limit: no limit of memory: limit-windows gave up\n"; $told = $tell = undef;
}

sub too_large {
  for (`ps -axo pgid=,rss=,comm= 2>/dev/null`) {
    my ($group, $kb, $name) = /^\s*(\d+)\s+(\d+)\s+(.*\S)/ or next;
    $name =~ s{(^|/)\(([^/]*)\)$}{$1$2}; # so ps writes one that is just ending
    next if $group != $pid || $kb < ($name =~ m{(?:^|/)(?:$compilers)$} ? $large : $most) * 1048576;
    say_large(int($kb / 1024), $name); end(); waitpid $pid, 0; exit 125;
  }
}

# A lock ends with this process, however it ends; the command doesn't inherit it.
sub slot {
  my $dir = "$ENV{HOME}/.cache/velvet-slots"; system 'mkdir', '-p', $dir;
  # Only the first in the queue looks for a place, or whoever came last could be the one who gets it.
  my $me = sprintf '%017.6f-%d', $ENV{VELVET_FIRST} ? 1 : time, $$; my $line = "$dir/queue"; mkdir $line;
  open my $ticket, '>', "$line/$me" or die "limit: $line/$me: $!"; flock $ticket, LOCK_EX;
  while (1) {
    if (!first($line, $me)) { select undef, undef, undef, 0.2; next }
    for my $i (1 .. ($ENV{VELVET_SLOTS} // 3)) {
      open my $f, '>', "$dir/$i" or die "limit: $dir/$i: $!";
      if (flock $f, LOCK_EX | LOCK_NB) { unlink "$line/$me"; return $f }
    }
    select undef, undef, undef, 0.2;
  }
}
# Nobody alive came before `$me`. A ticket that isn't locked is of one who was killed.
sub first {
  my ($line, $me) = @_; opendir my $d, $line or return 1;
  for my $other (sort grep { /^\d/ } readdir $d) {
    return 1 if $other ge $me;
    open my $f, '<', "$line/$other" or next;
    return 0 unless flock $f, LOCK_EX | LOCK_NB;
    unlink "$line/$other";
  }
  return 1;
}
