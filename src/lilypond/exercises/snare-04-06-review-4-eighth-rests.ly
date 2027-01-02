%% title: Review 4: eighth rests
%% instructions: Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    r4 sn8 r r2 | r2 sn8 r r4 | r2 r8 sn sn4 | r4 r8 sn r2 | \break
    sn8 r sn2 sn8 r | r4 sn4 sn8 sn r8 sn | sn4 r8 sn r4 r8 sn | sn8 sn sn8 r sn4 sn8 r | \break
    r8 sn sn2 r8 sn | sn8 r sn8 r r8 sn sn4 | sn4 r8 sn r8 sn sn8 r | sn8 r sn8 sn sn8 r sn8 r | \break
    r8 sn sn8 sn r8 sn r4 | r8 sn r8 sn sn8 r sn8 sn | sn8 r r4 sn8 r r8 sn | r8 sn sn8 r sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
