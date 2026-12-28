%% title: Punk: fast beat
%% instructions: The bass drum pushes the snare all the time. At a high tempo the hands stay low and near the drums. If the arm becomes hard, stop, shake it and go back 10 bpm. Goal: 90 % at 170 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 120
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | } \break
    \repeat volta 4 { hhc4 <hhc sn> hhc <hhc sn> | \textEndMark "x 4" } cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \repeat volta 2 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | }
    \repeat volta 4 { bd4 s8 bd s bd s4 | } bd4 s8 bd s bd s4 | bd4 s8 bd s bd s4 | \repeat volta 2 { bd4 s8 bd s bd s4 | } bd1 |
    }
  >>
  \layout { }
}
