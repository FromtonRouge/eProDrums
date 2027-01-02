%% title: The three figures with a long note
%% instructions: The place of the long note changes. The hands alternate, the right one begins. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16 sn8 sn16 sn4 sn8. sn16 sn8 sn | sn4 sn16 sn8. sn8 sn sn16 sn8. | sn16 sn8. sn8. sn16 sn8. sn16 sn4 | sn4 sn16 sn8 sn16 sn16 sn8. sn16 sn8. | \break
    sn8 sn sn8. sn16 sn16 sn8 sn16 sn16 sn8 sn16 | sn16 sn8 sn16 sn8 sn sn16 sn8 sn16 sn8. sn16 | sn8. sn16 sn16 sn8. sn4 sn16 sn8 sn16 | sn16 sn8. sn16 sn8 sn16 sn16 sn8. sn4 |
    \bar "|."
  }
  \layout { }
}
