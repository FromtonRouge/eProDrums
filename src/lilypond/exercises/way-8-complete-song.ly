%% title: Find your way: a complete song
%% instructions: An introduction, a verse with two endings, a chorus played three times, then D.S. al Coda. Follow the way with your finger first, and count the measures: there are 25 of them. If you are lost, listen to the sound: hi-hat for the verse, ride for the bridge, crash for the chorus. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 85
    hhc4 hhc hhc hhc | hhc4 hhc hhc hhc | \break
    \repeat segno 2 { \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \alternative { \volta 1 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | } \volta 2 { \oneVoice \stemUp sn8 sn tomfl4 sn8 sn tomfl4 \voiceOne | } } } { \break
    \repeat volta 3 { cymc4 <cymc sn> cymc <cymc sn> | \textEndMark "x 3" } } \alternative { \volta 1 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | } \volta 2 \volta #'() { \section \sectionLabel "Coda" } } } cymc4 <cymc sn> cymc <cymc sn> | \break
    \oneVoice \stemUp sn4 sn sn8 sn <sn tomfl>4 \voiceOne | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    s1 | bd4 bd bd bd |
    \repeat segno 2 { \repeat volta 2 { bd4 s bd s | bd4 s bd s | \alternative { \volta 1 { bd4 s bd s | } \volta 2 { s1 | } } } {
    \repeat volta 3 { bd4 s bd s | } } \alternative { \volta 1 { bd4 s bd s | bd4 s bd s | } \volta 2 \volta #'() { \section } } } bd4 s bd s |
    s1 | bd1 |
    }
  >>
  \layout { }
}
