%% title: D.S. al Fine: the segno
%% instructions: D.S. (dal segno): do not go back to the beginning, but to the sign, an S with a line and two dots. Then stop at the word Fine. The two measures of the introduction are played only once. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    hhc4 hhc hhc hhc | hhc4 hhc hhc hhc | \break
    \repeat segno 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \volta 2 \fine \volta 1 { \break
    cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | } }
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    s1 | s1 |
    \repeat segno 2 { bd4 s bd s | bd4 s bd s | bd4 s bd s | bd4 s bd s | \volta 2 \fine \volta 1 {
    bd4 s bd s | bd4 s bd s | bd4 s bd s | bd4 s bd s | } }
    }
  >>
  \layout { }
}
