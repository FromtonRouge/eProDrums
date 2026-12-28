%% title: Short and long: the herta
%% instructions: Two fast hits and two slower ones in the same beat: R L R L with the rhythm short, short, long, long. Many fast fills are made with it. Learn it slowly with the voice: digga-dum-dum. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 55
    \repeat volta 2 { cymr4 cymr cymr cymr | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 4 { cymr4 <cymr sn> cymr <cymr sn> | \textEndMark "x 4" }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd32 bda bd16 bda8 bd4 bd32 bda bd16 bda8 bd4 | } \repeat volta 2 { bd32 bda bd16 bda8 bd4 bd32 bda bd16 bda8 bd4 | } \repeat volta 4 { bd32 bda bd16 bda8 bd32 bda bd16 bda8 bd32 bda bd16 bda8 bd32 bda bd16 bda8 | }
    }
  >>
  \layout { }
}
