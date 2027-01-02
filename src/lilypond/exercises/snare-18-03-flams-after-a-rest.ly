%% title: Flams after a rest
%% instructions: Follow the hands: R is the right one, L the left one. Nothing on the click: the big note of the flam is exactly on the &. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \acciaccatura sn8 sn4_"lR" \acciaccatura sn8 sn4_"rL" sn4_"R" r8 \acciaccatura sn8 sn8_"rL" | sn8_"R" sn_"L" sn4_"R" sn8_"L" sn_"R" r8 \acciaccatura sn8 sn8_"rL" | \break
    \acciaccatura sn8 sn4_"lR" sn8_"L" sn_"R" \acciaccatura sn8 sn4_"rL" r8 \acciaccatura sn8 sn8_"lR" | sn4_"L" r8 \acciaccatura sn8 sn8_"lR" r8 \acciaccatura sn8 sn8_"rL" sn8_"R" sn_"L" | \break
    r8 \acciaccatura sn8 sn8_"lR" sn8_"L" sn_"R" r8 \acciaccatura sn8 sn8_"rL" sn4_"R" | r8 \acciaccatura sn8 sn8_"rL" sn4_"R" r8 \acciaccatura sn8 sn8_"rL" \acciaccatura sn8 sn4_"lR" | \break
    r8 \acciaccatura sn8 sn8_"rL" r8 \acciaccatura sn8 sn8_"lR" \acciaccatura sn8 sn4_"rL" r8 \acciaccatura sn8 sn8_"lR" | r8 \acciaccatura sn8 sn8_"rL" r8 \acciaccatura sn8 sn8_"lR" sn4_"L" sn4_"R" |
    \bar "|."
  }
  \layout { }
}
