%% title: Fills: crash, three, three, two
%% instructions: The crash and the bass drum on 1, on 2 and, and on 4: 3 + 3 + 2, the rhythm of hundreds of rock songs. The two hands fill the holes together. The variation is only the skeleton: strong, and with silences. Goal: 90 % at 120 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 85
    \repeat volta 4 { \oneVoice \stemUp <cymc bd>8 <sn tomfl> <sn tomfl> <cymc bd> <sn tomfl> <sn tomfl> <cymc bd> <sn tomfl> \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp <cymc bd>8 <sn tomfl> <sn tomfl> <cymc bd> <sn tomfl> <sn tomfl> <cymc bd> <sn tomfl> \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp <cymc bd>8 r <sn tomfl> <cymc bd> r <sn tomfl> <cymc bd> <sn tomfl> \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp <cymc bd>8 r <sn tomfl> <cymc bd> r <sn tomfl> <cymc bd> <sn tomfl> \voiceOne | } cymc1 |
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
