%% title: Accents between the clicks
%% instructions: After a rest, and on the long notes of the syncopations. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4 sn8 sn4.-> sn8 sn | sn4. sn8-> sn8 sn r8 sn-> | \break
    r16 sn sn sn-> sn8 sn sn8 sn4-> sn8 | sn8 sn r16 sn-> sn sn r16 sn sn sn-> r16 sn-> sn sn | \break
    r8 sn-> sn4 r8 sn-> r8 sn-> | r16 sn sn sn-> r16 sn sn sn-> sn4 r16 sn sn sn-> | \break
    r16 sn-> sn sn r8 sn-> r16 sn-> sn sn sn4 | r8 sn-> sn8 sn4-> sn8 sn4 |
    \bar "|."
  }
  \layout { }
}
