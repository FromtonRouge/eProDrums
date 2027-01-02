%% title: With whole notes
%% instructions: A whole note is one hit for the whole measure. The count goes on in your head. The hands alternate, the right one begins. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn1 | sn4 sn2 sn4 | sn4 sn4 sn2 | sn2 sn2 | \break
    sn2 sn4 sn4 | sn4 sn2 sn4 | sn2 sn2 | sn4 sn2 sn4 |
    \bar "|."
  }
  \layout { }
}
