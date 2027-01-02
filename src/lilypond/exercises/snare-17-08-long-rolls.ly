%% title: Long rolls
%% instructions: Follow the hands: R is the right one, L the left one. Nine, seventeen, then twenty-five and thirty-three strokes. Breathe, and keep the sound even. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16:32_"R" sn:32_"L" sn:32_"R" sn:32_"L" sn4_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn4_"L" | sn4_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn4_"L" sn4_"R" | \break
    sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn4_"L" sn4_"R" | sn4_"L" sn16:32_"R" sn:32_"L" sn:32_"R" sn:32_"L" sn16:32_"R" sn:32_"L" sn:32_"R" sn:32_"L" sn4_"R" | \break
    sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn4_"L" | sn4_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" | \break
    sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" | sn4_"L" sn4_"R" sn4_"L" sn4_"R" |
    \bar "|."
  }
  \layout { }
}
