%% title: Half notes and quarter notes
%% instructions: A half note lasts two beats: do not play the next one too early. It can also begin on 2. The hands alternate, the right one begins. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn2 sn2 | sn4 sn2 sn4 | sn4 sn4 sn2 | sn4 sn4 sn4 sn4 | \break
    sn2 sn4 sn4 | sn4 sn2 sn4 | sn4 sn4 sn4 sn4 | sn2 sn2 |
    \bar "|."
  }
  \layout { }
}
