eProDrums
=========

Play **Rock Band** and **YARG** like on a real drum kit.

eProDrums sits between your electronic drum kit and the game. It receives what you play, corrects it, and sends the result to the game. It also helps you to practice, with exercises and with the songs that you play in YARG.

![The drum kit sends midi notes to eProDrums, which sends corrected notes to the game](src/doc/images/diagram-flow.png)

![Main window of eProDrums](src/doc/images/readme-main.png)

Features
--------

### Your drum kit in the game

- **No more double hits**: the small false hits after a strong hit are ignored, with settings for each drum and cymbal.
- **Real hi-hat**: closed, half-open or open, from the position and the speed of the pedal.
- **Chameleon crashes and flams**: play them for real without breaking your combo.
- **One slot per game**: settings ready for Rock Band and for YARG Elite Drums. Change the slot from the keyboard or from the drum kit.
- **It learns your kit**: play with the metronome, and eProDrums finds the settings of your pads, of your hi-hat pedal and of your flams.

**False hits of a snare, with a red cross**

![Hits of a snare, the false ones have a red cross](src/doc/images/readme-double-hits.png)

**Hi-hat pedal: opened quickly, then slowly**

![Hi-hat opened quickly, then slowly](src/doc/images/readme-hi-hat.png)

### See what you play

- **Show only what you need**: one button for the drum kit, practice, YARG or a rehearsal, each with its own panels.
- **Sessions**: everything you play is recorded. Replay it with other settings, without the drum kit. Click on an ignored hit to see why.
- **Metronome**: tap tempo, your own sounds, silent measures, or the midi clock of another device.
- **Mixer**: your hits play a VST3 drum kit, also in YARG, without any other program. Windows sound or ASIO, and a volume and an output for each sound. Windows only for now.
- **Timing**: early or late, and how regular, for each pad.
- **Analysis**: one click proposes the settings to change. Each value is tried with your own hits first. It also finds the freezes of the computer, and the pads that get worse.
- **Find Hits**: double hits, removed hits, early hits, strange hi-hat hits, errors in YARG... Each result is one click away in the graph.
- **Export Everything**: one file with your sessions, settings and results, to open on another computer or to add to your history there.

**Mixer: your drum kit, the metronome and each instrument of the song**

![Mixer: a volume, a meter and an output for each sound](src/doc/images/readme-mixer.png)

| Analysis: what to change | Find Hits: double hits of the bass drum |
|:---:|:---:|
| <img src="src/doc/images/readme-analysis.png" alt="Two settings to change, checked with the same hits" width="400"> | <img src="src/doc/images/readme-find-hits.png" alt="Search of the double hits, with 21 results" width="388"> |

**Timing of each pad**

![Timing of an exercise: average, regularity and result of each pad](src/doc/images/readme-timing.png)

### Exercises

- **Play a score** with the metronome: each note becomes green or orange, also the accents, the ghost notes, the rimshots, the cross-sticks and the bell of the ride.
- **Follow a score** without being checked, on an acoustic drum kit for example, and **hear its drums**.
- **Repeat some bars in a loop**, with one or two bars of clicks between if you want.
- **A report** shows the bars and the pads to work on.
- **The tempo rises by itself**: faster after each right attempt, up to the goal.
- **Statistics** of each exercise: time spent, attempts, bars that you miss. They tell when you are stuck, and what to do.
- **281 exercises** are included: drum lessons from the first note, reading rhythms on the snare, rock and metal, double pedal.
- **Your own scores**: open LilyPond drum scores, export any score as a PDF. LilyPond is free, and eProDrums can download it.

**After an exercise: right notes in green, missing ones in orange, and the report. At the top right, the button Practice shows only these panels**

![An exercise after it was played, with its report](src/doc/images/readme-exercises.png)

**A score in full screen**

![A score in full screen, with rolls, flams, accents and ghost notes](src/doc/images/readme-exercises-full-screen.png)

**Statistics of an exercise: this one is stuck at 100 bpm**

![Time spent, tempo and right notes of each attempt, bars to work on and result of each pad](src/doc/images/readme-statistics.png)

### Your songs of YARG

- **Beats of the song** behind your hits while you play, even if YARG is on another computer. The result is saved at the end.
- **Report of each song**: missed notes, extra hits, bars to work on, and two attempts compared.
- **Exercises from a song**: the bars that you miss, or the score of the whole song. The Elite Drums track is used when the song has one.
- **Music of the song** behind these exercises: without its drums or with them, from any bar, slower at the same pitch, or in another key.
- **All your songs**: sort them by result, difficulty, tempo or style. Icons show what is in each one: fills, snare rolls, double pedal...
- **Patterns that you miss** in several songs, and the pads that you mix up, with exercises that come back until you know them.
- **Exercise for YARG**: eProDrums writes an exercise that you play in the game, to read these patterns on the highway. Drums and metronome only, with your result part by part.
- **New songs to try**: the probable result of a song never played, and the ones that will help you to progress.
- **Setlists**: yours or proposed, followed while you play. A setlist can become a playlist of YARG.
- **Careers for YARG**: your songs in tiers, from the easiest to the hardest for you. Your progress in the game is followed here, with what to practice before the next tier.
- **Rehearsal with your band**: the music without your musicians, in the key of your singer, with loops and a page to print. The singer reads the lyrics on a second screen.

