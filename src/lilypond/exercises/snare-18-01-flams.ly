%% title: Flams
%% instructions: Follow the hands: R is the right one, L the left one. lR: the left hand plays the small note, a little before the right one. rL is the reverse. It is only one hit, but large. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \acciaccatura sn8 sn4_"lR" \acciaccatura sn8 sn4_"rL" \acciaccatura sn8 sn4_"lR" \acciaccatura sn8 sn4_"rL" | sn4_"R" \acciaccatura sn8 sn4_"rL" sn4_"R" sn4_"L" | \break
    \acciaccatura sn8 sn4_"lR" sn4_"L" sn4_"R" \acciaccatura sn8 sn4_"rL" | sn4_"R" \acciaccatura sn8 sn4_"rL" \acciaccatura sn8 sn4_"lR" sn4_"L" | \break
    \acciaccatura sn8 sn4_"lR" \acciaccatura sn8 sn4_"rL" \acciaccatura sn8 sn4_"lR" \acciaccatura sn8 sn4_"rL" | \acciaccatura sn8 sn4_"lR" sn4_"L" \acciaccatura sn8 sn4_"lR" \acciaccatura sn8 sn4_"rL" | \break
    \acciaccatura sn8 sn4_"lR" \acciaccatura sn8 sn4_"rL" sn4_"R" \acciaccatura sn8 sn4_"rL" | \acciaccatura sn8 sn4_"lR" \acciaccatura sn8 sn4_"rL" \acciaccatura sn8 sn4_"lR" sn4_"L" |
    \bar "|."
  }
  \layout { }
}
