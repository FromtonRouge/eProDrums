%% title: Review 5: dotted notes and syncopations
%% instructions: Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn4 sn sn8 r4 | sn8 sn sn8 sn4 sn8 sn8 sn | sn4 sn4. sn8 r4 | sn8 sn4. r4 sn4 | \break
    sn4 r8 sn sn8 sn4 sn8 | sn4. sn8 r8 sn sn4 | sn8 sn r4 sn4. sn8 | sn8 sn4 sn8 sn4 sn8 sn | \break
    r4 sn8 sn4 sn sn8 | sn4 sn8 sn4 sn8 r8 sn | sn8 sn sn4. sn8 sn8 sn | sn8 sn4. sn8 sn r8 sn | \break
    r4 sn8 sn4. r8 sn | r8 sn sn8 sn sn8 sn4. | r8 sn sn8 sn4. sn4 | r8 sn sn4. sn8 sn4 |
    \bar "|."
  }
  \layout { }
}
