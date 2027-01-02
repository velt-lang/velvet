#!/usr/bin/env perl
# scripts/publish/moving-app.pl <version>: the package.velt of an app that takes one package of each kind at "^version": a window's, a page's, a
# server's and a game's, which between them bring most of Velvet.
use strict; use warnings;
my $version = shift;
my $native = join ', ', map { qq("velvet/$_") } qw(files gpu media platform sound text);
my $takes = join "\n", map { qq(    "velvet/$_": "^$version",) } qw(3d/water devtools kit math native/router rpc sound web/router);
print <<"END";
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "moving",
  version: "1.0.0",
  private: true,
  allowNative: [$native],
  dependencies: {
$takes
  },
};
END
