%% title: Rock: sixteenth notes on the hi-hat
%% instructions: Slow songs often have a fast hi-hat. The two hands alternate on it, and the right one leaves it for the snare on 2 and 4: nothing is on the hi-hat at this moment. The two hands must have the same sound. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 65
    \repeat volta 2 { hhc16 hhc hhc hhc sn hhc hhc hhc hhc hhc hhc hhc sn hhc hhc hhc | } \repeat volta 2 { hhc16 hhc hhc hhc sn hhc hhc hhc hhc hhc hhc hhc sn hhc hhc hhc | } \break
    \repeat volta 4 { hhc16 hhc hhc hhc sn hhc hhc hhc hhc hhc hhc hhc sn hhc hhc hhc | \textEndMark "x 4" }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd4 s bd s | } \repeat volta 2 { bd4 s bd8 bd s4 | }
    \repeat volta 4 { bd4 s8. bd16 bd4 s | }
    }
  >>
  \layout { }
}
