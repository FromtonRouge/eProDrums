eProDrums
=========

Play **Rock Band** and **YARG** like on a real drum kit.

eProDrums sits between your electronic drum kit and the game. It receives what you play, corrects it, and sends the result to the game.

![The drum kit sends midi notes to eProDrums, which sends corrected notes to the game](src/doc/images/diagram-flow.png)

![Main window of eProDrums](src/doc/images/readme-main.png)

Features
--------

- **No more double hits**: the small false hits that follow a strong hit are ignored, with separate settings for each drum and cymbal. The false hits that come alone, when your foot moves on the pedal for example, are ignored too. eProDrums can find these settings while you play with the metronome. You see your hits and the effect of the settings at once. One file per drum kit, if you have several.

  ![Hits of a snare, the false ones have a red cross](src/doc/images/readme-double-hits.png)

- **Real hi-hat**: closed, half-open or open, from the position, the speed and the acceleration of the pedal. eProDrums can find the settings of your pedal and of your foot while you play with the metronome.

  ![Hi-hat opened quickly, then slowly](src/doc/images/readme-hi-hat.png)

- **One slot per game**: ready-to-use settings for Rock Band and for YARG Elite Drums. Change the slot without leaving the game, with the keyboard or with the drum kit.
- **Chameleon crashes, flams and ghost notes**: play them for real without breaking your combo. eProDrums can find the settings of your flams while you play them with the metronome.
- **Sessions**: everything you play is recorded. Replay a song with other settings, without the drum kit. Click on an ignored hit to see the setting that ignored it. **Export Everything** puts the sessions, the results of the exercises, all the settings and the songs played in YARG (scores, replays, notes without the sound) in one file, to study them on another computer: there, **Open Export** shows it in a second eProDrums, without changing your own settings. You play on two computers? **Backups and Import** adds the exercises and the songs of an export to your own history, without counting anything twice. Your statistics of the exercises are also copied each day: a copy can be restored at any time.
- **Metronome**: tempo, time signature, tap tempo, pattern of clicks with your own sounds, silent measures to practice your timing, or the midi clock of another device. Its clicks are displayed behind your hits.
- **Timing**: are you early or late? The average and the regularity of your hits, for each pad.

  ![Timing of an exercise: average, regularity and result of each pad](src/doc/images/readme-timing.png)

- **Analysis**: one click after some songs or some exercises, and eProDrums proposes the settings to change: double hits, very weak false hits, hits which are all late, hi-hat closed when the song asked for an open one. Each value is tried with your own hits before it is proposed, and you see the result that your exercises and your songs would have had. It also finds the freezes of the computer, when the hits arrive late all at once: these missed notes are not yours. And from one session to the next, it tells which pad gets worse: more double hits, more very weak false hits or more hits at the maximum than usual, with the curve of this pad over your last sessions.

  ![Tab Analysis: the sound delay of the metronome and the retrig of the bass drum, checked with the same hits](src/doc/images/readme-analysis.png)

- **Exercises**: play a score with the metronome, and see each note that was not right, also the accents and the ghost notes. A report shows the bars and the pads to work on, and the color of each exercise shows your progress. It is too easy? Play faster than the goal. The tempo can also rise by itself: eProDrums starts slowly, then plays the exercise again, faster after each right attempt, up to the goal. Each exercise has its statistics, in its tooltip and in a window which follows the exercise that you play: time spent, attempts, best result, tempo and right notes of each attempt, the bars and the pads that you miss the most. It tells when you are stuck, with what to do, and when an exercise which is done is to play again: the list can show only these exercises. One click plays alone the bars that you miss the most. Between two exercises, hit a pad instead of a button. eProDrums can then look for better hi-hat settings with your own hits. 120 exercises are included in three packs: drum lessons from the first note to read, with a folder of fills, rock and metal, double pedal. You can also open your own LilyPond drum scores: they are in their own tab, My Scores, with the scores of your songs and of your patterns, and the pack does not change when you add them. Any score can be exported as a LilyPond file or as a PDF document. LilyPond is a free program that draws all these scores: eProDrums can download it for you. Sort them in folders, search them, and share the pack with its description and its scores in one file. The score can take the full screen, with a legend of its pads.

  ![Verse and chorus of a study after it was played: the right notes are green, the missing ones are orange, with the report under the score](src/doc/images/readme-exercises.png)

  ![Review of all the rhythms on the snare in full screen, with rolls, flams, accents and ghost notes: the violet notes were played with the wrong force](src/doc/images/readme-exercises-full-screen.png)

  ![Statistics of an exercise which is stuck at 100 bpm: time spent, attempts, best result, the tempo and the right notes of each attempt, the bars missed in the last ten attempts, and the right notes of each pad](src/doc/images/screen-exercise-statistics.png)

