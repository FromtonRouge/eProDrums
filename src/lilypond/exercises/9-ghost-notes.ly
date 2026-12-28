%% title: Ghost notes
%% instructions: Strong hits and very soft ones on the snare: the small slashes are the soft ones. They must not be removed by the settings, and a strong hit must not be counted twice.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 70
    s1*8
    \repeat unfold 4 { hhc8 hhc hhc hhc hhc hhc hhc hhc | }
    }
    \new DrumVoice \drummode {
    \oneVoice
    \repeat unfold 4 { sn8-> \ghost sn sn-> \ghost sn sn-> \ghost sn sn-> \ghost sn | } \break
    \repeat unfold 2 { \repeat unfold 4 { sn16-> \ghost sn \ghost sn \ghost sn } | } \break
    \repeat unfold 2 { \repeat unfold 4 { \ghost sn16 \ghost sn sn-> \ghost sn } | } \break
    \voiceTwo
    \repeat unfold 4 { bd8. \ghost sn16 sn8.-> \ghost sn16 r16 \ghost sn bd8 sn4-> | }
    \bar "|."
    }
  >>
  \layout { }
}
