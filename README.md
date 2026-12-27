eProDrums
=========

Play **Rock Band** and **YARG** like on a real drum kit.

eProDrums sits between your electronic drum kit and the game. It receives what you play, corrects it, and sends the result to the game.

![The drum kit sends midi notes to eProDrums, which sends corrected notes to the game](src/doc/images/diagram-flow.png)

![Main window of eProDrums](src/doc/images/screen-main.png)

Features
--------

- **No more double hits**: the small false hits that follow a strong hit are ignored, with separate settings for each drum and cymbal. You see your hits and the effect of the settings at once.

  ![Hits of a snare, the false ones have a red cross](src/doc/images/screen-double-hits-after.png)

- **Real hi-hat**: closed, half-open or open, from the position, the speed and the acceleration of the pedal.

  ![Hi-hat opened quickly, then slowly](src/doc/images/screen-hi-hat-rock-band.png)

- **One slot per game**: ready-to-use settings for Rock Band and for YARG Elite Drums. Change the slot without leaving the game, with the keyboard or with the drum kit.
- **Chameleon crashes, flams and ghost notes**: play them for real without breaking your combo.
- **Sessions**: record a song and replay it with other settings, without the drum kit. Click on an ignored hit to see the setting that ignored it.
- **Metronome**: tempo, time signature, tap tempo, pattern of clicks with your own sounds, silent measures to practice your timing, or the midi clock of another device. Its clicks are displayed behind your hits.

Documentation
-------------

The manual is in the application: menu **?**, then **Help**. It explains the connections, the first start and each setting with diagrams and screenshots. Its pages are in [src/doc](src/doc).

Installation
------------

There is no installer to download at the moment. [INSTALL.md](INSTALL.md) explains how to build the application and its Windows installer from the source code.

For a game on the same computer, such as YARG, you also need a virtual midi cable: [loopMIDI](https://www.tobias-erichsen.de/software/loopmidi.html).

Icons
-----

Fugue Icons (C) 2013 Yusuke Kamiyamane, and [Aha-Soft](http://www.aha-soft.com). See [about.txt](src/doc/about.txt).
