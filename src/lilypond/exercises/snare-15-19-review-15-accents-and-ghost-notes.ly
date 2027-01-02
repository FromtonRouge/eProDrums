%% title: Review 15: accents and ghost notes
%% instructions: Everything of this chapter. Play this one first if you want: if it is right, go to the next chapter. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8 sn sn16-> sn-> \ghost sn \ghost sn sn16 \ghost sn \ghost sn sn sn16 \ghost sn \ghost sn sn | sn16 \ghost sn sn \ghost sn \tuplet 6/4 { sn16 \ghost sn \ghost sn \ghost sn \ghost sn \ghost sn } \tuplet 6/4 { sn16 \ghost sn \ghost sn \ghost sn \ghost sn \ghost sn } sn8 sn | \break
    \tuplet 6/4 { sn16-> sn sn sn sn sn } \tuplet 6/4 { sn16-> sn sn sn sn sn } sn8 sn \tuplet 3/2 { sn8 sn \ghost sn } | sn8 sn \ghost sn16 sn sn \ghost sn \tuplet 3/2 { sn8 \ghost sn sn } sn16-> sn-> \ghost sn \ghost sn | \break
    \ghost sn16 \ghost sn \ghost sn sn-> sn4 \ghost sn16 sn \ghost sn sn \ghost sn16 \ghost sn sn-> \ghost sn | sn16 sn \ghost sn \ghost sn r8 sn-> \tuplet 3/2 { \ghost sn8 sn sn } sn4 | \break
    \tuplet 3/2 { \ghost sn8 sn-> \ghost sn } \ghost sn16 sn \ghost sn \ghost sn sn4 r8 sn-> | sn8-> \ghost sn r4 \tuplet 6/4 { sn16-> sn sn sn sn sn } \ghost sn16 \ghost sn sn8-> | \break
    \tuplet 3/2 { \ghost sn8 \ghost sn sn-> } sn16 sn \ghost sn \ghost sn r8 \ghost sn sn8 sn | sn8-> \ghost sn16 \ghost sn \ghost sn16 sn \ghost sn sn r4 sn8.-> \ghost sn16 | \break
    sn4 r8 \ghost sn \ghost sn16 \ghost sn sn-> \ghost sn \tuplet 3/2 { sn8-> \ghost sn \ghost sn } | \tuplet 3/2 { \ghost sn8 sn sn } sn8 sn \ghost sn16 \ghost sn \ghost sn sn-> \tuplet 6/4 { sn16 \ghost sn \ghost sn \ghost sn \ghost sn \ghost sn } | \break
    \ghost sn16 sn \ghost sn sn sn8-> \ghost sn16 \ghost sn \ghost sn16 sn-> sn-> \ghost sn r4 | \tuplet 3/2 { sn8 \ghost sn sn } sn4 \ghost sn16 \ghost sn sn sn \tuplet 3/2 { \ghost sn8 \ghost sn sn-> } | \break
    sn4 \ghost sn16 \ghost sn sn-> \ghost sn sn8 \ghost sn16 \ghost sn \ghost sn16 \ghost sn \ghost sn sn | \ghost sn16 sn-> \ghost sn sn-> sn8 sn \ghost sn16 sn-> \ghost sn \ghost sn \ghost sn16 sn-> sn-> \ghost sn | \break
    \tuplet 3/2 { sn8 sn \ghost sn } r4 sn16 \ghost sn sn \ghost sn \ghost sn16 \ghost sn sn-> sn-> | sn16-> \ghost sn \ghost sn \ghost sn \ghost sn16 \ghost sn sn \ghost sn sn16-> \ghost sn \ghost sn \ghost sn r4 | \break
    \ghost sn16 sn \ghost sn \ghost sn \tuplet 3/2 { \ghost sn8 \ghost sn sn-> } sn8 sn \ghost sn8 sn-> | sn16-> sn-> \ghost sn \ghost sn sn8 \ghost sn16 \ghost sn sn4 sn8-> \ghost sn16 \ghost sn | \break
    sn8 \ghost sn16 \ghost sn \ghost sn16 \ghost sn sn-> sn-> r4 \ghost sn16 sn sn \ghost sn | \ghost sn16 sn sn \ghost sn \tuplet 3/2 { sn8 sn \ghost sn } \tuplet 3/2 { \ghost sn8 \ghost sn sn-> } sn4 | \break
    \ghost sn16 \ghost sn sn-> \ghost sn r4 \ghost sn16 sn-> \ghost sn sn-> sn16-> \ghost sn \ghost sn sn-> | sn16 \ghost sn \ghost sn \ghost sn \tuplet 3/2 { sn8-> \ghost sn \ghost sn } sn16-> \ghost sn sn-> \ghost sn r4 | \break
    \ghost sn16 \ghost sn sn8-> sn4 sn16 \ghost sn \ghost sn \ghost sn \tuplet 3/2 { \ghost sn8 sn-> \ghost sn } | sn4 \ghost sn16 sn-> \ghost sn \ghost sn \tuplet 3/2 { \ghost sn8 sn-> \ghost sn } \ghost sn16 sn-> \ghost sn \ghost sn | \break
    \tuplet 6/4 { sn16 \ghost sn \ghost sn \ghost sn \ghost sn \ghost sn } \ghost sn8 sn-> r4 \tuplet 3/2 { \ghost sn8 sn sn } | r8 sn-> \tuplet 3/2 { \ghost sn8 sn-> \ghost sn } sn8 sn sn16 \ghost sn \ghost sn \ghost sn | \break
    r4 \ghost sn16 \ghost sn sn sn sn8-> \ghost sn16 \ghost sn sn16 sn \ghost sn \ghost sn | r4 sn16-> \ghost sn \ghost sn sn-> sn8-> \ghost sn sn16-> \ghost sn sn-> \ghost sn | \break
    r4 \ghost sn16 \ghost sn \ghost sn sn-> \ghost sn16 \ghost sn \ghost sn sn \ghost sn16 \ghost sn sn \ghost sn | r8 \ghost sn sn8.-> \ghost sn16 sn16-> sn-> \ghost sn \ghost sn sn4 |
    \bar "|."
  }
  \layout { }
}
