#!/usr/bin/perl
# pe.pl dress <program.exe> <new.exe> <picture.png ...>: a copy of a Windows program that opens no console window, with an icon
# (its sizes, PNGs of 16 to 256 pixels a side) and what Explorer tells of a file: $title, $about, $version and $name from
# the environment.
# pe.pl tell <program.exe>: what such a file says of itself, a line each: windowed or console, icon, version, the libraries it asks for.
# Velt's linker makes console programs only and takes no resources, so they are put into the finished file: a section more at
# its end, and one number changed. The format: https://learn.microsoft.com/windows/win32/debug/pe-format.
use strict; use warnings; use Encode qw(decode encode);
binmode STDOUT, ':utf8';
use constant { ICON => 3, GROUP => 14, VERSION => 16, ENGLISH => 0x409, CONSOLE => 3, WINDOWED => 2 };

sub slurp { my $f = shift; open my $h, '<:raw', $f or die "pe.pl: $f: $!\n"; local $/; <$h> }
sub u16 { unpack 'v', substr($_[0], $_[1], 2) }
sub u32 { unpack 'V', substr($_[0], $_[1], 4) }
sub up { my ($n, $to) = @_; $n % $to ? $n + $to - $n % $to : $n }
sub wide { encode('UTF-16LE', $_[0]) }

# Where the headers of a program are, and its sections.
sub headers {
  my $exe = shift;
  my $pe = substr($exe, 0, 2) eq 'MZ' ? u32($exe, 0x3c) : -1;
  die "pe.pl: that is no program for 64-bit Windows\n"
    if $pe < 0 || length $exe < $pe + 264 || substr($exe, $pe, 4) ne "PE\0\0" || u16($exe, $pe + 24) != 0x20b;
  my ($n, $table) = (u16($exe, $pe + 6), $pe + 24 + u16($exe, $pe + 20));
  my @sections = map { my $at = $table + 40 * $_;
    { size => u32($exe, $at + 8), rva => u32($exe, $at + 12), raw => u32($exe, $at + 16), file => u32($exe, $at + 20) } } 0 .. $n - 1;
  return { pe => $pe, opt => $pe + 24, table => $table, sections => \@sections };
}

# A block of a VERSIONINFO: its length, its value's length, whether that is text, its name, and what is in it.
sub block {
  my ($name, $text, $value, @inside) = @_;
  my $b = wide("$name\0"); $b .= "\0\0" if (6 + length $b) % 4;
  $b .= $value;
  for (@inside) { $b .= "\0" x (up(6 + length $b, 4) - 6 - length $b); $b .= $_ }
  return pack('vvv', 6 + length $b, $text ? length($value) / 2 : length $value, $text) . $b;
}
sub version_of {
  my %says = @_;
  my ($a, $b, $c) = $says{version} =~ /^(\d+)\.(\d+)\.(\d+)/ or die "pe.pl: no version like 1.2.3: $says{version}\n";
  my @number = ($a << 16 | $b, $c << 16);
  my $fixed = pack 'V13', 0xFEEF04BD, 0x10000, @number, @number, 0x3F, 0, 0x40004, 1, 0, 0, 0;
  my @lines = map { block($_->[0], 1, wide("$_->[1]\0")) } (
    [FileDescription => $says{title}], [ProductName => $says{title}], [Comments => $says{about}], [FileVersion => $says{version}],
    [ProductVersion => $says{version}], [InternalName => $says{name}], [OriginalFilename => "$says{title}.exe"]);
  return block('VS_VERSION_INFO', 0, $fixed,
    block('StringFileInfo', 1, '', block('040904b0', 1, '', @lines)),
    block('VarFileInfo', 1, '', block('Translation', 0, pack('vv', ENGLISH, 1200))));
}

# The section of resources that begins at $rva: [type, id, bytes] each. A tree by type, id and language; then where the bytes
# are; then the bytes.
sub resources {
  my ($rva, @all) = @_;
  my %types; push @{$types{$_->[0]}}, $_ for @all;
  my @types = sort { $a <=> $b } keys %types;
  my $dir = sub { pack('VVvvvv', 0, 0, 0, 0, 0, scalar @_) . join '', map { pack 'VV', @$_ } @_ };
  my $names = 16 + 8 * @types;                              # the types' own folders begin here,
  my $languages = $names + 16 * @types + 8 * @all;          # those of each resource here,
  my $places = $languages + 24 * @all;                      # and here where its bytes are
  my $bytes = up($places + 16 * @all, 8);
  my ($root, $ids, $langs, $where, $data, $i, @types_at) = ('', '', '', '', '', 0);
  for my $t (@types) {
    push @types_at, [$t, 0x80000000 | ($names + length $ids)];
    my @of;
    for my $r (sort { $a->[1] <=> $b->[1] } @{$types{$t}}) {
      push @of, [$r->[1], 0x80000000 | ($languages + 24 * $i)];
      $langs .= $dir->([ENGLISH, $places + 16 * $i]);
      $where .= pack 'VVVV', $rva + $bytes + length $data, length $r->[2], 0, 0;
      $data .= $r->[2]; $data .= "\0" x (up(length $data, 8) - length $data);
      $i++;
    }
    $ids .= $dir->(@of);
  }
  my $tree = $dir->(@types_at) . $ids . $langs . $where;
  return $tree . "\0" x ($bytes - length $tree) . $data;
}

