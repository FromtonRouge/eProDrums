%% title: Eighth, quarter and half notes
%% instructions: All of them together. Read one beat ahead of your hands. The hands alternate, the right one begins. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 sn4 sn8 sn sn4 | sn2 sn8 sn sn8 sn | sn8 sn sn8 sn sn2 | sn4 sn8 sn sn8 sn sn4 | \break
    sn8 sn sn2 sn8 sn | sn8 sn sn4 sn8 sn sn8 sn | sn8 sn sn8 sn sn4 sn8 sn | sn8 sn sn8 sn sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
