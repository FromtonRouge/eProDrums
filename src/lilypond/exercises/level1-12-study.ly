%% title: Study: your first song
%% instructions: A small song: a verse, a fill of four hits around the drums, then a chorus on the ride. Before you play, read it and sing it. If you make an error, do not stop: catch the next 1. Goal: 90 % at 80 bpm, then go to the level 2.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 70
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | sn4 tomh tomml tomfl | \break
    cymc8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | sn4 tomh tomml tomfl | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | sn4 tomh tomml tomfl | \break
    cymc8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s bd s | bd4 s bd s | bd4 s bd s | s1 |
    bd4 s bd s | bd4 s bd s | bd4 s bd s | s1 |
    bd4 s bd s | bd4 s bd s | bd4 s bd s | s1 |
    bd4 s bd s | bd4 s bd s | bd4 s bd s | bd4 s bd s | bd1 |
    }
  >>
  \layout { }
}
