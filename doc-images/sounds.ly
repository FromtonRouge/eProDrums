%% The sounds that the games do not know, for the help of eProDrums
\version "2.26.0"
\header { title = "Every sound" }
\score {
  \new DrumStaff <<
    \new DrumVoice { \voiceOne \drummode {
      \tempo 4 = 90
      <cymc \rimshot sn>8 rb <rb \rimshot sn> rb rb rb <rb \rimshot sn> cymch |
      cymr8 cymr <cymr ss> cymr cymr cymr <cymr ss> cyms |
    } }
    \new DrumVoice { \voiceTwo \drummode {
      bd4 r bd8 bd r4 |
      bd4 r bd8 bd r4 |
    } }
  >>
  \layout { ragged-right = ##f }
}
