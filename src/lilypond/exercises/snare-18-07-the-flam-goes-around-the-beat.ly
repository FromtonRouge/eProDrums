%% title: The flam goes around the beat
%% instructions: Follow the hands: R is the right one, L the left one. All the places in the four sixteenth notes. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \acciaccatura sn8 sn16_"lR" sn_"L" sn_"R" sn_"L" \acciaccatura sn8 sn16_"lR" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"L" \acciaccatura sn8 sn16_"lR" sn_"L" sn4_"R" | sn16_"L" \acciaccatura sn8 sn16_"lR" sn_"L" sn_"R" sn16_"L" sn_"R" \acciaccatura sn8 sn16_"rL" sn_"R" sn16_"L" sn_"R" \acciaccatura sn8 sn16_"rL" sn_"R" sn8_"L" sn_"R" | \break
    sn16_"L" sn_"R" sn_"L" \acciaccatura sn8 sn16_"lR" sn16_"L" \acciaccatura sn8 sn16_"lR" sn_"L" sn_"R" sn4_"L" sn16_"R" sn_"L" \acciaccatura sn8 sn16_"lR" sn_"L" | sn16_"R" sn_"L" \acciaccatura sn8 sn16_"lR" sn_"L" sn16_"R" sn_"L" sn_"R" \acciaccatura sn8 sn16_"rL" sn8_"R" sn_"L" sn16_"R" sn_"L" sn_"R" \acciaccatura sn8 sn16_"rL" | \break
    sn8_"R" sn_"L" sn16_"R" sn_"L" \acciaccatura sn8 sn16_"lR" sn_"L" sn16_"R" \acciaccatura sn8 sn16_"rL" sn_"R" sn_"L" \acciaccatura sn8 sn16_"lR" sn_"L" sn_"R" sn_"L" | sn16_"R" \acciaccatura sn8 sn16_"rL" sn_"R" sn_"L" sn8_"R" sn_"L" \acciaccatura sn8 sn16_"lR" sn_"L" sn_"R" sn_"L" sn16_"R" \acciaccatura sn8 sn16_"rL" sn_"R" sn_"L" | \break
    \acciaccatura sn8 sn16_"lR" sn_"L" sn_"R" sn_"L" sn4_"R" sn16_"L" sn_"R" sn_"L" \acciaccatura sn8 sn16_"lR" \acciaccatura sn8 sn16_"rL" sn_"R" sn_"L" sn_"R" | sn4_"L" \acciaccatura sn8 sn16_"lR" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"L" sn_"R" \acciaccatura sn8 sn16_"rL" sn4_"R" |
    \bar "|."
  }
  \layout { }
}
