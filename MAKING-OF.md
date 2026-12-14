# How Last Spur was made

*Last Spur* is at release candidate 1. It plays from start to finish, and I expect to change it as more people play it.

Generative AI models wrote the spec, the code, the art and the sound under my direction. [`AI-USE.md`](AI-USE.md) lists who did what. This page tells the order things happened in, what was turned down, and what I sent back after playing.

The game did not come from one request. The design took longer than the build. It was written, reviewed twice and corrected before any game code existed. The build then went one screen at a time. I played each piece and sent back what I found, in about 55 messages averaging 30 words each. Most of them say what was wrong or confusing.

The models made the build fast because I did not have to write 6507 assembly, the language the Atari 2600 runs. I still had to decide what the game was, and I still had to play it.

## Starting from a pattern

*Last Spur* is the second RetroVerse open-world game, after *Long Haul*. Both follow the same notes on what an open world needs on this console. A main story waits on the map from the first minute and never forces itself. The map fills in as you explore. Rank, reputation and better gear each open more of the country. Side work and your own goals count at the end.

Sid Meier is usually credited with saying that a game is a series of interesting decisions. The design leaned on that. A choice in *Last Spur* should cost something. Galloping is twice as fast and drinks your water. Cutting a telegraph wire buys you a day before the law hears of a crime, and the railroad's lineman mends it five days later. The ending asks you to splice the dead wire or pull its poles, and the game does not say which is right.

I chose a Western because the Atari's colours suit a burnt sunset. The Western was one of several open-world ideas in the studio notebook, and it was the one that went ahead.

I do not remember the moment the telegraph came up. The notes show where it fits. The pattern asks for one rule the player learns by living in the world, and a mystery that breaks that rule. In *Long Haul* the rule is that news travels at the speed of ships. On the frontier, news travelled by rider or by wire, so the same idea became the telegraph. The mystery is a cut wire that still sends.

Working out what "open world" could mean on this console, across both games, is also where the book linked at the foot of this page came from.

## The design

**4 December 2026.** The first spec and a list of the games this one learns from, with their authors.

**6 December.** A review of the spec found holes. The telegraph routes were generated from a random seed, so on some seeds the towns would not have connected. They are now placed by hand. Nothing explained how a wire cut three years ago could still send messages, so that was written down. The quick-draw rule was garbled and had to be rewritten. One game on the prior-art list, *Desperado*, could not be confirmed as a real 2600 release and came off the list. Another was credited to the wrong author.

**8 December.** A second audit found the spec's numbers contradicting each other. The save password was 54 bits longer than a player could be asked to type. The camp screen had no room set aside for it. Each got a fix. I added two things of my own that day, short cut scenes at the story's turning points and a printed companion book.

## Decisions, and what was turned down

| Question | Turned down | Chosen | Why |
| --- | --- | --- | --- |
| How do you steer? | Following a trail, as in *Enduro* | Eight compass headings with a horizon that pans | A trail would turn open country into a road network |
| Fast travel? | Jumping to a known place at once | A trail ride where time passes in full and the trail can stop you | Distance has to cost something or the wire rule means nothing |
| Camp screen | Its own drawing routine | The riding screen standing still, with a fire | One less routine to fit and test |
| Saving | One long password holding everything | A 25-digit password of rough values, and a SaveKey for the full save | The full save was too long to type |
| Cartridge | An ARM chip, or a 512K cartridge | Plain 6507, with 256K as the ceiling | The console's own processor does all the work. The finished game needed 64K |
| Dry country | Alkali flats scattered across the whole map | Alkali only in the north | Test riders kept dying of thirst beside towns |
| Who gets northern bounties? | Anyone of high enough rank | Anyone with a big enough canteen | Rank came early from story steps and sent riders out to die |
| Title and map screens | The one-colour look used for the reading screens | Full colour | In play they looked plain beside the test cartridges |

The alkali and canteen rows came out of the Python model below. The last row came from playing. Nobody guessed any of the three in advance.

## Three small test cartridges

Before any game rules, the models built three tiny cartridges to answer questions the spec could not. Would a horizon that pans smoothly fit at 60 frames a second with no flicker? If it did not, the plan was to snap between headings and write down why.

It fit, though not at the first attempt. The first ground-drawing code ran 78 machine cycles on some lines, where the television allows 76, and the picture stretched. The code that built the mountains overwrote the compass. Colours changed one line late at the left edge. Each was found by a test or in a captured picture and fixed.

## The game in Python first

The whole rule set was written in Python before any of it went on the cartridge. Python is quick to change and easy to test. Two automated riders played it. One followed the story on 500 different maps and finished all 500, half with each ending. The other roamed free for 60 days on 100 maps.

Those rides are where the alkali and canteen rules above came from. They also set the largest canteen at 16 water, the amount that makes the two-day crossing of the Salt Reach possible on every map.

## The cartridge, one screen at a time

The cartridge was built on 12 and 13 December in the order the spec laid out. The map and the ride came first, then towns, the wire and the law, showdowns, the story, and last the save system, music and manual. Some steps ran for an hour or more between my messages. After each one a test ran the cartridge frame by frame and compared it with the Python model. The final count is 15,170 frames, every one the right length for a television, with the rules matching the model.

The tests could not tell me whether the game made sense to a person. Playing did. Some of what I sent back:

- A window in the town street had a flashing light, and I could not tell whether it was meant to be there. It became the depot's signal lamp, smaller, and lit only at dusk and at night.
- The colours had been planned earlier by another model. I asked for a check on contrast, and the three screens were redone with one shared palette.
- In the showdown I could not tell whether I had drawn too soon or too late. The duel now names the result.
- The first title screen and map used the one-colour look of the reading screens, and looked plain beside the test cartridges. Both were redone in full colour.
- I rode to the right spot and could not get into town, because I did not know to press the button. The screen now says so.
- I could not relate the map to the view from the saddle. The ride gained a compass along the top and a heading read-out. Pointing at a square on the map now turns the horse to face it.
- One display setting made the menus inside buildings vanish. The cause was a single machine cycle of timing.
- The options could only be reached from the title screen. They are now reachable from camp as well.
- I asked whether a SaveKey could hold the game as well as the password. It can, and it does.

The commit history shows little of this. It holds 18 commits, and the build is in five large ones, because I did not commit often enough.

## Playing it

I check the work by playing it, in Stella, in the browser, and from a Harmony cartridge on a real Atari 2600. I do not review the code line by line. The tests above do that job.

<!-- TODO Michael: one thing you noticed on the real console, if there is one. -->

## What is still open

The spec still lists open questions, among them what the console's Colour/B&W switch should do and whether there should be chases on horseback. Mistakes may remain. If you find one, please [open an issue](https://github.com/retroverse-studios/last-spur/issues) or send a pull request.

The people who worked out how to make this console do these things are the experts here. I am a long-time watcher who makes things with AI. More of that work is at [2600.retroverse.studio](https://2600.retroverse.studio/), and the method is the subject of the book [*Design the Game, Direct the AI*](https://michael-borck.github.io/design-the-game-direct-ai/).
