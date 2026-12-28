%% title: A fill of one beat
%% instructions: Three measures of beat, then a fill on the last beat: four sixteenth notes, then two other rhythms, and the snare with the floor tom. Count aloud: the 1 after the fill must be on the click. A fill is a phrase: sing it before you play it. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    \alternative { \volta 1 { hhc8 hhc <hhc sn> hhc hhc hhc \oneVoice \stemUp sn16 sn sn sn \voiceOne | } \volta 2 { hhc8 hhc <hhc sn> hhc hhc hhc \oneVoice \stemUp sn8 sn16 sn \voiceOne | } } } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    \alternative { \volta 1 { hhc8 hhc <hhc sn> hhc hhc hhc \oneVoice \stemUp sn16 sn tomfl8 \voiceOne | } \volta 2 { hhc8 hhc <hhc sn> hhc hhc hhc \oneVoice \stemUp sn8 <sn tomfl> \voiceOne | } } } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    \alternative { \volta 1 { bd4 s bd s | } \volta 2 { bd4 s bd s | } } }
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    \alternative { \volta 1 { bd4 s bd s | } \volta 2 { bd4 s bd s | } } } bd1 |
    }
  >>
  \layout { }
}
