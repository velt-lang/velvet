# The states of the editor's parts for playing

All of it is made up: nothing was built or started. This branch isn't for merging.

- `states.json`: the data of all 27 states, in the names of `packages/workbench/src/status/status.velt`. Times are ms since it was made.
- The pictures: 1440 x 900 points, two pixels a point.

| State | | |
|---|---|---|
| Building nothing known | [dark](dark/building-nothing-known.png) | [light](light/building-nothing-known.png) |
| Building the last one took 20 s | [dark](dark/building-the-last-one-took-20-s.png) | [light](light/building-the-last-one-took-20-s.png) |
| Checking | [dark](dark/checking.png) | [light](light/checking.png) |
| Compiling | [dark](dark/compiling.png) | [light](light/compiling.png) |
| Ended by a signal | [dark](dark/ended-by-a-signal.png) | [light](light/ended-by-a-signal.png) |
| Ended with 101 | [dark](dark/ended-with-101.png) | [light](light/ended-with-101.png) |
| Failed | [dark](dark/failed.png) | [light](light/failed.png) |
| Linking | [dark](dark/linking.png) | [light](light/linking.png) |
| Live | [dark](dark/live.png) | [light](light/live.png) |
| Live needs a restart | [dark](dark/live-needs-a-restart.png) | [light](light/live-needs-a-restart.png) |
| Live paused | [dark](dark/live-paused.png) | [light](light/live-paused.png) |
| Live the last change failed | [dark](dark/live-the-last-change-failed.png) | [light](light/live-the-last-change-failed.png) |
| Live updating | [dark](dark/live-updating.png) | [light](light/live-updating.png) |
| Messages | [dark](dark/messages.png) | [light](light/messages.png) |
| Much to do | [dark](dark/much-to-do.png) | [light](light/much-to-do.png) |
| Nothing to play | [dark](dark/nothing-to-play.png) | [light](light/nothing-to-play.png) |
| Off | [dark](dark/off.png) | [light](light/off.png) |
| Packages | [dark](dark/packages.png) | [light](light/packages.png) |
| Running | [dark](dark/running.png) | [light](light/running.png) |
| Running changed since | [dark](dark/running-changed-since.png) | [light](light/running-changed-since.png) |
| Running optimised | [dark](dark/running-optimised.png) | [light](light/running-optimised.png) |
| Several at once | [dark](dark/several-at-once.png) | [light](light/several-at-once.png) |
| Starting | [dark](dark/starting.png) | [light](light/starting.png) |
| Stopped | [dark](dark/stopped.png) | [light](light/stopped.png) |
| Stopping | [dark](dark/stopping.png) | [light](light/stopping.png) |
| Waiting for another | [dark](dark/waiting-for-another.png) | [light](light/waiting-for-another.png) |
| Waiting for the yes | [dark](dark/waiting-for-the-yes.png) | [light](light/waiting-for-the-yes.png) |

| Closer | | |
|---|---|---|
| Details compiling | [dark](closer/details-compiling-dark.png) | [light](closer/details-compiling-light.png) |
| Details live the last change failed | [dark](closer/details-live-the-last-change-failed-dark.png) | [light](closer/details-live-the-last-change-failed-light.png) |
| Details several at once | [dark](closer/details-several-at-once-dark.png) | [light](closer/details-several-at-once-light.png) |
| Narrow compiling | [dark](closer/narrow-compiling-dark.png) | [light](closer/narrow-compiling-light.png) |
| Narrow failed | [dark](closer/narrow-failed-dark.png) | [light](closer/narrow-failed-light.png) |
| Rail | [dark](closer/rail-dark.png) | [light](closer/rail-light.png) |

| The whole editor | | |
|---|---|---|
| A file open | [dark](editor/a-file-open-dark.png) | [light](editor/a-file-open-light.png) |
| Find a file | [dark](editor/find-a-file-dark.png) | [light](editor/find-a-file-light.png) |
| Palette | [dark](editor/palette-dark.png) | [light](editor/palette-light.png) |
| Play change failed | [dark](editor/play-change-failed-dark.png) | [light](editor/play-change-failed-light.png) |
| Play live | [dark](editor/play-live-dark.png) | [light](editor/play-live-light.png) |
| Play off | [dark](editor/play-off-dark.png) | [light](editor/play-off-light.png) |
| Search | [dark](editor/search-dark.png) | [light](editor/search-light.png) |
| Values | [dark](editor/values-dark.png) | [light](editor/values-light.png) |

The page itself, with all of them to choose from, in `apps/code`: `velt run src/states.velt`.

The pictures anew, in `apps/code`: `velt run tools/state-pictures.velt -- ../../design/states`, and with names of states behind that only these.
