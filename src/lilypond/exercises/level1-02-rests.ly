%% title: Rests
%% instructions: A rest is played too: count 1, 2, 3, 4 aloud and do not hurry the next hit. The hand which should have played stays in the air. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 r sn r | sn4 r sn r | sn4 sn sn r | sn4 sn sn r | \break
    r4 sn r sn | r4 sn r sn | sn4 r r sn | sn4 r r sn | \break
    sn4 sn r sn | r4 sn sn r | sn4 r sn sn | sn4 r r r |
    \bar "|."
  }
  \layout { }
}
