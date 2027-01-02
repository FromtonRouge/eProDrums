%% title: Review 12: thirty-second notes
%% instructions: Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn32 sn sn sn sn8 sn4 sn32 sn sn16 sn8 sn32 sn sn16 sn8 | sn32 sn sn sn sn16 sn r4 sn8 sn32 sn sn sn sn8 sn32 sn sn16 | \break
    sn32 sn sn16 sn8 sn16 sn32 sn sn8 sn4 sn16 sn32 sn sn8 | sn8 sn32 sn sn sn sn32 sn sn16 sn8 r4 r8 sn32 sn sn sn | \break
    r16 sn32 sn sn8 r8 sn32 sn sn sn sn8 sn sn32 sn sn sn sn8 | r8 sn32 sn sn sn sn4 sn32 sn sn sn sn sn sn sn sn16. sn32 sn16. sn32 | \break
    sn8 sn sn8 sn32 sn sn sn r8 sn32 sn sn sn sn8 sn16 sn32 sn | sn16. sn32 sn16. sn32 sn8 sn16 sn32 sn sn16 sn sn32 sn sn sn sn4 | \break
    r8. sn32 sn sn32 sn sn sn sn sn sn sn sn16 sn32 sn sn8 sn8 sn | sn16 sn sn32 sn sn sn sn8 sn sn32 sn sn sn sn16 sn r8. sn32 sn | \break
    sn4 sn16. sn32 sn16. sn32 sn8 sn32 sn sn16 r16 sn32 sn sn8 | sn16 sn32 sn sn8 sn32 sn sn sn sn8 sn16. sn32 sn16. sn32 r4 | \break
    sn8 sn16 sn32 sn r4 sn32 sn sn sn sn8 sn8 sn32 sn sn sn | r4 r8. sn32 sn r16 sn32 sn sn8 sn16 sn sn32 sn sn sn | \break
    r4 r16 sn32 sn sn8 r8. sn32 sn sn32 sn sn sn sn16 sn | sn8 sn32 sn sn16 sn8 sn32 sn sn16 sn16. sn32 sn16. sn32 sn4 |
    \bar "|."
  }
  \layout { }
}
