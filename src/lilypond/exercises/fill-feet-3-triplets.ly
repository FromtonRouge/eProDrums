%% title: Triplets with the foot
%% instructions: A 3 above the notes: three notes in one beat, count 1 trip let. Right, left, foot: the most famous fill of the seventies. When it is regular, it goes fast without any effort. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 4 { \oneVoice \stemUp \tuplet 3/2 { sn8 tomfl bd } \tuplet 3/2 { sn8 tomfl bd } \tuplet 3/2 { sn8 tomfl bd } <sn tomfl>4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp \tuplet 3/2 { sn8 tomfl bd } \tuplet 3/2 { sn8 tomfl bd } \tuplet 3/2 { sn8 tomfl bd } <sn tomfl>4 \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp \tuplet 3/2 { sn8 sn bd } \tuplet 3/2 { tomfl8 tomfl bd } \tuplet 3/2 { sn8 sn bd } \tuplet 3/2 { tomfl8 sn bd } \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp \tuplet 3/2 { sn8 sn bd } \tuplet 3/2 { tomfl8 tomfl bd } \tuplet 3/2 { sn8 sn bd } \tuplet 3/2 { tomfl8 sn bd } \voiceOne | } cymc1 |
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
