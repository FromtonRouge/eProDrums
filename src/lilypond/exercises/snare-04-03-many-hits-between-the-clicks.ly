%% title: Many hits between the clicks
%% instructions: Several & in a row: the click answers you. Do not let it pull you. The hands alternate, the right one begins. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 r8 sn sn4 sn4 | sn4 r8 sn r8 sn r4 | r8 sn sn4 r4 sn4 | r4 r8 sn r8 sn r4 | \break
    r8 sn r4 r4 r8 sn | r8 sn sn4 r8 sn r8 sn | r8 sn r4 r8 sn r8 sn | r4 r8 sn sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
