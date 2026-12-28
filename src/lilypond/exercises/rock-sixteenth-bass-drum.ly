%% title: Hard rock: the short bass drum note
%% instructions: A short bass drum hit just before a beat gives its weight to the hard rock. It is after the hi-hat, not with it: play the short and the long hit in one movement of the foot. Goal: 90 % at 95 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 75
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s8. bd16 bd4 s | bd4 s8. bd16 bd4 s | bd4 s8. bd16 bd4 s | bd4 s8. bd16 bd4 s |
    bd4 s bd8. bd16 s4 | bd4 s bd8. bd16 s4 | bd4 s bd8. bd16 s4 | bd4 s bd8. bd16 s4 |
    bd4 s8. bd16 bd8 bd s4 | bd4 s8. bd16 bd8 bd s4 | bd4 s8. bd16 bd8 bd s4 | bd4 s8. bd16 bd8 bd s4 |
    }
  >>
  \layout { }
}