sub dress {
  my ($from, $to, @pictures) = @_;
  my %says = map { my $t = $ENV{$_} // ''; $t ne '' or die "pe.pl: \$$_ says nothing\n"; $_ => decode('UTF-8', $t) } qw(title about version name);
  my $exe = slurp($from); my $h = headers($exe); my $opt = $h->{opt};
  die "pe.pl: $from has resources already\n" if u32($exe, $opt + 112 + 16);
  die "pe.pl: $from is signed: a change would break that\n" if u32($exe, $opt + 112 + 32);
  my ($align, $file_align) = (u32($exe, $opt + 32), u32($exe, $opt + 36));
  my $entry = $h->{table} + 40 * @{$h->{sections}};
  my $first = (sort { $a <=> $b } grep { $_ } map { $_->{raw} ? $_->{file} : 0 } @{$h->{sections}})[0];
  my $room = $first < u32($exe, $opt + 60) ? $first : u32($exe, $opt + 60);
  die "pe.pl: $from has no room for a section more\n" if $entry + 40 > $room || substr($exe, $entry, 40) =~ /[^\0]/;

  my ($group, $n, @all) = ('', 0);
  for my $f (@pictures) {
    my $png = slurp($f);
    my ($w, $high) = substr($png, 0, 16) eq "\x89PNG\r\n\x1a\n\0\0\0\rIHDR" ? unpack('NN', substr($png, 16, 8)) : (0, 0);
    die "pe.pl: $f: a square PNG of at most 256 pixels a side is wanted\n" if !$w || $w != $high || $w > 256;
    $n++;
    $group .= pack 'CCCCvvVv', $w & 255, $w & 255, 0, 0, 1, 32, length $png, $n; # (256 is written as 0)
    push @all, [ICON, $n, $png];
  }
  die "pe.pl: no picture\n" if !$n;
  push @all, [GROUP, 1, pack('vvv', 0, 1, $n) . $group], [VERSION, 1, version_of(%says)];

  my $rva = 0;
  for (@{$h->{sections}}) { my $s = $_->{size} > $_->{raw} ? $_->{size} : $_->{raw}; my $end = up($_->{rva} + $s, $align); $rva = $end if $end > $rva }
  my $section = resources($rva, @all); my $size = length $section;
  $section .= "\0" x (up($size, $file_align) - $size);
  $exe .= "\0" x (up(length $exe, $file_align) - length $exe);
  substr($exe, $entry, 40) = pack 'a8VVVVVVvvV', '.rsrc', $size, $rva, length $section, length $exe, 0, 0, 0, 0, 0x40000040;
  substr($exe, $h->{pe} + 6, 2) = pack 'v', 1 + @{$h->{sections}};
  substr($exe, $opt + 8, 4) = pack 'V', u32($exe, $opt + 8) + length $section;
  substr($exe, $opt + 56, 4) = pack 'V', up($rva + $size, $align);
  substr($exe, $opt + 64, 4) = pack 'V', 0; # no sum: only drivers need one
  substr($exe, $opt + 68, 2) = pack 'v', WINDOWED;
  substr($exe, $opt + 112 + 16, 8) = pack 'VV', $rva, $size;
  open my $out, '>:raw', $to or die "pe.pl: $to: $!\n";
  print $out $exe, $section; close $out or die "pe.pl: $to: $!\n";
}

sub tell_all {
  my $exe = slurp(shift); my $h = headers($exe); my $opt = $h->{opt};
  my $at = sub { my $rva = shift;
    for (@{$h->{sections}}) { return $rva - $_->{rva} + $_->{file} if $rva >= $_->{rva} && $rva < $_->{rva} + $_->{raw} }
    die "pe.pl: nothing at $rva\n" };
  my $kind = u16($exe, $opt + 68);
  print $kind == WINDOWED ? "windowed\n" : $kind == CONSOLE ? "console\n" : "subsystem $kind\n";
  if (my $rva = u32($exe, $opt + 112 + 16)) {
    my $base = $at->($rva); my $list;
    $list = sub { my ($d, @way) = @_;
      for my $i (0 .. u16($exe, $base + $d + 12) + u16($exe, $base + $d + 14) - 1) {
        my ($id, $next) = (u32($exe, $base + $d + 16 + 8 * $i), u32($exe, $base + $d + 20 + 8 * $i));
        if ($next & 0x80000000) { $list->($next & 0x7fffffff, @way, $id); next }
        my $data = substr $exe, $at->(u32($exe, $base + $next)), u32($exe, $base + $next + 4);
        print "icon $1\n" if $way[0] == ICON && ($data =~ /^\x89PNG/) && join('x', unpack 'NN', substr $data, 16, 8) =~ /(.*)/;
        if ($way[0] == VERSION) {
          my $text = decode('UTF-16LE', length($data) % 2 ? substr($data, 0, -1) : $data);
          print "$1: $2\n" while $text =~ /(FileDescription|ProductName|Comments|FileVersion|ProductVersion|InternalName|OriginalFilename)\0+([^\0]+)/g;
        }
      } };
    $list->(0);
  }
  if (my $rva = u32($exe, $opt + 112 + 8)) {
    for (my $i = $at->($rva); u32($exe, $i + 12); $i += 20) {
      my $name = $at->(u32($exe, $i + 12));
      print 'needs ', lc substr($exe, $name, index($exe, "\0", $name) - $name), "\n";
    }
  }
}

my $what = shift // '';
if ($what eq 'dress' && @ARGV > 2) { dress(@ARGV) }
elsif ($what eq 'tell' && @ARGV == 1) { tell_all(@ARGV) }
else { print STDERR "usage: pe.pl dress <program.exe> <new.exe> <picture.png ...> | pe.pl tell <program.exe>\n"; exit 2 }
