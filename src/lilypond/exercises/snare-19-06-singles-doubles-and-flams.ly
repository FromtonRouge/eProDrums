%% title: Singles, doubles and flams
%% instructions: Follow the hands: R is the right one, L the left one. Three ways to play the same rhythms. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } sn16^"R" sn^"L" sn^"R" sn^"R" sn8^"L" sn^"R" | sn4^"L" sn16^"R" sn^"L" sn^"R" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" | \break
    sn4^"R" \tuplet 3/2 { sn8^"L" sn^"R" sn^"R" } \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } sn16^"R" sn^"L" sn^"R" sn^"L" | \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"R" sn8^"L" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"R" sn16^"L" sn^"L" sn^"R" sn^"R" | \break
    sn8^"L" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"R" sn16^"L" sn^"L" sn^"R" sn^"R" \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } | \acciaccatura sn8 sn16^"lR" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"L" sn4^"R" \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"L" sn^"R" } \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"L" | \break
    \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"R" sn^"L" } sn16^"R" sn^"R" sn^"L" sn^"L" sn4^"R" sn16^"L" sn^"R" sn^"L" sn^"L" | \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } sn4^"R" | \break
    sn16^"L" sn^"R" sn^"L" sn^"R" \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } sn8^"R" sn^"L" \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } | sn16^"L" sn^"R" sn^"L" sn^"L" \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"R" sn^"L" } sn8^"R" sn^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } | \break
    \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } sn16^"R" sn^"L" sn^"R" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"L" sn4^"R" | \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"R" sn16^"L" sn^"R" sn^"L" sn^"R" sn8^"L" sn^"R" | \break
    sn16^"L" sn^"L" sn^"R" sn^"R" sn8^"L" sn^"R" \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } \acciaccatura sn8 sn16^"lR" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"L" | sn8^"R" sn^"L" sn16^"R" sn^"L" sn^"R" sn^"R" \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"R" sn^"L" } | \break
    sn16^"R" sn^"L" sn^"R" sn^"R" sn4^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } | sn16^"R" sn^"L" sn^"R" sn^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" sn4^"R" |
    \bar "|."
  }
  \layout { }
}
