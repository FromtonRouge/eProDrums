%% title: The hands change, the feet do not
%% instructions: Under the same sixteenth notes, the hand plays quarter notes, eighth notes, then only between the clicks, and the snare moves too. The feet must not hear the hands. If one line fails, play it alone ten times. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 65
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | } \break
    \repeat volta 2 { r8 cymr sn8 cymr r8 cymr sn8 cymr | } \repeat volta 2 { cymr4 cymr <cymr sn> cymr | } \break
    \repeat volta 2 { cymr8 cymr cymr <cymr sn> cymr cymr <cymr sn> cymr | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | } \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | }
    \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | } \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | }
    \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | }
    }
  >>
  \layout { }
}
