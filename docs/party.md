# Party

What the client shows about the other members of your party.

## HP bars over their heads

Every party member in sight has a small red HP bar over their head, ten
segments from the HP the server sends for the party. Pointing at the bar shows
the HP as a percentage. Your own character has none, and the bars are hidden in
the top view camera.

## Party members on the map

The map (**Tab**) shows each party member on your map as an orange diamond.
Pointing at one shows the member's name, as for the NPCs and gates.

- A member **in sight** is drawn where they stand, and the marker follows them.
- A member **out of sight** is drawn dimmed, where the server's party list last
  placed them. The server sends that list when the party changes, when you open
  the party window, and when you open the map, so the marker is where they were
  when you opened the map and doesn't move while it stays open.
- Members on other maps and your own character have no marker.

The server sends no positions in between; asking for the list only when the map
opens keeps the map from adding traffic while you play.
