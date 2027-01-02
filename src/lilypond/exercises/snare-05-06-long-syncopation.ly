%% title: Long syncopation
%% instructions: Two quarter notes in a row between the clicks. The hands alternate, the right one begins. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8_"1" sn4_"&" sn8_"&" sn4_"3" sn4_"4" | sn8 sn sn8 sn4 sn sn8 | sn8 sn4 sn sn8 r4 | sn4 sn8 sn4 sn8 sn8 sn | \break
    sn8 sn4 sn8 sn8 sn sn4 | r4 sn8 sn sn8 sn4 sn8 | r4 sn8 sn4 sn8 r4 | sn8 sn4 sn8 r4 sn4 |
    \bar "|."
  }
  \layout { }
}
