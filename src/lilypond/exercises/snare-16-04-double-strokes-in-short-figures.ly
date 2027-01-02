%% title: Double strokes in short figures
%% instructions: Follow the hands: R is the right one, L the left one. One hand plays the long note, the other one the two quick hits, or the reverse. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"R" sn16_"L" sn_"L" sn8_"R" sn8_"L" sn_"R" sn16_"L" sn_"L" sn_"R" sn_"R" | sn16_"L" sn_"L" sn_"R" sn_"R" sn16_"L" sn_"L" sn8_"R" sn16_"L" sn_"L" sn8_"R" sn8_"L" sn_"R" | \break
    sn8_"L" sn_"R" sn8_"L" sn16_"R" sn_"R" sn16_"L" sn_"L" sn_"R" sn_"R" sn8_"L" sn16_"R" sn_"R" | sn16_"L" sn_"L" sn8_"R" sn16_"L" sn_"L" sn_"R" sn_"R" sn8_"L" sn16_"R" sn_"R" sn4_"L" | \break
    sn8_"R" sn16_"L" sn_"L" sn8_"R" sn16_"L" sn_"L" sn4_"R" sn16_"L" sn_"L" sn8_"R" | sn8_"L" sn16_"R" sn_"R" sn8_"L" sn_"R" sn16_"L" sn_"L" sn8_"R" sn8_"L" sn16_"R" sn_"R" | \break
    sn16_"L" sn_"L" sn8_"R" sn4_"L" sn8_"R" sn16_"L" sn_"L" sn16_"R" sn_"R" sn8_"L" | sn8_"R" sn16_"L" sn_"L" sn8_"R" sn16_"L" sn_"L" sn16_"R" sn_"R" sn8_"L" sn4_"R" |
    \bar "|."
  }
  \layout { }
}
