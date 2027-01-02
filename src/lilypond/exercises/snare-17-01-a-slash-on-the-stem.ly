%% title: A slash on the stem
%% instructions: Follow the hands: R is the right one, L the left one. One slash on the stem: the same hand plays two hits. The first two measures sound the same, only the writing changes. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16_"R" sn_"R" sn_"L" sn_"L" sn16_"R" sn_"R" sn_"L" sn_"L" sn16_"R" sn_"R" sn_"L" sn_"L" sn16_"R" sn_"R" sn_"L" sn_"L" | sn8:16_"R" sn:16_"L" sn8:16_"R" sn:16_"L" sn8:16_"R" sn:16_"L" sn8:16_"R" sn:16_"L" | \break
    sn8_"R" sn_"L" sn8:16_"R" sn:16_"L" sn8_"R" sn_"L" sn4_"R" | sn4_"L" sn8:16_"R" sn:16_"L" sn8:16_"R" sn:16_"L" sn8_"R" sn_"L" | \break
    sn8:16_"R" sn:16_"L" sn8_"R" sn_"L" sn4_"R" sn8:16_"L" sn:16_"R" | sn8:16_"L" sn:16_"R" sn4_"L" sn8_"R" sn_"L" sn8:16_"R" sn:16_"L" | \break
    sn8:16_"R" sn:16_"L" sn4_"R" sn8:16_"L" sn:16_"R" sn8:16_"L" sn:16_"R" | sn8:16_"L" sn:16_"R" sn8:16_"L" sn:16_"R" sn4_"L" sn4_"R" |
    \bar "|."
  }
  \layout { }
}