- **Your assistant can help** (Claude, ChatGPT, Gemini... with the MCP protocol): it can use all the features of eProDrums. It can be your drum teacher: it looks at your results and at the statistics of each exercise, chooses or writes your next exercise, and tells you what to improve. It follows your objectives with you, and tells how fast you play with each technique. It can also read what you played in a recorded session, try other settings (many values at once) with the same hits, prepare a slot or the metronome... It knows when you have finished to play, without a word from you. Your settings are not changed without your agreement, and nothing is connected by default. `eProDrums --mcp 47900` starts with the connection open, on the port of your choice.
- **Songs and beats of YARG**: the beats of the song you are playing are displayed behind your hits, with its tempo, its time signature, its verses and its choruses, even if YARG is on another computer. At the end of the song, its result is saved with them: percentage, extra hits, stars. You failed a song? Practice it at the same tempo with the metronome.
- **Report of each song of YARG**: your missed notes, your extra hits, the bars to work on, early or late during the whole song, and your last attempts. Two attempts of a song can be compared: the bars, the pads and the parts which are better or worse. The hard spots are the bars with an error in most of your attempts, and a strip shows all the bars of the song, darker where you miss more often. One click makes exercises with the bars that you miss: the hands, then the feet, then at the tempo of the song. Another click writes the score of the whole song, with its parts, its repeats, its endings and its coda. It reads the songs in folders (`notes.mid` or `notes.chart`) and the packages for Rock Band (CON). When a song has a track for the Elite Drums, these scores are written with it, because it is the nearest one to a real score: open and closed hi-hat, pedal of the hi-hat, flams, ghost notes, two crashes. For a song played on the Elite Drums, only the result is displayed for now.

  ![Report of a song: 97.2 %, the bars to work on, the curve of the timing, the last attempts, and the result of each pad and of each part](src/doc/images/readme-song.png)

- **All your songs of YARG**: sort them by result, difficulty, tempo or style, and find the ones to work on. eProDrums compares all your replays to find the small patterns that you miss in several songs, and the pads that you mix up. It writes exercises for them, from the pattern alone to the bars of your songs, and brings them back some days later until your songs show that you know them. It can also make a song for YARG with these patterns, to learn to read them on the highway.
- **New songs to try**: eProDrums also reads the songs that you have never played. It tells how each one should go, for example about 88 %, finds the songs with the same drum rhythms as the one that you like, and proposes the ones that will help you to progress.
- **What is in each song**: fills, snare rolls, fast parts and flams on the snare, hi-hat openings, disco beats, double pedal, triplets... Icons next to the title show what makes each song different. Choose the songs with one of them, with a lot of it or without it, or make a setlist to work on it. The songs with a track for the Elite Drums have the mark **ELITE**: their flams, their hi-hat openings, their ghost notes and their accents are the ones written by the author, without any guess.
- **Your progress**: the songs and the exercises of a week, a month, a year or since the beginning, compared with the same time before: time played, records beaten, first full combos, goals reached, and the patterns which are better or worse. With charts: time played each day or each month, average result and difficulty of the songs, missed notes of your weak patterns. **Your objectives** stay at the top: a full combo or a percentage in a song, a folder of exercises to finish. And **the fastest tempo of each technique** (hi-hat and ride, snare, fills on the toms, bass drum) tells how fast you play with right notes, how it changes over the months, and which songs are a little faster.

  ![Fastest tempo of each technique: one bar for each technique, their curves over a year, and songs a little faster to try](src/doc/images/screen-progress-speeds.png)

- **Setlists**: with the songs that you choose, played before or not, or proposed for you, a whole session for example. The next song is displayed in large letters while you play, and a setlist can become a playlist of YARG.

  ![List of the songs with the best result, the level, the difficulty, the tempo, the style and the weak point of each one. Three songs are selected: the pattern that they have in common is on the right](src/doc/images/readme-songs.png)

- **Light and dark themes**, or the same as your system.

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
