%% title: Triplets with rests and syncopations
%% instructions: Silences in both worlds. The hands alternate, the right one begins. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn4 sn8 \tuplet 3/2 { r8 sn sn } sn8 sn | \tuplet 3/2 { sn8 r sn } sn8 sn4 sn8 r4 | sn4 r8 sn \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 r sn } | \tuplet 3/2 { sn8 r sn } \tuplet 3/2 { sn8 r sn } r4 \tuplet 3/2 { sn8 r sn } | \break
    \tuplet 3/2 { r8 sn sn } \tuplet 3/2 { r8 sn sn } \tuplet 3/2 { sn8 r sn } sn4 | r4 r8 sn r8 sn \tuplet 3/2 { r8 sn sn } | r8 sn r4 \tuplet 3/2 { r8 sn sn } r8 sn | r8 sn \tuplet 3/2 { sn8 sn r } r8 sn sn4 |
    \bar "|."
  }
  \layout { }
}
