%% title: Fills: big flams
%% instructions: A flam is one large hit: a soft note just before a strong one. On the quarter notes it is the heaviest fill of the rock: slow, and huge. Do not hurry between two flams. Goal: 90 % at 115 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat volta 4 { \oneVoice \stemUp \acciaccatura sn8 sn4 \acciaccatura sn8 sn4 \acciaccatura sn8 sn8 sn16 sn \acciaccatura sn8 sn4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp \acciaccatura sn8 sn4 \acciaccatura sn8 sn4 \acciaccatura sn8 sn8 sn16 sn \acciaccatura sn8 sn4 \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp \acciaccatura sn8 sn4 r8 \acciaccatura sn8 sn8 r4 \acciaccatura sn8 sn8 <sn tomfl> \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp \acciaccatura sn8 sn4 r8 \acciaccatura sn8 sn8 r4 \acciaccatura sn8 sn8 <sn tomfl> \voiceOne | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { \grace s8 s1 | }
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | \grace s8 s1 | }
    \repeat volta 4 { \grace s8 s1 | }
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | \grace s8 s1 | } bd1 |
    }
  >>
  \layout { }
}
