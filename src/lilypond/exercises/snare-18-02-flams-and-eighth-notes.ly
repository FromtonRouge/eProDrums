%% title: Flams and eighth notes
%% instructions: Follow the hands: R is the right one, L the left one. The flam on the click, then between the clicks. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \acciaccatura sn8 sn8_"lR" sn_"L" sn8_"R" sn_"L" sn8_"R" \acciaccatura sn8 sn8_"rL" sn8_"R" sn_"L" | sn4_"R" sn8_"L" \acciaccatura sn8 sn8_"lR" \acciaccatura sn8 sn8_"rL" sn_"R" sn4_"L" | \break
    sn8_"R" \acciaccatura sn8 sn8_"rL" sn8_"R" \acciaccatura sn8 sn8_"rL" sn4_"R" sn8_"L" \acciaccatura sn8 sn8_"lR" | \acciaccatura sn8 sn8_"rL" sn_"R" sn4_"L" \acciaccatura sn8 sn8_"lR" sn_"L" \acciaccatura sn8 sn8_"lR" sn_"L" | \break
    sn8_"R" sn_"L" \acciaccatura sn8 sn8_"lR" sn_"L" \acciaccatura sn8 sn8_"lR" sn_"L" sn8_"R" \acciaccatura sn8 sn8_"rL" | sn8_"R" sn_"L" \acciaccatura sn8 sn8_"lR" sn_"L" sn8_"R" \acciaccatura sn8 sn8_"rL" \acciaccatura sn8 sn8_"lR" sn_"L" | \break
    sn8_"R" \acciaccatura sn8 sn8_"rL" \acciaccatura sn8 sn8_"lR" sn_"L" sn8_"R" sn_"L" sn8_"R" \acciaccatura sn8 sn8_"rL" | \acciaccatura sn8 sn8_"lR" sn_"L" sn8_"R" \acciaccatura sn8 sn8_"rL" sn8_"R" \acciaccatura sn8 sn8_"rL" sn4_"R" |
    \bar "|."
  }
  \layout { }
}
