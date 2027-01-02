%% title: Ghost notes
%% instructions: The small line is a ghost note: very soft, the stick is only two centimeters above the drum. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" \ghost sn4_"2" sn4_"3" sn4_"4" | sn4 \ghost sn4 \ghost sn4 sn4 | \break
    \ghost sn4 sn4 sn4 \ghost sn4 | \ghost sn4 \ghost sn4 \ghost sn4 sn4 | \break
    \ghost sn4 \ghost sn4 \ghost sn4 \ghost sn4 | \ghost sn4 sn4 \ghost sn4 \ghost sn4 | \break
    \ghost sn4 \ghost sn4 sn4 \ghost sn4 | sn4 sn4 \ghost sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
