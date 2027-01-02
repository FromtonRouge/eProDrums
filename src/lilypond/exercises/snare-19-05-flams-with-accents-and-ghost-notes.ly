%% title: Flams with accents and ghost notes
%% instructions: Follow the hands: R is the right one, L the left one. The flam is loud, the hits after it are soft. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8^"R" sn^"L" \tuplet 3/2 { \acciaccatura sn8 sn8^"lR"-> sn^"L" sn^"R" } \acciaccatura sn8 sn16^"rL"-> \ghost sn^"R" \ghost sn^"L" \ghost sn^"R" \acciaccatura sn8 sn16^"rL"-> sn^"R" sn^"L" sn^"R" | \acciaccatura sn8 sn16^"rL"-> \ghost sn^"R" \ghost sn^"L" \ghost sn^"R" \acciaccatura sn8 sn16^"rL"-> \ghost sn^"L" \acciaccatura sn8 sn16^"lR"-> \ghost sn^"R" sn8^"L" sn^"R" \tuplet 3/2 { \acciaccatura sn8 sn8^"rL"-> \ghost sn^"R" \ghost sn^"L" } | \break
    \acciaccatura sn8 sn16^"lR"-> \ghost sn^"R" \acciaccatura sn8 sn16^"rL"-> \ghost sn^"L" \acciaccatura sn8 sn16^"lR"-> sn^"R" \acciaccatura sn8 sn16^"rL"-> sn^"L" \acciaccatura sn8 sn16^"lR"-> sn^"L" sn^"R" sn^"L" sn4^"R" | \acciaccatura sn8 sn8^"rL"-> \ghost sn^"R" \acciaccatura sn8 sn16^"rL"-> \ghost sn^"R" \ghost sn^"L" \ghost sn^"L" sn4^"R" \tuplet 3/2 { \acciaccatura sn8 sn8^"rL"-> sn^"R" sn^"L" } | \break
    sn4^"R" \tuplet 3/2 { \acciaccatura sn8 sn8^"rL"-> \ghost sn^"R" \ghost sn^"L" } \tuplet 3/2 { \acciaccatura sn8 sn8^"lR"-> sn^"L" sn^"R" } \acciaccatura sn8 sn8^"rL"-> \ghost sn^"R" | \tuplet 3/2 { \acciaccatura sn8 sn8^"rL"-> sn^"R" sn^"L" } sn8^"R" sn^"L" \acciaccatura sn8 sn8^"lR"-> \ghost sn^"L" \acciaccatura sn8 sn16^"lR"-> \ghost sn^"R" \acciaccatura sn8 sn16^"rL"-> \ghost sn^"L" | \break
    \acciaccatura sn8 sn16^"lR"-> sn^"R" \acciaccatura sn8 sn16^"rL"-> sn^"L" sn4^"R" \acciaccatura sn8 sn16^"rL"-> \ghost sn^"R" \ghost sn^"L" \ghost sn^"L" \acciaccatura sn8 sn16^"lR"-> sn^"R" \acciaccatura sn8 sn16^"rL"-> sn^"L" | \acciaccatura sn8 sn16^"lR"-> \ghost sn^"L" \ghost sn^"R" \ghost sn^"R" \acciaccatura sn8 sn8^"rL"-> \ghost sn^"R" \tuplet 3/2 { \acciaccatura sn8 sn8^"rL"-> \ghost sn^"R" \ghost sn^"L" } sn4^"R" |
    \bar "|."
  }
  \layout { }
}
