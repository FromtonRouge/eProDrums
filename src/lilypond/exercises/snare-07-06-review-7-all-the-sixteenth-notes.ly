%% title: Review 7: all the sixteenth notes
%% instructions: Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 sn8 sn16 sn sn16 sn8 sn16 sn16 sn sn sn | sn8 sn r8 sn sn8. sn16 sn8 sn16 sn | sn16 sn sn8 sn16 sn8 sn16 r8 sn sn8 sn | r8 sn sn16 sn8. sn8 sn16 sn sn4 | \break
    sn8 sn sn8. sn16 sn16 sn sn sn sn16 sn8. | sn4 sn16 sn8. r4 sn16 sn8 sn16 | sn8. sn16 sn16 sn sn8 sn8. sn16 r4 | sn8 sn16 sn sn8. sn16 sn4 sn8. sn16 | \break
    sn8. sn16 sn8 sn sn16 sn8. r8 sn | sn16 sn8 sn16 r4 sn8. sn16 sn8. sn16 | r4 sn16 sn8. sn16 sn sn8 sn16 sn8. | sn16 sn8. sn8. sn16 sn16 sn8. sn8 sn | \break
    sn16 sn8 sn16 sn4 sn16 sn8 sn16 sn8. sn16 | sn8. sn16 sn16 sn8 sn16 sn8 sn sn16 sn8 sn16 | sn16 sn8. sn16 sn8 sn16 sn16 sn8. sn4 | sn16 sn8. sn16 sn sn sn sn16 sn8 sn16 sn4 |
    \bar "|."
  }
  \layout { }
}
