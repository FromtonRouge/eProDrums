%% title: Ghost notes and dotted figures
%% instructions: The short hits are soft. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16 \ghost sn8. \ghost sn16 sn8 \ghost sn16 \ghost sn16 sn8 \ghost sn16 sn8 sn | sn8 sn sn16 sn8 \ghost sn16 \ghost sn16 sn8. \ghost sn16 sn8. | \break
    sn8. \ghost sn16 sn4 \ghost sn8. sn16 sn16 \ghost sn8. | sn16 sn8 \ghost sn16 sn16 \ghost sn8. sn4 sn16 sn8 \ghost sn16 | \break
    sn16 \ghost sn8 sn16 sn8 sn sn8. \ghost sn16 sn16 \ghost sn8 sn16 | sn4 \ghost sn16 sn8. sn16 sn8 \ghost sn16 sn8. \ghost sn16 | \break
    \ghost sn16 sn8. sn8. \ghost sn16 sn8 sn \ghost sn8. sn16 | \ghost sn16 sn8 \ghost sn16 sn16 \ghost sn8 sn16 sn16 \ghost sn8 sn16 sn4 |
    \bar "|."
  }
  \layout { }
}
