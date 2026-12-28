%% title: Fills: triplets of the seventies
%% instructions: Hands, hands, foot: the triplets of the great hard rock drummers. The variation spreads them: three hits for two beats, against the click. Keep the click in the left foot. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat volta 4 { \oneVoice \stemUp \tuplet 3/2 { <sn tomfl>8 <sn tomfl> bd } \tuplet 3/2 { <sn tomfl>8 <sn tomfl> bd } \tuplet 3/2 { sn8 sn bd } <sn tomfl>4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp \tuplet 3/2 { <sn tomfl>8 <sn tomfl> bd } \tuplet 3/2 { <sn tomfl>8 <sn tomfl> bd } \tuplet 3/2 { sn8 sn bd } <sn tomfl>4 \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp \tuplet 3/2 { <sn tomfl>4 <sn tomfl> bd } \tuplet 3/2 { <sn tomfl>4 <sn tomfl> <cymc bd> } \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp \tuplet 3/2 { <sn tomfl>4 <sn tomfl> bd } \tuplet 3/2 { <sn tomfl>4 <sn tomfl> <cymc bd> } \voiceOne | } cymc1 |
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
