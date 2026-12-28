%% title: The coda
%% instructions: Play until D.S., go back to the sign S, and continue until the sign which looks like a target. There, jump to the coda: the end of the song. The first time you see the target, ignore it. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    hhc4 hhc hhc hhc | hhc4 hhc hhc hhc | \break
    \repeat segno 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \alternative { \volta 1 { cymc8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \break
    cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | } \volta 2 \volta #'() { \section \sectionLabel "Coda" } } } cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    s1 | s1 |
    \repeat segno 2 { bd4 s bd s | bd4 s bd s | \alternative { \volta 1 { bd4 s bd s | bd4 s bd s |
    bd4 s bd s | bd4 s bd s | } \volta 2 \volta #'() { \section } } } bd4 s bd s | bd4 s bd s | bd1 |
    }
  >>
  \layout { }
}
