%% title: Study: hard rock song
%% instructions: Introduction on the crash, verse, chorus, half-time bridge and a last big chorus. Each change has its own fill. Keep some strength for the end, and record yourself: the tempo must be the same at the end. Goal: 90 % at 120 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 100
    cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | \oneVoice \stemUp <sn tomfl>8 <sn tomfl> <sn tomfl> <sn tomfl> sn16 sn sn sn sn sn sn sn \voiceOne | \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    \alternative { \volta 1 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | } \volta 2 { hhc8 hhc <hhc sn> hhc \oneVoice \stemUp sn8 sn16 sn tomfl8 <sn tomfl> \voiceOne | } } } \repeat volta 4 { cymc4 <cymc sn> cymc <cymc sn> | \textEndMark "x 4" } cymc8 hhc hhc hhc <hhc sn> hhc hhc hhc | \break
    hhc8 hhc hhc hhc <hhc sn> hhc hhc hhc | hhc8 hhc hhc hhc <hhc sn> hhc hhc hhc | \oneVoice \stemUp <sn tomfl>4 r8 <sn tomfl> sn16 sn sn sn <sn tomfl>8 <sn tomfl> \voiceOne | \repeat volta 4 { cymc4 <cymc sn> cymc <cymc sn> | \textEndMark "x 4" } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | s1 |
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    \alternative { \volta 1 { bd4 s bd8 bd s4 | } \volta 2 { bd4 s s2 | } } } \repeat volta 4 { bd4 s8 bd bd4 s | } bd4 s s s8 bd |
    bd4 s s s8 bd | bd4 s s s8 bd | s1 | \repeat volta 4 { bd8 bd s4 bd8 bd s4 | } bd1 |
    }
  >>
  \layout { }
}
