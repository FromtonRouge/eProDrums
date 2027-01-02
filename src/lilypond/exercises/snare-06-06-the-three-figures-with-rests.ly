%% title: The three figures with rests
%% instructions: The same figures, with silences and hits between the clicks. The hands alternate, the right one begins. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn sn16 sn sn sn sn16 sn sn8 sn4 | sn16 sn sn sn sn4 sn16 sn sn sn r8 sn | r8 sn sn16 sn sn sn sn16 sn sn sn r4 | sn16 sn sn8 r4 sn8 sn16 sn sn16 sn sn sn | \break
    sn16 sn sn sn sn8 sn16 sn r4 sn16 sn sn8 | sn8 sn16 sn sn16 sn sn8 sn8 sn sn8 sn16 sn | sn16 sn sn8 sn8 sn16 sn sn4 sn8 sn16 sn | sn8 sn16 sn r8 sn sn8 sn16 sn sn4 |
    \bar "|."
  }
  \layout { }
}
