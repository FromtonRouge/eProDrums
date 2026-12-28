%% title: Sixteenth notes: beat by beat
%% instructions: Four fast notes, then a stop on the next click. The note which stops must be as strong as the other ones. Then the fast part moves in the measure, and becomes longer. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 65
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \break
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd16 bda bd bda bd4 bda16 bd bda bd bda4 | } \repeat volta 2 { bd4 bda16 bd bda bd bda4 bd16 bda bd bda | } \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd4 bda | }
    \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd4 | }
    }
  >>
  \layout { }
}
