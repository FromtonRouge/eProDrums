%% title: Dotted half notes
%% instructions: The dot adds half of the note: a dotted half note lasts three beats. The hands alternate, the right one begins. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn2._"1" sn8_"4" sn_"&" | sn2. r4 | sn2. sn4 | sn8 sn sn2. | \break
    sn2. r8 sn | r4 sn2. | r8 sn sn2. | sn4 sn2. |
    \bar "|."
  }
  \layout { }
}
