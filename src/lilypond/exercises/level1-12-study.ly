%% title: Study: your first song
%% instructions: A small song: a verse, a fill, then a chorus on the ride. The three fills are different, but all of them end on the 4 so that the hand has the time to reach the crash. Read it and sing it before you play. If you make an error, do not stop: catch the next 1. Goal: 90 % at 80 bpm, then go to the level 2.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp sn4 sn tomfl tomfl \voiceOne | cymc8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \break
    cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \oneVoice \stemUp sn8 sn tomfl4 sn8 sn tomfl4 \voiceOne | cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp sn4 tomfl sn8 sn <sn tomfl>4 \voiceOne | cymc8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \break
    cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s bd s | bd4 s bd s | bd4 s bd s | s1 | bd4 s bd s |
    bd4 s bd s | bd4 s bd s | s1 | bd4 s bd s | bd4 s bd s |
    bd4 s bd s | s1 | bd4 s bd s | bd4 s bd s | bd4 s bd s |
    bd4 s bd s | bd1 |
    }
  >>
  \layout { }
}
