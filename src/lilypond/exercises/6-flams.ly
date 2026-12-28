%% title: Flams
%% instructions: The small note is played just before the big one, with the other hand. The single hits must not be taken for flams.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat unfold 2 { \acciaccatura sn8 sn4 \acciaccatura sn8 sn4 \acciaccatura sn8 sn4 \acciaccatura sn8 sn4 } \break
    \repeat unfold 2 { \acciaccatura sn8 sn4 sn4 \acciaccatura sn8 sn4 sn4 } \break
    \repeat unfold 2 { \acciaccatura tomh8 tomh4 tomh4 \acciaccatura tomfl8 tomfl4 tomfl4 } \break
    \bar "|."
  }
  \layout { }
}
