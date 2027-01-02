%% title: All the rests
%% instructions: Half rests, quarter rests and eighth rests. The hands alternate, the right one begins. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 r r8 sn r4 sn8 r | sn8 sn r4 r8 sn sn8 sn | sn4 r4 sn8 sn r8 sn | r2 r8 sn sn4 | \break
    r8 sn sn8 sn r2 | r4 sn4 r8 sn r8 sn | r8 sn sn8 r r4 r4 | r4 r8 sn sn2 |
    \bar "|."
  }
  \layout { }
}
