// cabins: the cabins themselves, in words and numbers. The server fills its store with them at the first start; a page asks the server and never this file.
// (Lakes, hills and guests are made up. The pictures are made by velvet/3d: tools/.)

import type { Cabin } from "./lines";

/** What is written here; the rest of a `Cabin` follows from it. */
type Written = Omit<Cabin, "pictures">;

export const WRITTEN: readonly Written[] = [
  {
    slug: "heron-point", name: "Heron Point", place: "Lake Orren, north shore",
    line: "The last cabin before the water, with the morning all to itself.",
    night: 148, weekend: 178, guests: 4, beds: 3, lake: true, sauna: true, dogs: false, stars: 4.9, reviews: 64, cleaning: 55, fewest: 2,
    about: [
      "Heron Point stands where the path ends. There is a step down to the grass, twelve more to the reeds, and then only the lake. Most mornings a heron is there before you, and it doesn't mind being looked at.",
      "Inside is one warm room with a stove, a table for six elbows, and two small bedrooms under the slope of the roof. The sauna is a hut of its own behind the birches; the bucket is filled from the lake.",
    ],
    has: ["Wood stove", "Sauna", "Rowing boat", "Reading chair", "Full kitchen", "Firewood"],
    said: [
      { by: "Ines", when: "September 2026", stars: 5, says: "We planned walks and did none of them. We sat on the step with coffee for three days, and it was the best holiday we've had." },
      { by: "Jonas", when: "June 2026", stars: 5, says: "The boat is old, heavy and perfect. Row out after ten in the evening: it is still light and nobody else is awake." },
      { by: "Mirela", when: "October 2026", stars: 4, says: "Bring warm socks, the floor is cold until the stove has had its hour." },
    ],
  },
  {
    slug: "birch-hollow", name: "Birch Hollow", place: "Halla Valley",
    line: "White trunks on three sides, and a door that opens into ferns.",
    night: 96, weekend: 118, guests: 2, beds: 1, lake: false, sauna: false, dogs: true, stars: 4.8, reviews: 41, cleaning: 35, fewest: 2,
    about: [
      "A cabin for two in a dip between old birches. The wind goes over it. In June the light comes through the leaves green, in October it comes yellow, and both are worth the walk.",
      "You park at the edge of the wood and carry your things for five minutes. Dogs find the place at once and are sorry to leave it.",
    ],
    has: ["Wood stove", "Ferns to the door", "Dog bed", "Two rings to cook on", "Firewood"],
    said: [
      { by: "Tove", when: "May 2026", stars: 5, says: "Our dog has asked to go back. So have we." },
      { by: "Adrian", when: "October 2026", stars: 5, says: "Small in the way a good coat is small." },
      { by: "Lucie", when: "August 2026", stars: 4, says: "Five minutes with a suitcase on wheels is longer than five minutes. Take a rucksack." },
    ],
  },
  {
    slug: "lantern-house", name: "Lantern House", place: "Lake Orren, east shore",
    line: "You see its windows from across the lake long before you see the cabin.",
    night: 172, weekend: 212, guests: 6, beds: 4, lake: true, sauna: true, dogs: true, stars: 4.9, reviews: 88, cleaning: 70, fewest: 2,
    about: [
      "The largest of the cabins on Lake Orren, built for a family that liked each other's company. Everybody fits around the table, and there is still a corner for whoever wants to read.",
      "At dusk somebody lights the lamps, and from the water the house looks as if it were waiting for you. It is.",
    ],
    has: ["Wood stove", "Sauna", "Long table", "Two rowing boats", "Full kitchen", "Dishwasher", "Board games"],
    said: [
      { by: "Petra", when: "July 2026", stars: 5, says: "Three generations, one bathroom, no quarrel. Draw your own conclusions about the place." },
      { by: "Samir", when: "December 2026", stars: 5, says: "We skated to the front door." },
      { by: "Edith", when: "August 2026", stars: 5, says: "The children counted the lamps every evening. There are fourteen." },
    ],
  },
  {
    slug: "otter-landing", name: "Otter Landing", place: "Lake Ister, south bay",
    line: "A short walk down, a long swim out.",
    night: 124, weekend: 152, guests: 4, beds: 2, lake: true, sauna: false, dogs: true, stars: 4.7, reviews: 52, cleaning: 45, fewest: 2,
    about: [
      "The bay is shallow for thirty steps and then it isn't, which suits children first and swimmers after. The bottom is sand, and the water is the brown of weak tea and quite clear.",
      "There are otters. Nobody can promise them, but the fish heads on the flat stone are not ours.",
    ],
    has: ["Sandy bay", "Wood stove", "Outdoor table", "Fishing rods", "Full kitchen"],
    said: [
      { by: "Hanne", when: "July 2026", stars: 5, says: "We saw one on the last morning, on its back, eating. Nobody said a word for ten minutes." },
      { by: "Paul", when: "August 2026", stars: 4, says: "Lovely. A few mosquitoes at sunset, as everywhere on this lake." },
    ],
  },
  {
    slug: "the-woodcutter", name: "The Woodcutter's", place: "Birk Ridge",
    line: "Thick logs, a low door, and a hundred years of practice at keeping warm.",
    night: 88, weekend: 104, guests: 3, beds: 2, lake: false, sauna: false, dogs: true, stars: 4.6, reviews: 37, cleaning: 30, fewest: 1,
    about: [
      "The oldest house we have. It was built by somebody who cut trees all day and wanted one room that never got cold. The door is low: everyone is told, and everyone bumps their head once.",
      "Above the cabin the path goes on to the ridge. From there you count four lakes, five if the air is clear.",
    ],
    has: ["Big wood stove", "Axe and block", "Ridge path", "Cast-iron pans", "Firewood"],
    said: [
      { by: "Gregor", when: "November 2026", stars: 5, says: "Split my own wood, slept nine hours. I don't think I've done either since I was twenty." },
      { by: "Nadia", when: "March 2026", stars: 4, says: "I bumped my head twice." },
    ],
  },
  {
    slug: "mirror-cabin", name: "Mirror Cabin", place: "Lake Ister, west shore",
    line: "On still evenings there are two of it.",
    night: 158, weekend: 192, guests: 2, beds: 1, lake: true, sauna: true, dogs: false, stars: 5.0, reviews: 29, cleaning: 45, fewest: 2,
    about: [
      "The west shore lies in the lee of the hill, and after six the wind drops. Then the cabin, the birches and the whole evening sky lie in the water upside down, and stay there until it is dark.",
      "It was made for two people who have something to talk about, or nothing at all. The bed faces the window.",
    ],
    has: ["Sauna", "Bed with a view", "Wood stove", "Record player", "Small kitchen"],
    said: [
      { by: "Aurel", when: "September 2026", stars: 5, says: "I asked her here. She said yes. I may not be neutral." },
      { by: "Silvie", when: "June 2026", stars: 5, says: "Somebody has thought about where to put the bed." },
    ],
  },
  {
    slug: "fern-and-stone", name: "Fern & Stone", place: "Mossfall",
    line: "Between boulders the ice left behind, and a stream that never stops talking.",
    night: 102, weekend: 126, guests: 4, beds: 2, lake: false, sauna: false, dogs: true, stars: 4.7, reviews: 46, cleaning: 40, fewest: 2,
    about: [
      "The boulders were here first, so the cabin stands where they let it. One of them is the back wall of the terrace and is warm until late in the evening.",
      "The stream is forty steps away. You hear it in bed with the window open, and it is the reason people write to us about how they slept.",
    ],
    has: ["Stream", "Terrace", "Wood stove", "Hammock", "Full kitchen"],
    said: [
      { by: "Camille", when: "August 2026", stars: 5, says: "The children built a dam, a harbour and a government." },
      { by: "Oskar", when: "May 2026", stars: 4, says: "No signal at all. I have put that under 'good'." },
    ],
  },
  {
    slug: "first-light", name: "First Light", place: "Lake Orren, west shore",
    line: "The sun comes up across the lake and in at the kitchen window.",
    night: 134, weekend: 160, guests: 4, beds: 2, lake: true, sauna: false, dogs: false, stars: 4.8, reviews: 58, cleaning: 45, fewest: 2,
    about: [
      "If you have never been a morning person, this is the place to find out why others are. By six the far shore is gold, by half past it is on your table.",
      "There are thick curtains in both bedrooms. We are not unreasonable.",
    ],
    has: ["East windows", "Wood stove", "Rowing boat", "Thick curtains", "Full kitchen"],
    said: [
      { by: "Rosa", when: "June 2026", stars: 5, says: "My husband got up at half past five of his own free will. I have a photograph." },
      { by: "Henrik", when: "September 2026", stars: 5, says: "Mist on the lake every morning but one." },
    ],
  },
  {
    slug: "pine-loft", name: "Pine Loft", place: "Birk Ridge",
    line: "Sleep under the ridge beam, and wake among the crowns.",
    night: 92, weekend: 112, guests: 2, beds: 1, lake: false, sauna: false, dogs: false, stars: 4.5, reviews: 33, cleaning: 30, fewest: 1,
    about: [
      "A ladder goes up to a bed under the roof, and a window there is level with the tops of the younger trees. Woodpeckers keep office hours: nine to five, with a break.",
      "Below are a stove, a bench and a shelf with other people's favourite books. Take one, leave one.",
    ],
    has: ["Loft bed", "Wood stove", "Shared bookshelf", "Two rings to cook on"],
    said: [
      { by: "Emil", when: "April 2026", stars: 5, says: "Left a thriller, took a book about moss. No regrets." },
      { by: "Marta", when: "July 2026", stars: 4, says: "The ladder is a ladder. Know your knees." },
    ],
  },
  {
    slug: "quiet-bay", name: "Quiet Bay", place: "Lake Ister, south bay",
    line: "The name was a dare. It has held for eleven summers.",
    night: 142, weekend: 170, guests: 5, beds: 3, lake: true, sauna: true, dogs: true, stars: 4.8, reviews: 71, cleaning: 55, fewest: 3,
    about: [
      "No road passes the bay, and motors are not allowed on this end of the lake. What is left is water, birds, and whoever you have brought along.",
      "The sauna stands ten steps from the shore. Ten is a good number: enough to change your mind, and not enough to do it.",
    ],
    has: ["Sauna", "No motor boats", "Canoe", "Wood stove", "Full kitchen", "Washing machine"],
    said: [
      { by: "Beatrix", when: "August 2026", stars: 5, says: "I could hear my own book." },
      { by: "Tomas", when: "February 2026", stars: 5, says: "Hole in the ice, steam, stars. Three times, and then bed at nine." },
    ],
  },
  {
    slug: "the-ferryman", name: "The Ferryman's", place: "Lake Orren, narrows",
    line: "Where the boat used to cross, before there was a bridge.",
    night: 128, weekend: 156, guests: 4, beds: 2, lake: true, sauna: false, dogs: true, stars: 4.7, reviews: 49, cleaning: 45, fewest: 2,
    about: [
      "For sixty years somebody lived here whose work was to be called from the other shore. The bell still hangs at the door, and children still ring it.",
      "The lake is only two hundred metres wide at this point. Good swimmers go over and back before breakfast and talk about it all day.",
    ],
    has: ["The old bell", "Rowing boat", "Wood stove", "Full kitchen", "Outdoor table"],
    said: [
      { by: "Ludwig", when: "July 2026", stars: 5, says: "Over and back. Before breakfast. I shall say no more, though my family says I have." },
      { by: "Anouk", when: "August 2026", stars: 4, says: "You may want to have a word with the children about the bell." },
    ],
  },
  {
    slug: "amber-lodge", name: "Amber Lodge", place: "Halla Valley",
    line: "Room for two families, and a fire that both can sit around.",
    night: 196, weekend: 244, guests: 8, beds: 5, lake: false, sauna: true, dogs: true, stars: 4.8, reviews: 62, cleaning: 85, fewest: 2,
    about: [
      "Two bedrooms at each end and one great room between them, so that the early and the late never meet by accident. The kitchen has two of everything that causes arguments.",
      "In the evening the low sun comes up the whole length of the valley and turns the logs the colour that gave the house its name.",
    ],
    has: ["Sauna", "Great room", "Fire pit", "Two fridges", "Full kitchen", "Washing machine", "Cots"],
    said: [
      { by: "Farah", when: "October 2026", stars: 5, says: "Eight people, four days, rain. We didn't notice the rain." },
      { by: "Konrad", when: "June 2026", stars: 5, says: "Two coffee machines. Whoever thought of that should run for office." },
    ],
  },
  {
    slug: "moss-and-ember", name: "Moss & Ember", place: "Mossfall",
    line: "Small outside, smaller inside, and nobody has ever complained.",
    night: 78, weekend: 94, guests: 2, beds: 1, lake: false, sauna: false, dogs: false, stars: 4.6, reviews: 54, cleaning: 25, fewest: 1,
    about: [
      "Our smallest cabin is one room: bed, stove, table, window. You can reach the kettle from the pillow, which is either a fault or the whole idea.",
      "Moss has grown over the north side of the roof. We were going to clean it, and then a wren moved in.",
    ],
    has: ["Wood stove", "Kettle within reach", "Two rings to cook on", "Firewood"],
    said: [
      { by: "Yann", when: "March 2026", stars: 5, says: "I did reach the kettle from the pillow." },
      { by: "Klara", when: "November 2026", stars: 4, says: "Perfect for one. For two you have to like each other." },
    ],
  },
  {
    slug: "north-star", name: "North Star", place: "Birk Ridge",
    line: "High, dark and clear: bring a blanket and look up.",
    night: 118, weekend: 146, guests: 4, beds: 2, lake: false, sauna: true, dogs: false, stars: 4.9, reviews: 39, cleaning: 45, fewest: 2,
    about: [
      "There is no lamp within nine kilometres but your own. Put it out, wait ten minutes, and the sky comes down to the trees.",
      "A telescope stands in the hall, with a card that says how not to point it at the sun. In winter the northern lights come by a few nights in the month, without notice.",
    ],
    has: ["Telescope", "Sauna", "Wood stove", "Star maps", "Full kitchen"],
    said: [
      { by: "Ilse", when: "January 2026", stars: 5, says: "We saw them at two in the morning, in pyjamas and boots." },
      { by: "Marek", when: "October 2026", stars: 5, says: "I had forgotten that there are so many." },
    ],
  },
  {
    slug: "reed-house", name: "Reed House", place: "Lake Ister, west shore",
    line: "The reeds do the talking, and the lake agrees.",
    night: 132, weekend: 158, guests: 3, beds: 2, lake: true, sauna: false, dogs: false, stars: 4.7, reviews: 35, cleaning: 40, fewest: 2,
    about: [
      "A narrow path of planks goes through the reeds to open water. Walk it slowly: there are nests on both sides, and the residents were here first.",
      "People who paint come here, and people who mean to begin. There is an easel in the cupboard, and nobody will ask to see.",
    ],
    has: ["Plank path", "Easel", "Binoculars", "Wood stove", "Full kitchen"],
    said: [
      { by: "Viola", when: "May 2026", stars: 5, says: "Eleven watercolours, nine of them bad. What a week." },
      { by: "Stefan", when: "September 2026", stars: 4, says: "Bitterns are louder than you think." },
    ],
  },
  {
    slug: "the-beekeeper", name: "The Beekeeper's", place: "Halla Valley",
    line: "A meadow, nine hives, and a jar on the table when you come.",
    night: 106, weekend: 128, guests: 4, beds: 2, lake: false, sauna: false, dogs: false, stars: 4.9, reviews: 44, cleaning: 40, fewest: 2,
    about: [
      "The hives stand at the far end of the meadow and belong to a neighbour, who comes on Thursdays and likes questions. The honey is birch and heather, darker than you expect.",
      "The cabin has the sun from noon until it sets. The bench along the south wall is where you will be.",
    ],
    has: ["Honey", "South bench", "Meadow", "Wood stove", "Full kitchen"],
    said: [
      { by: "Noor", when: "July 2026", stars: 5, says: "We came for the quiet and left with four jars." },
      { by: "Felix", when: "August 2026", stars: 5, says: "Thursday was the best day. I know how to find a queen now." },
    ],
  },
  {
    slug: "driftwood", name: "Driftwood", place: "Lake Orren, south shore",
    line: "Whatever the lake has given back in forty years hangs on the walls.",
    night: 116, weekend: 140, guests: 4, beds: 2, lake: true, sauna: false, dogs: true, stars: 4.6, reviews: 47, cleaning: 40, fewest: 2,
    about: [
      "The south shore gets the wind, and with it roots, oars, a door, and once half a piano. Much of the furniture began that way. None of it wobbles any more.",
      "On a windy day there are proper waves here. On a still one the beach is the widest on the lake.",
    ],
    has: ["Beach", "Wood stove", "Workbench", "Full kitchen", "Kites"],
    said: [
      { by: "Arno", when: "April 2026", stars: 5, says: "I made a stool. It wobbles, but it is mine." },
      { by: "Greta", when: "August 2026", stars: 4, says: "Sand in everything, and I would do it again." },
    ],
  },
  {
    slug: "two-oars", name: "Two Oars", place: "Lake Ister, island",
    line: "You row there. That is the whole explanation.",
    night: 166, weekend: 204, guests: 4, beds: 2, lake: true, sauna: true, dogs: true, stars: 4.9, reviews: 56, cleaning: 60, fewest: 3,
    about: [
      "The only cabin on the only island. We give you a boat, two oars and a map that you won't need. It takes a quarter of an hour, or a good half if you have never rowed.",
      "Once you are there you have a shore in every direction, and one of them is always out of the wind.",
    ],
    has: ["Your own island", "Sauna", "Rowing boat", "Wood stove", "Cool cellar", "Full kitchen"],
    said: [
      { by: "Birgit", when: "July 2026", stars: 5, says: "We forgot the milk. Nobody rowed back for it." },
      { by: "Davide", when: "August 2026", stars: 5, says: "A good half, as it turns out." },
    ],
  },
  {
    slug: "the-schoolroom", name: "The Schoolroom", place: "Mossfall",
    line: "Eleven children learned to read here. The blackboard still works.",
    night: 112, weekend: 136, guests: 6, beds: 3, lake: false, sauna: false, dogs: true, stars: 4.7, reviews: 42, cleaning: 50, fewest: 2,
    about: [
      "The smallest school in the district closed when the last two pupils moved up to the town. The windows are large, as a schoolroom's should be, and the stove was made to dry twenty-two mittens.",
      "There is chalk. Guests have left sums, poems and one very good horse, and we have never had the heart to wipe it.",
    ],
    has: ["Blackboard", "Large windows", "Wood stove", "Full kitchen", "Swing"],
    said: [
      { by: "Maud", when: "February 2026", stars: 5, says: "The horse is real. I mean the drawing. Don't wipe it." },
      { by: "Iwan", when: "October 2026", stars: 4, says: "My daughter gave us homework." },
    ],
  },
  {
    slug: "cloudberry", name: "Cloudberry", place: "Halla Valley, upper end",
    line: "Beyond the last farm, where the bog begins and the map gets vague.",
    night: 84, weekend: 100, guests: 3, beds: 2, lake: false, sauna: false, dogs: true, stars: 4.5, reviews: 28, cleaning: 30, fewest: 2,
    about: [
      "In the first week of August the bog behind the cabin turns gold with berries. We'll tell you where to step. We won't tell you where the best ones are: ask at the farm, and be charming.",
      "The rest of the year it is simply a very good place to be left alone.",
    ],
    has: ["Berry pails", "Rubber boots, all sizes", "Wood stove", "Two rings to cook on"],
    said: [
      { by: "Signe", when: "August 2026", stars: 5, says: "I was charming. Four litres." },
      { by: "Rolf", when: "September 2026", stars: 4, says: "The map really does get vague." },
    ],
  },
  {
    slug: "evening-side", name: "Evening Side", place: "Lake Orren, east shore",
    line: "The sun goes down on the other side of the lake, and takes its time.",
    night: 154, weekend: 186, guests: 4, beds: 2, lake: true, sauna: true, dogs: false, stars: 4.8, reviews: 60, cleaning: 50, fewest: 2,
    about: [
      "In June the sun touches the far trees at ten and isn't gone until eleven. Dinner moves outside by itself. Nobody has yet been seen to leave the table before the colour did.",
      "The sauna has its window to the west, for the same reason.",
    ],
    has: ["West terrace", "Sauna with a view", "Wood stove", "Rowing boat", "Full kitchen"],
    said: [
      { by: "Carla", when: "June 2026", stars: 5, says: "We ate at seven and got up at eleven." },
      { by: "Nils", when: "August 2026", stars: 5, says: "I have four hundred pictures of the same sunset." },
    ],
  },
  {
    slug: "stonecrop", name: "Stonecrop", place: "Birk Ridge, south face",
    line: "Warm rock, short grass and the longest view we have.",
    night: 110, weekend: 134, guests: 4, beds: 2, lake: false, sauna: false, dogs: true, stars: 4.6, reviews: 31, cleaning: 40, fewest: 2,
    about: [
      "The trees stop just below the cabin, and the rest is air. You see weather an hour before it arrives, which is time enough to bring in the towels.",
      "The rocks hold the day's warmth. Lie on them after supper, and you will understand lizards.",
    ],
    has: ["Long view", "Warm rocks", "Wood stove", "Full kitchen", "Climbing path"],
    said: [
      { by: "Ewa", when: "July 2026", stars: 5, says: "We saw the storm, moved the towels, and watched it like a film." },
      { by: "Bastian", when: "September 2026", stars: 4, says: "The last kilometre of the road is an opinion." },
    ],
  },
  {
    slug: "the-orchard", name: "The Orchard", place: "Halla Valley, lower end",
    line: "Forty apple trees that nobody has pruned, and a ladder.",
    night: 114, weekend: 138, guests: 5, beds: 3, lake: false, sauna: false, dogs: true, stars: 4.7, reviews: 45, cleaning: 45, fewest: 2,
    about: [
      "White in May, loud with bees; red in September, and then you eat what you can reach. There is a press in the shed, and the instructions are in four people's handwriting.",
      "The house is broad and low and has a porch for the rain.",
    ],
    has: ["Apple press", "Porch", "Ladder", "Wood stove", "Full kitchen", "Cots"],
    said: [
      { by: "Helene", when: "September 2026", stars: 5, says: "Nineteen litres of juice. We have a small car." },
      { by: "Milan", when: "May 2026", stars: 5, says: "It snowed petals on our breakfast." },
    ],
  },
  {
    slug: "last-cabin", name: "The Last Cabin", place: "Lake Ister, head of the lake",
    line: "After this one there is only forest, for two days on foot.",
    night: 138, weekend: 166, guests: 4, beds: 2, lake: true, sauna: true, dogs: true, stars: 4.9, reviews: 36, cleaning: 50, fewest: 3,
    about: [
      "The road ends at a gate, the track at a stone, and the path at a door. Behind the cabin the forest goes on to the border and doesn't notice it.",
      "People come here to finish something: a book, a year, a conversation. The stove burns all night if you fill it at eleven.",
    ],
    has: ["Sauna", "Wood stove that lasts the night", "Canoe", "Forest without an end", "Full kitchen"],
    said: [
      { by: "Agnes", when: "November 2026", stars: 5, says: "I finished it. Chapter thirty-one, at four in the morning, with snow." },
      { by: "Theo", when: "September 2026", stars: 5, says: "We walked half a day into the forest and turned round out of respect." },
    ],
  },
];
