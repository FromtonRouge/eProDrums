%% title: The same measure again
%% instructions: The sign with a line and two dots means: play the measure before it again. It is easy to read, and easy to get lost: count the measures. A drummer sees it on all the band scores. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat percent 4 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | } \repeat percent 4 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | } \repeat percent 3 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | } \oneVoice \stemUp sn4 sn tomfl tomfl \voiceOne | \repeat percent 3 { cymc4 <cymc sn> cymc <cymc sn> | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat percent 4 { bd4 s bd s | } \repeat percent 4 { bd4 s bd s | } \repeat percent 3 { bd4 s bd s | } s1 | \repeat percent 3 { bd4 s bd s | } bd1 |
    }
  >>
  \layout { }
}
