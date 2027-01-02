%% title: Ghost notes in sextuplets
%% instructions: Soft and even, like a carpet under the normal hits. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 \tuplet 6/4 { sn8 \ghost sn16 \ghost sn \ghost sn \ghost sn } \tuplet 6/4 { sn16 \ghost sn sn \ghost sn sn \ghost sn } \tuplet 6/4 { sn16 \ghost sn sn \ghost sn sn \ghost sn } | \tuplet 6/4 { sn16 \ghost sn \ghost sn sn \ghost sn \ghost sn } \tuplet 6/4 { sn16 \ghost sn \ghost sn sn \ghost sn \ghost sn } sn4 \tuplet 6/4 { sn16 \ghost sn \ghost sn \ghost sn \ghost sn \ghost sn } | \break
    sn4 sn8 \tuplet 3/2 { \ghost sn16 \ghost sn \ghost sn } \tuplet 6/4 { sn8 \ghost sn16 \ghost sn \ghost sn \ghost sn } \tuplet 6/4 { sn8 \ghost sn16 \ghost sn \ghost sn \ghost sn } | sn8 \tuplet 3/2 { \ghost sn16 \ghost sn \ghost sn } sn4 \tuplet 6/4 { sn16 \ghost sn \ghost sn sn \ghost sn \ghost sn } sn8 \tuplet 3/2 { \ghost sn16 \ghost sn \ghost sn } | \break
    \tuplet 6/4 { sn16 \ghost sn \ghost sn \ghost sn \ghost sn \ghost sn } \tuplet 6/4 { sn16 \ghost sn sn \ghost sn sn \ghost sn } \tuplet 6/4 { sn16 \ghost sn \ghost sn \ghost sn \ghost sn \ghost sn } sn4 | \tuplet 6/4 { sn8 \ghost sn16 \ghost sn \ghost sn \ghost sn } \tuplet 6/4 { sn16 \ghost sn \ghost sn \ghost sn \ghost sn \ghost sn } \tuplet 6/4 { sn8 \ghost sn16 \ghost sn \ghost sn \ghost sn } sn4 | \break
    \tuplet 6/4 { sn16 \ghost sn sn \ghost sn sn \ghost sn } sn4 sn8 \tuplet 3/2 { \ghost sn16 \ghost sn \ghost sn } \tuplet 6/4 { sn16 \ghost sn \ghost sn sn \ghost sn \ghost sn } | \tuplet 6/4 { sn16 \ghost sn \ghost sn sn \ghost sn \ghost sn } \tuplet 6/4 { sn16 \ghost sn \ghost sn \ghost sn \ghost sn \ghost sn } \tuplet 6/4 { sn16 \ghost sn \ghost sn sn \ghost sn \ghost sn } sn4 |
    \bar "|."
  }
  \layout { }
}
