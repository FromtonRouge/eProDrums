%% title: Count the eighth notes
%% instructions: Two notes with a line between them are eighth notes: they are twice as fast, two for each beat. Count 1 and 2 and 3 and 4 and. The metronome plays with the numbers, and the "and" is exactly in the middle. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn_"2" sn_"3" sn_"4" | sn4_"1" sn_"2" sn_"3" sn_"4" | sn8_"1" sn_"&" sn_"2" sn_"&" sn_"3" sn_"&" sn_"4" sn_"&" | sn8_"1" sn_"&" sn_"2" sn_"&" sn_"3" sn_"&" sn_"4" sn_"&" | \break
    sn4_"1" sn_"2" sn_"3" sn_"4" | sn8_"1" sn_"&" sn_"2" sn_"&" sn_"3" sn_"&" sn_"4" sn_"&" | sn4_"1" sn_"2" sn_"3" sn_"4" | sn8_"1" sn_"&" sn_"2" sn_"&" sn_"3" sn_"&" sn_"4" sn_"&" |
    \bar "|."
  }
  \layout { }
}