Songs in folders (`notes.mid` or `notes.chart`), in one file (`.sng`) and packages for Rock Band (CON) are read. For a song played on the Elite Drums, only the result is displayed for now.

**All your songs, and what three of them have in common**

![List of the songs, with the pattern that three selected songs have in common](src/doc/images/readme-songs.png)

| Report of a song | What you miss in all your songs |
|:---:|:---:|
| <img src="src/doc/images/readme-song.png" alt="Result, bars to work on, timing, last attempts, each pad and each part" width="388"> | <img src="src/doc/images/readme-patterns.png" alt="Two patterns missed in several songs, and the pads mixed up" width="388"> |

**Exercise for YARG: made with the patterns that you miss**

<img src="src/doc/images/readme-yarg-exercise.png" alt="The parts of the exercise, with their score and their repetitions" width="620">

**A setlist, followed while you play**

![The next song of a setlist, and the results of the first ones](src/doc/images/readme-setlist.png)

**A career for YARG: your songs in tiers**

![Six tiers of five songs, from the easiest to the hardest](src/doc/images/readme-career.png)

**Your progress in this career, and what to practice before the next tier**

![Stars, open tiers, and the patterns to practice](src/doc/images/readme-career-progress.png)

| A new career: years, style, artist, setlist... | After an easy tier, harder songs |
|:---:|:---:|
| <img src="src/doc/images/readme-career-new.png" alt="Choices for a new career" width="388"> | <img src="src/doc/images/readme-career-adapt.png" alt="Songs which change in the next tiers, with a button to keep each one" width="388"> |

**What YARG shows during the career: messages, pictures and places**

![Message and place of each tier, and the picture made with the covers](src/doc/images/readme-career-game.png)

**Rehearsal with your band: who plays, and the key, tempo and notes of each song**

![Setlist of a band: the drums, vocals and guitar are removed from the music, and two songs have another key](src/doc/images/readme-rehearsal-setlist.png)

**During the rehearsal: a second screen shows the lyrics to the singer**

![Two screens: the rehearsal for the drummer, and large lyrics for the singer](src/doc/images/readme-rehearsal-screens.png)

### Your progress

- **A week, a month, a year**: time played, records, full combos, and the patterns which are better or worse, with charts.
- **Objectives**: a full combo or a percentage in a song, a folder of exercises to finish.
- **Fastest tempo of each technique**: hi-hat and ride, snare, fills on the toms, bass drum.

| A year | Fastest tempo of each technique |
|:---:|:---:|
| <img src="src/doc/images/readme-progress.png" alt="Songs, hours played, objectives, average result and weak patterns over a year" width="400"> | <img src="src/doc/images/readme-progress-speeds.png" alt="Tempo of four techniques, their curves over a year, and songs a little faster to try" width="400"> |

### In a family

- **Several players** on the same drum kit: each one has their results, objectives and picture. Hit a pad to say who plays.
- **A ranking** where everybody plays against their own results, so a beginner can win.

| Hit a pad to say who plays | Ranking of the week |
|:---:|:---:|
| <img src="src/doc/images/readme-who-plays.png" alt="Four players, each one with a picture and a pad" width="470"> | <img src="src/doc/images/readme-ranking.png" alt="Podium, points of each player, and their best results" width="330"> |

### Your assistant can help

Claude, ChatGPT, Gemini... can use all the features of eProDrums, with the MCP protocol.

- **Your drum teacher**: it reads your results, chooses or writes your next exercise, and tells you what to improve.
- **Your settings**: it reads a recorded session, and tries other settings with the same hits.
- **It shows you**: ask "where is..." or "how do I...", and bubbles in the window point at the setting, step by step. It can also ask you a question there, with choices.
- **You decide**: your settings are not changed without your agreement, and nothing is connected by default. `eProDrums --mcp 47900` starts with the connection open.

**Settings proposed by an assistant: nothing changes before you click**

![Two settings proposed, with the result of the last exercise, and the buttons Apply and Do Not Change](src/doc/images/readme-proposal.png)

**A bubble shows you the setting**

![A guide: a bubble explains a line of Pad Settings](src/doc/images/readme-guide.png)

### And also

- **A guide for each feature**, in the menu **?**, with a search: bubbles in the window show you what to do, step by step.
- **Light and dark themes**, or the same as your system.
- **One file per drum kit**, if you have several.
- **Backups**: your statistics are copied each day, and a copy can be restored.

**Search in the guides**

![Twelve guides found with the word hi-hat](src/doc/images/readme-guides.png)

Documentation
-------------

The manual is in the application: menu **?**, then **Help**. It explains the connections, the first start and each setting with diagrams and screenshots. Its pages are in [src/doc](src/doc).

Installation
------------

There is no installer to download at the moment. [INSTALL.md](INSTALL.md) explains how to build the application and its Windows installer from the source code.

For a game on the same computer, such as YARG, you also need a virtual midi cable: [loopMIDI](https://www.tobias-erichsen.de/software/loopmidi.html).

About
-----

eProDrums was written by hand from 2012 to 2015. Since 2026 it is developed with the help of Claude, an AI assistant by Anthropic.
