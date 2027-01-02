%% title: Single and double strokes
%% instructions: Follow the hands: R is the right one, L the left one. The rhythm does not change, only the hands: nobody must hear the difference. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"R" sn_"L" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" | sn4_"R" sn4_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"R" sn_"L" sn_"L" | \break
    sn4_"R" sn16_"L" sn_"L" sn_"R" sn_"R" sn16_"L" sn_"L" sn_"R" sn_"R" sn4_"L" | sn16_"R" sn_"R" sn_"L" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn4_"R" sn16_"L" sn_"L" sn_"R" sn_"R" | \break
    sn16_"L" sn_"L" sn_"R" sn_"R" sn4_"L" sn16_"R" sn_"R" sn_"L" sn_"L" sn16_"R" sn_"R" sn_"L" sn_"L" | sn16_"R" sn_"R" sn_"L" sn_"L" sn16_"R" sn_"L" sn_"R" sn_"L" sn16_"R" sn_"R" sn_"L" sn_"L" sn16_"R" sn_"R" sn_"L" sn_"L" | \break
    sn16_"R" sn_"R" sn_"L" sn_"L" sn16_"R" sn_"R" sn_"L" sn_"L" sn4_"R" sn16_"L" sn_"L" sn_"R" sn_"R" | sn16_"L" sn_"R" sn_"L" sn_"R" sn16_"L" sn_"L" sn_"R" sn_"R" sn16_"L" sn_"L" sn_"R" sn_"R" sn4_"L" |
    \bar "|."
  }
  \layout { }
}
