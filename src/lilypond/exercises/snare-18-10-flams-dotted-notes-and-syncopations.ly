%% title: Flams, dotted notes and syncopations
%% instructions: Follow the hands: R is the right one, L the left one. The flam is on the long note. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"R" sn8_"L" \acciaccatura sn8 sn4_"lR" sn8_"L" sn4_"R" | sn8_"L" \acciaccatura sn8 sn4_"lR" sn8_"L" \acciaccatura sn8 sn4_"lR" sn8_"L" sn_"R" | \break
    sn8_"L" sn_"R" \acciaccatura sn8 sn4_"rL" \acciaccatura sn8 sn8._"lR" sn16_"L" \acciaccatura sn8 sn4_"lR" | \acciaccatura sn8 sn8._"rL" sn16_"R" sn8_"L" sn_"R" sn8_"L" \acciaccatura sn8 sn4_"lR" sn8_"L" | \break
    \acciaccatura sn8 sn8._"lR" sn16_"L" sn8_"R" \acciaccatura sn8 sn4_"rL" sn8_"R" sn8_"L" sn_"R" | \acciaccatura sn8 sn4_"rL" \acciaccatura sn8 sn8._"lR" sn16_"L" sn8_"R" sn_"L" \acciaccatura sn8 sn8._"lR" sn16_"L" | \break
    \acciaccatura sn8 sn8._"lR" sn16_"L" sn4_"R" \acciaccatura sn8 sn8._"rL" sn16_"R" \acciaccatura sn8 sn8._"rL" sn16_"R" | \acciaccatura sn8 sn8._"rL" sn16_"R" \acciaccatura sn8 sn8._"rL" sn16_"R" sn4_"L" sn4_"R" |
    \bar "|."
  }
  \layout { }
}
