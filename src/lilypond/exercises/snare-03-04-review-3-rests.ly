%% title: Review 3: rests
%% instructions: Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    r1 | sn8 sn sn4 r2 | r2 sn2 | sn2 r4 sn8 sn | \break
    r2 sn4 sn8 sn | sn8 sn r4 r4 sn8 sn | sn4 r4 r2 | sn4 r4 r4 sn4 | \break
    sn8 sn r4 r4 sn4 | r4 sn4 sn4 r4 | r2 r4 sn4 | r4 sn2 r4 | \break
    r4 sn8 sn sn8 sn r4 | r4 sn8 sn r2 | r2 sn8 sn r4 | r4 sn2 sn4 |
    \bar "|."
  }
  \layout { }
}
