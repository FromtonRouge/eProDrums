%% title: All the sixteenth notes
%% instructions: The six figures together. The hands alternate, the right one begins. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn16 sn sn16 sn sn8 sn16 sn sn8 sn4 | sn4 sn8 sn16 sn sn8 sn16 sn sn8. sn16 | sn8 sn sn16 sn8 sn16 sn16 sn8 sn16 sn8 sn16 sn | sn16 sn8. sn8. sn16 sn8. sn16 sn8 sn | \break
    sn8. sn16 sn16 sn sn sn sn8 sn sn16 sn sn sn | sn16 sn8 sn16 sn4 sn16 sn8. sn16 sn sn8 | sn16 sn sn8 sn16 sn8. sn4 sn16 sn8 sn16 | sn16 sn sn sn sn16 sn8. sn16 sn sn sn sn4 |
    \bar "|."
  }
  \layout { }
}
