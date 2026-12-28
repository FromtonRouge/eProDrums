%% title: The bass drum between the beats
%% instructions: First two hits in a row on 3 and, then the bass drum just after the snare. It falls between two clicks, but always with a hit of the hi-hat: listen to your right hand. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 70
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s8 bd bd4 s |
    bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 |
    }
  >>
  \layout { }
}
