%% title: Flams in short figures
%% instructions: Follow the hands: R is the right one, L the left one. A flam, then single hits. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8_"R" sn_"L" \acciaccatura sn8 sn16_"lR" sn_"L" sn8_"R" \acciaccatura sn8 sn16_"rL" sn_"R" sn8_"L" sn4_"R" | sn4_"L" \acciaccatura sn8 sn8_"lR" sn16_"L" sn_"R" \acciaccatura sn8 sn8_"rL" sn16_"R" sn_"L" sn8_"R" sn_"L" | \break
    \acciaccatura sn8 sn16_"lR" sn_"L" sn8_"R" \acciaccatura sn8 sn16_"rL" sn_"R" sn8_"L" sn8_"R" sn_"L" \acciaccatura sn8 sn16_"lR" sn_"L" sn8_"R" | \acciaccatura sn8 sn8_"rL" sn16_"R" sn_"L" \acciaccatura sn8 sn8_"lR" sn16_"L" sn_"R" sn4_"L" \acciaccatura sn8 sn8_"lR" sn16_"L" sn_"R" | \break
    \acciaccatura sn8 sn16_"rL" sn_"R" sn8_"L" sn4_"R" \acciaccatura sn8 sn16_"rL" sn_"R" sn8_"L" \acciaccatura sn8 sn8_"lR" sn16_"L" sn_"R" | \acciaccatura sn8 sn8_"rL" sn16_"R" sn_"L" sn8_"R" sn_"L" \acciaccatura sn8 sn8_"lR" sn16_"L" sn_"R" \acciaccatura sn8 sn16_"rL" sn_"R" sn8_"L" | \break
    sn8_"R" sn_"L" \acciaccatura sn8 sn8_"lR" sn16_"L" sn_"R" \acciaccatura sn8 sn16_"rL" sn_"R" sn8_"L" \acciaccatura sn8 sn8_"lR" sn16_"L" sn_"R" | \acciaccatura sn8 sn16_"rL" sn_"R" sn8_"L" \acciaccatura sn8 sn16_"lR" sn_"L" sn8_"R" \acciaccatura sn8 sn8_"rL" sn16_"R" sn_"L" sn4_"R" |
    \bar "|."
  }
  \layout { }
}
