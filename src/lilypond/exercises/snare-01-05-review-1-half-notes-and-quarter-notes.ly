%% title: Review 1: half notes and quarter notes
%% instructions: Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn1 | sn4 sn2 sn4 | sn2 sn2 | sn4 sn2 sn4 | \break
    sn1 | sn2 sn2 | sn2 sn4 sn4 | sn4 sn4 sn2 | \break
    sn4 sn4 sn4 sn4 | sn2 sn4 sn4 | sn4 sn4 sn4 sn4 | sn4 sn2 sn4 | \break
    sn4 sn4 sn4 sn4 | sn4 sn2 sn4 | sn4 sn4 sn2 | sn2 sn2 |
    \bar "|."
  }
  \layout { }
}
