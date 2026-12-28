%% title: Change the speed
%% instructions: Quarter notes, eighth notes, sixteenth notes, and back. The foot keeps the click under the hands. Most drummers hurry when the notes are faster, and slow down when they come back: listen to the click there. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 65
    sn4 sn sn sn | sn8 sn sn sn sn sn sn sn | \break
    sn16 sn sn sn sn16 sn sn sn sn16 sn sn sn sn16 sn sn sn | sn8 sn sn sn sn sn sn sn | \break
    sn4 sn sn sn | sn8 sn sn sn sn sn sn sn | \break
    sn16 sn sn sn sn16 sn sn sn sn16 sn sn sn sn16 sn sn sn | sn8 sn sn sn sn sn sn sn | \break
    sn4 sn sn sn | sn8 sn sn sn sn sn sn sn | \break
    sn16 sn sn sn sn16 sn sn sn sn16 sn sn sn sn16 sn sn sn | sn8 sn sn sn sn sn sn sn |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 bd bd bd | bd4 bd bd bd |
    bd4 bd bd bd | bd4 bd bd bd |
    bd4 bd bd bd | bd4 bd bd bd |
    bd4 bd bd bd | bd4 bd bd bd |
    bd4 bd bd bd | bd4 bd bd bd |
    bd4 bd bd bd | bd4 bd bd bd |
    }
  >>
  \layout { }
}
