%% title: Ghost notes after a rest
%% instructions: Nothing on the click, then soft hits. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    r16 \ghost sn \ghost sn \ghost sn r8 \ghost sn r8 \ghost sn sn8 sn | sn8 sn r8 \ghost sn16 sn r8 \ghost sn16 \ghost sn r16 \ghost sn \ghost sn sn | \break
    sn4 r8 \ghost sn16 \ghost sn r8. \ghost sn16 r8 \ghost sn | r8. \ghost sn16 r16 \ghost sn \ghost sn \ghost sn sn4 r8. \ghost sn16 | \break
    r8 \ghost sn r16 \ghost sn8 \ghost sn16 r16 \ghost sn \ghost sn sn sn4 | r16 \ghost sn8 \ghost sn16 sn4 r16 \ghost sn \ghost sn \ghost sn r8 \ghost sn16 \ghost sn | \break
    r8 \ghost sn16 sn r16 \ghost sn \ghost sn sn sn8 sn r16 \ghost sn \ghost sn \ghost sn | r16 \ghost sn \ghost sn sn r8. \ghost sn16 r8 \ghost sn16 sn sn4 |
    \bar "|."
  }
  \layout { }
}
