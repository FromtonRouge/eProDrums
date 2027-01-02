%% title: Half and whole rests
%% instructions: The small block on a line is two beats of silence, the one under a line is the whole measure. The hands alternate, the right one begins. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 sn4 r2 | sn8 sn sn8 sn r2 | sn2 r2 | r1 | \break
    r2 sn2 | r2 sn4 sn8 sn | r2 sn8 sn sn4 | r2 sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
