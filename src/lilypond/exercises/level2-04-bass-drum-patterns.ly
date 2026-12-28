%% title: Four bass drum patterns
%% instructions: The hands do not change, only the foot. Each pattern is played twice, then they follow each other: read one measure ahead while you play. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 2 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | } \repeat volta 2 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | } \repeat volta 2 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | } \repeat volta 2 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | } \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd4 s bd s | } \repeat volta 2 { bd4 s bd8 bd s4 | } \repeat volta 2 { bd4 s8 bd bd4 s | } \repeat volta 2 { bd8 bd s4 bd8 bd s4 | }
    bd4 s bd s | bd4 s bd8 bd s4 | bd4 s8 bd bd4 s | bd8 bd s4 bd8 bd s4 |
    }
  >>
  \layout { }
}
