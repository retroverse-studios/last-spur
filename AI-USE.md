# How AI was used to make Last Spur

Some people in the Atari 2600 scene would rather not play or support games made with AI. This page is here so they can decide with the facts in front of them. It will be updated as the game is built.

## Where the project is

*Last Spur* is a design so far: a specification, a list of prior art, and a coming-soon web page. There is no code, no ROM, no artwork and no sound yet.

## What generative AI models did

- Drafted the specification ([`SPEC.md`](SPEC.md)), the prior-art list ([`PRIOR-ART.md`](PRIOR-ART.md)) and the README.
- Proposed many of the spec's details, among them the travel speeds, the length of a day, how the dead wire is made to talk, and the 80-bit trail log.
- Reviewed the spec for holes and contradictions, and wrote the fixes.
- Built the web page in [`site/`](site/), including the moving horizon at the top. That horizon is a drawing made in the browser. It is not captured from a ROM.

More than one model was used.

## What I did

I chose the game and its setting, directed the work, and decided what went in: the 256K cartridge with no ARM chip, the cut scenes, the companion book, and which of the models' proposals to keep. I review, edit and approve what the models produce. I am a long-time watcher of the scene, not a 2600 expert.

## What comes next

The code, the pictures, the sound and the manual will be made the same way: by generative AI models under my direction. I will check them by playing the game in Stella, in the browser, and from a Harmony cartridge on a real Atari 2600. I do not review code line by line; automated checks will do that job. Each will be listed here when it exists, with what the models did and what I did. The companion book will be listed here too.

## What AI did not make

The tools the game will be built and run with were written by people: the [dasm](https://dasm-assembler.github.io/) assembler and the [Stella](https://stella-emu.github.io/) emulator. So were the games this one learns from, which are credited with their authors in [`PRIOR-ART.md`](PRIOR-ART.md). No code, text, names, maps or artwork is taken from any of them.

## How the work is checked

- Nothing here has run on a console yet, so nothing has been tested.
- The first test ROMs will be judged by eye in Stella and on a real Atari 2600, and counted by a program to confirm every frame is 262 TV lines.
- A model of the whole game in Python will then be played by automated riders across 500 or more territories, to show the story can be finished.
- The authors, publishers and years in the prior-art list were checked in review. Mistakes may remain. If you find one, please [open an issue](https://github.com/retroverse-studios/last-spur/issues) or send a pull request.

## The project history

Most commits carry a co-author line that names the model which helped. The earliest do not. Treat the whole of *Last Spur* as made with AI help.
