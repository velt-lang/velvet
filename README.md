# The code editor

![The whole window](editor/window.png)

`apps/code` with its own plugins, drawn on a stage of 1920 x 1080 points at two pixels a point (Linux). The files and what is wrong in them are invented for the picture, as are the offers: no language gives any yet.

![The panel with the values of the tag at the caret](editor/values.png)

The panel "Values" (#458), drawn the same way on macOS: what the tag at the caret has, to be dragged, typed or chosen there; the text beside it is the only truth. The file is invented for the picture. Still to be made nicer: its button on the left has the icon of "Files"; the arrow of a choice touches its word; a colour's round handle lies over the row above; two open colours take half of the panel.

`editor/live/`: live values, each step as the editor and the app that it built and started show it (code/live-start at 9b3f0517, a Mac, both drawn off the screen):
1 before, 2 a colour chosen in `part.velt`, 3 the padding of `gallery.velt` changed, 4 after a save that needed a second build. Nothing but `part.velt` is saved.
