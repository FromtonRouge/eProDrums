%% title: From the double strokes to the roll
%% instructions: Follow the hands: R is the right one, L the left one. The same hands, two times faster: sixteenth notes with a slash. Each of them is a double stroke. With the quarter note after it, this is the nine stroke roll. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn4_"L" sn4_"R" | sn8:16_"L" sn:16_"R" sn8:16_"L" sn:16_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" | \break
    sn8:16_"L" sn:16_"R" sn4_"L" sn8:16_"R" sn:16_"L" sn16:32_"R" sn:32_"L" sn:32_"R" sn:32_"L" | sn16:32_"R" sn:32_"L" sn:32_"R" sn:32_"L" sn4_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn8:16_"L" sn:16_"R" | \break
    sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn8:16_"L" sn:16_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" sn4_"L" | sn16:32_"R" sn:32_"L" sn:32_"R" sn:32_"L" sn16:32_"R" sn:32_"L" sn:32_"R" sn:32_"L" sn8:16_"R" sn:16_"L" sn16:32_"R" sn:32_"L" sn:32_"R" sn:32_"L" | \break
    sn16:32_"R" sn:32_"L" sn:32_"R" sn:32_"L" sn16:32_"R" sn:32_"L" sn:32_"R" sn:32_"L" sn4_"R" sn16:32_"L" sn:32_"R" sn:32_"L" sn:32_"R" | sn4_"L" sn16:32_"R" sn:32_"L" sn:32_"R" sn:32_"L" sn16:32_"R" sn:32_"L" sn:32_"R" sn:32_"L" sn4_"R" |
    \bar "|."
  }
  \layout { }
}
