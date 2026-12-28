%% title: The measure and the beat
%% instructions: The vertical bars cut the music in measures. 4/4 at the beginning: each measure has 4 beats, and the metronome plays them. These black notes are quarter notes: one for each beat. Count aloud 1, 2, 3, 4, and begin again after each bar. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn_"2" sn_"3" sn_"4" | sn4_"1" sn_"2" sn_"3" sn_"4" | bd4_"1" sn_"2" sn_"3" sn_"4" | bd4_"1" sn_"2" sn_"3" sn_"4" | \break
    bd4_"1" sn_"2" bd_"3" sn_"4" | bd4_"1" sn_"2" bd_"3" sn_"4" | bd4 sn bd sn | bd4 sn bd sn |
    \bar "|."
  }
  \layout { }
}
