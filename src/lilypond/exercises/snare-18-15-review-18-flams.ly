%% title: Review 18: flams
%% instructions: Follow the hands: R is the right one, L the left one. Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8^"R" sn^"L" sn8^"R" \acciaccatura sn8 sn4^"rL" sn8^"R" \acciaccatura sn8 sn16^"rL" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"R" | sn8^"L" \acciaccatura sn8 sn4^"lR" sn8^"L" \acciaccatura sn8 sn4^"lR" sn8^"L" sn^"R" | \break
    \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"R" sn16^"L" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"R" sn4^"L" | sn16^"R" sn^"L" sn^"R" \acciaccatura sn8 sn16^"rL" sn16^"R" sn^"L" sn^"R" \acciaccatura sn8 sn16^"rL" sn8^"R" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" | \break
    sn4^"R" \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"R" sn8^"L" \acciaccatura sn8 sn8^"lR" | \acciaccatura sn8 sn8.^"rL" sn16^"R" \acciaccatura sn8 sn8.^"rL" sn16^"R" \acciaccatura sn8 sn8^"rL" sn^"R" sn8^"L" sn^"R" | \break
    \acciaccatura sn8 sn8^"rL" sn^"R" sn8^"L" \acciaccatura sn8 sn8^"lR" sn16^"L" sn^"R" sn^"L" \acciaccatura sn8 sn16^"lR" r4 | \acciaccatura sn8 sn8^"rL" sn16^"R" sn^"L" r4 \acciaccatura sn8 sn16^"lR" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"L" sn16^"R" sn^"L" sn^"R" \acciaccatura sn8 sn16^"rL" | \break
    \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } sn8^"L" sn^"R" \acciaccatura sn8 sn8.^"rL" sn16^"R" \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"L" sn^"R" } | sn8^"L" sn^"R" r8 \acciaccatura sn8 sn8^"rL" sn16^"R" \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } | \break
    \acciaccatura sn8 sn4^"rL" sn4^"R" \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"L" sn^"R" } \acciaccatura sn8 sn8.^"rL" sn16^"R" | \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"L" r4 \acciaccatura sn8 sn8^"lR" sn^"L" | \break
    sn16^"R" \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"R" sn^"L" } sn4^"R" \acciaccatura sn8 sn8^"rL" sn16^"R" sn^"L" | \tuplet 3/2 { sn8^"R" sn^"L" \acciaccatura sn8 sn8^"lR" } sn16^"L" \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"R" sn8^"L" sn4^"R" | \break
    sn8^"L" \acciaccatura sn8 sn8^"lR" sn8^"L" sn^"R" \tuplet 3/2 { \acciaccatura sn8 sn8^"rL" sn^"R" sn^"L" } sn16^"R" \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" | \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"R" sn^"L" } \acciaccatura sn8 sn8^"lR" sn16^"L" sn^"R" sn8^"L" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"L" | \break
    sn16^"R" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"L" \tuplet 3/2 { sn8^"R" \acciaccatura sn8 sn8^"rL" sn^"R" } r8 \acciaccatura sn8 sn8^"rL" r4 | \acciaccatura sn8 sn16^"lR" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"L" sn8^"R" r4 \tuplet 3/2 { sn8^"L" sn^"R" \acciaccatura sn8 sn8^"rL" } | \break
    \acciaccatura sn8 sn16^"lR" sn^"L" sn8^"R" \acciaccatura sn8 sn4^"rL" \tuplet 3/2 { sn8^"R" sn^"L" \acciaccatura sn8 sn8^"lR" } r4 | sn4^"L" \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" sn8^"R" \acciaccatura sn8 sn8^"rL" \acciaccatura sn8 sn16^"lR" sn^"L" sn8^"R" | \break
    \tuplet 3/2 { sn8^"L" \acciaccatura sn8 sn8^"lR" sn^"L" } \tuplet 3/2 { sn8^"R" sn^"L" \acciaccatura sn8 sn8^"lR" } sn4^"L" r8 \acciaccatura sn8 sn8^"lR" | r4 sn16^"L" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"R" r8 \acciaccatura sn8 sn8^"rL" | \break
    r4 \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } \acciaccatura sn8 sn8^"rL" sn16^"R" sn^"L" \tuplet 3/2 { sn8^"R" \acciaccatura sn8 sn8^"rL" sn^"R" } | \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"L" \acciaccatura sn8 sn8.^"lR" sn16^"L" \tuplet 3/2 { sn8^"R" \acciaccatura sn8 sn8^"rL" sn^"R" } sn4^"L" |
    \bar "|."
  }
  \layout { }
}
