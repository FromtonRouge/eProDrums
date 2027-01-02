%% title: Quarter rests and eighth notes
%% instructions: The silence can be on each of the four beats. The hands alternate, the right one begins. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn r4 r4 sn4 | sn4 sn8 sn r4 r4 | r4 r4 sn4 sn4 | r4 r4 sn8 sn sn8 sn | \break
    sn4 r4 sn8 sn r4 | r4 sn4 r4 sn8 sn | r4 sn8 sn sn4 r4 | sn8 sn sn4 r4 sn4 |
    \bar "|."
  }
  \layout { }
}
