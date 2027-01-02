%% title: Flams, sextuplets and rolls
%% instructions: Follow the hands: R is the right one, L the left one. The flam opens the figure, or closes the roll. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4^"R" sn16:32^"L" sn:32^"R" \acciaccatura sn8 sn8^"rL" \acciaccatura sn8 sn4^"lR" sn16:32^"L" sn:32^"R" \acciaccatura sn8 sn8^"rL" | \acciaccatura sn8 sn4^"lR" \acciaccatura sn8 sn8^"rL" sn16:32^"R" sn:32^"L" sn8^"R" sn^"L" \tuplet 6/4 { \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" sn^"R" sn^"L" } | \break
    \tuplet 6/4 { \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" sn^"R" sn^"L" } \tuplet 6/4 { \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" sn^"R" sn^"L" } sn16:32^"R" sn:32^"L" \acciaccatura sn8 sn8^"lR" sn8^"L" sn^"R" | \acciaccatura sn8 sn8^"rL" sn16:32^"R" sn:32^"L" sn4^"R" \acciaccatura sn8 sn8^"rL" sn16:32^"R" sn:32^"L" \acciaccatura sn8 sn8^"lR" sn16:32^"L" sn:32^"R" | \break
    sn16:32^"L" sn:32^"R" \acciaccatura sn8 sn8^"rL" \acciaccatura sn8 sn8^"lR" sn16:32^"L" sn:32^"R" \tuplet 6/4 { \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"R" sn^"L" sn^"R" } sn4^"L" | sn8^"R" sn^"L" sn16:32^"R" sn:32^"L" \acciaccatura sn8 sn8^"lR" \tuplet 6/4 { \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"R" sn^"L" sn^"R" } \acciaccatura sn8 sn8^"rL" sn16:32^"R" sn:32^"L" | \break
    \tuplet 6/4 { \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" sn^"R" sn^"L" } sn8^"R" sn^"L" \acciaccatura sn8 sn8^"lR" sn16:32^"L" sn:32^"R" sn16:32^"L" sn:32^"R" \acciaccatura sn8 sn8^"rL" | \acciaccatura sn8 sn8^"lR" sn16:32^"L" sn:32^"R" \acciaccatura sn8 sn4^"rL" sn16:32^"R" sn:32^"L" \acciaccatura sn8 sn8^"lR" sn4^"L" |
    \bar "|."
  }
  \layout { }
}
