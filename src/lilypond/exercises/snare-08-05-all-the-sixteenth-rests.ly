%% title: All the sixteenth rests
%% instructions: Silences at the beginning and at the end. The hands alternate, the right one begins. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 r16 sn sn8 r16 sn sn sn r16 sn sn8 | r16 sn sn8 sn4 sn16 sn r8 sn16 sn r8 | sn16 sn sn r sn8 sn r8. sn16 r16 sn sn sn | r8. sn16 sn16 sn sn r sn16 sn sn r sn4 | \break
    r16 sn8 sn16 r16 sn sn sn sn4 r8. sn16 | r16 sn sn sn sn16 sn r8 sn8 sn r16 sn8 sn16 | r8 sn16 sn r16 sn8 sn16 r16 sn sn8 sn8 sn | sn16 sn r8 r8. sn16 r16 sn8 sn16 sn4 |
    \bar "|."
  }
  \layout { }
}
