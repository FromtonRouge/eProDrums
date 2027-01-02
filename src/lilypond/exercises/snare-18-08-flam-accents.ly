%% title: Flam accents
%% instructions: Follow the hands: R is the right one, L the left one. A flam and two hits in each triplet: the first hand changes on each click. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } | sn4^"R" \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } sn4^"R" sn4^"L" | \break
    \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } | \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } sn4^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } | \break
    \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } sn4^"L" \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } | \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } | \break
    \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } sn4^"R" \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } | \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } sn4^"L" |
    \bar "|."
  }
  \layout { }
}
