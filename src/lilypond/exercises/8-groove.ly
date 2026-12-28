%% title: Groove
%% instructions: Everything together, as in a song.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 100
    \repeat unfold 2 {
      cymcb8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc |
      hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hho | \break
      hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc |
      hhc8 hhc <hhc sn> hhc sn16 sn tomh tomh tomml tomml tomfl tomfl | \break
    }
    cymcb1
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat unfold 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s s2 | }
    bd1
    }
  >>
  \layout { }
}
