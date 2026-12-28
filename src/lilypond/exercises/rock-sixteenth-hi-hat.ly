%% title: Rock: sixteenth notes on the hi-hat
%% instructions: Slow songs often have a fast hi-hat. The two hands alternate on it, and the right one leaves it for the snare on 2 and 4: nothing is on the hi-hat at this moment. The two hands must have the same sound. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 65
    hhc16 hhc hhc hhc sn hhc hhc hhc hhc hhc hhc hhc sn hhc hhc hhc | hhc16 hhc hhc hhc sn hhc hhc hhc hhc hhc hhc hhc sn hhc hhc hhc | \break
    hhc16 hhc hhc hhc sn hhc hhc hhc hhc hhc hhc hhc sn hhc hhc hhc | hhc16 hhc hhc hhc sn hhc hhc hhc hhc hhc hhc hhc sn hhc hhc hhc | \break
    hhc16 hhc hhc hhc sn hhc hhc hhc hhc hhc hhc hhc sn hhc hhc hhc | hhc16 hhc hhc hhc sn hhc hhc hhc hhc hhc hhc hhc sn hhc hhc hhc | \break
    hhc16 hhc hhc hhc sn hhc hhc hhc hhc hhc hhc hhc sn hhc hhc hhc | hhc16 hhc hhc hhc sn hhc hhc hhc hhc hhc hhc hhc sn hhc hhc hhc |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s bd s | bd4 s bd s |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s8. bd16 bd4 s | bd4 s8. bd16 bd4 s |
    bd4 s8. bd16 bd4 s | bd4 s8. bd16 bd4 s |
    }
  >>
  \layout { }
}
