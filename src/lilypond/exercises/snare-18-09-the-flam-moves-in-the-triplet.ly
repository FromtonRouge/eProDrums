%% title: The flam moves in the triplet
%% instructions: Follow the hands: R is the right one, L the left one. On the second hit, or on the third one. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4^"R" \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"L" \acciaccatura sn8 sn8^"lR" } \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } | \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } sn4^"L" \tuplet 3/2 { sn8^"R" \acciaccatura sn8 sn8^"rL" sn^"R" } \tuplet 3/2 { sn8^"L" \acciaccatura sn8 sn8^"lR" sn^"L" } | \break
    sn4^"R" \tuplet 3/2 { sn8^"L" \acciaccatura sn8 sn8^"lR" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } \tuplet 3/2 { sn8^"L" \acciaccatura sn8 sn8^"lR" sn^"L" } | \tuplet 3/2 { sn8^"R" sn^"L" \acciaccatura sn8 sn8^"lR" } \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"L" \acciaccatura sn8 sn8^"lR" } sn4^"L" | \break
    \tuplet 3/2 { sn8^"R" \acciaccatura sn8 sn8^"rL" sn^"R" } \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } \tuplet 3/2 { sn8^"R" \acciaccatura sn8 sn8^"rL" sn^"R" } sn4^"L" | \tuplet 3/2 { sn8^"R" \acciaccatura sn8 sn8^"rL" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" \acciaccatura sn8 sn8^"rL" } \tuplet 3/2 { sn8^"R" sn^"L" \acciaccatura sn8 sn8^"lR" } sn4^"L" | \break
    \tuplet 3/2 { sn8^"R" sn^"L" \acciaccatura sn8 sn8^"lR" } \tuplet 3/2 { sn8^"L" \acciaccatura sn8 sn8^"lR" sn^"L" } sn4^"R" \tuplet 3/2 { sn8^"L" sn^"R" \acciaccatura sn8 sn8^"rL" } | \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } \tuplet 3/2 { sn8^"L" sn^"R" \acciaccatura sn8 sn8^"rL" } \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } sn4^"L" |
    \bar "|."
  }
  \layout { }
}
