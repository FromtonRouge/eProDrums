%% title: Between the snare and the hi-hat
%% instructions: The two hands stay on the hi-hat and on the snare, and the snare walks through the measure. It is a fill, but the beat does not stop: ideal for a quiet verse. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 4 { \oneVoice \stemUp hhc16 hhc sn hhc hhc sn hhc hhc sn hhc hhc sn hho4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp hhc16 hhc sn hhc hhc sn hhc hhc sn hhc hhc sn hho4 \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp <hhc bd>16 hhc sn hhc hhc sn hhc hhc <hhc bd> hhc sn hhc sn sn <sn tomfl>8 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp <hhc bd>16 hhc sn hhc hhc sn hhc hhc <hhc bd> hhc sn hhc sn sn <sn tomfl>8 \voiceOne | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { s1 | }
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | s1 | }
    \repeat volta 4 { s1 | }
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | s1 | } bd1 |
    }
  >>
  \layout { }
}
