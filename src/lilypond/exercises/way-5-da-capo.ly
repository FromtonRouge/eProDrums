%% title: D.C. al Fine
%% instructions: D.C. (da capo) at the end: go back to the very beginning. Al Fine: this time, stop at the word Fine. So the first part is played before and after the second one. Look for the Fine before you play: you will not have the time later. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat segno 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \volta 2 \fine \volta 1 { \break
    cymc8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | } }
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat segno 2 { bd4 s bd s | bd4 s bd s | bd4 s bd s | bd4 s bd s | \volta 2 \fine \volta 1 {
    bd4 s bd s | bd4 s bd s | bd4 s bd s | bd4 s bd s | } }
    }
  >>
  \layout { }
}
