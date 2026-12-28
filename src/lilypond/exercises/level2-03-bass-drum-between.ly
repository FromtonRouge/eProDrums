%% title: The bass drum between the beats
%% instructions: First two hits in a row on 3 and, then the bass drum just after the snare. It falls between two clicks, but always with a hit of the hi-hat: listen to your right hand. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 4 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \textEndMark "x 4" } \repeat volta 4 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \textEndMark "x 4" } \repeat volta 4 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \textEndMark "x 4" }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { bd4 s bd8 bd s4 | } \repeat volta 4 { bd4 s8 bd bd4 s | } \repeat volta 4 { bd4 s8 bd s bd s4 | }
    }
  >>
  \layout { }
}
