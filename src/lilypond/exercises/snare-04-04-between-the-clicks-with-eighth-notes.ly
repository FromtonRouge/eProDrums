%% title: Between the clicks, with eighth notes
%% instructions: Beats of one or two hits, on the click or after it. The hands alternate, the right one begins. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn r8 sn sn4 sn4 | sn8 r sn8 r r8 sn sn8 r | sn8 sn sn8 r sn4 r8 sn | sn4 sn8 sn r8 sn r8 sn | \break
    r8 sn sn4 r8 sn sn8 sn | r8 sn r8 sn sn8 r r8 sn | r8 sn r8 sn sn8 sn r8 sn | r8 sn sn8 sn sn8 sn sn4 |
    \bar "|."
  }
  \layout { }
}
