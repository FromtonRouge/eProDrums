%% Read by LilyPond before each score drawn in eProDrums (option -dinclude-settings).
%%
%% The notation is the one of Norman Weinberg if the score does not choose another one, and a legend with the notes of the
%% score is drawn above it if it has none. The sign + of the closed hi-hat is only on the first note after an open one. Moreover:
%% - each note, bar line and staff has an id in the SVG file, to find it in the drawing
%% - the file eprodrums.notes describes what must be played
%%
%% The moments are in whole notes, as they are drawn: the repeats are written once.
%%   music                     beginning of the notes of a score, then its "written" lines
%%   written <moment> <index> <0, or the length since the drawing of a percent repeat> <1 for a grace note> <drum> <articulations>...
%%                             "ghost", "strong", "second-hit" and "roll=<length>" are written like articulations
%%   length <moment>
%%   score                     beginning of the drawing of a score, then the other lines
%%   signature <moment> <beat count> <beat unit>
%%   tempo <moment> <quarter notes per minute>
%%   pickup <length of the first measure, only if it is not complete>
%%   note <index> <moment>     a drawn note
%%   bar <moment>
%%   repeat <moment> start <count>
%%   repeat <moment> end <count of returns>
%%   repeat <moment> alternative <-1 for the first one, 1 after the last one, 0 between them> <passes>...
%%   repeat <moment> segno | coda | fine
%%   repeat <moment> dal-segno <count of returns>

%% Nothing is written for a score read without eProDrums: see Lilypond::getDocument()
#(define epd-port (if (defined? 'epd-standalone) (%make-void-port "w") (open-output-file "eprodrums.notes")))
#(define epd-count 0)
#(define (epd-print . values)
   (for-each (lambda (value) (display value epd-port) (display " " epd-port)) values)
   (newline epd-port)
   (force-output epd-port))
#(define (epd-main moment) (exact->inexact (ly:moment-main moment)))
#(define (epd-now context) (epd-main (ly:context-current-moment context)))
#(define (epd-set-id! grob id)
   (ly:grob-set-property! grob 'output-attributes (list (cons 'id id))))

%% Number of a note, kept in all its repeats
#(set-object-property! 'epd-index 'music-type? integer?)
#(set-object-property! 'epd-index 'music-doc "Index of a note for eProDrums")

%% \ghost sn: the small slash is only for the snare, the other instruments are in parentheses. It can be in a chord, or
%% before a chord. A score with its own \ghost keeps it
#(set-object-property! 'epd-ghost 'music-type? boolean?)
#(set-object-property! 'epd-ghost 'music-doc "Ghost note for eProDrums")
#(define (epd-ghost-snare! note)
   (ly:music-set-property! note 'epd-ghost #t)
   (ly:music-set-property! note 'tweaks
                           (append (list (cons 'style 'slash) (cons 'font-size -6)) (ly:music-property note 'tweaks '())))
   note)
#(define (epd-snare? note)
   (memq (ly:music-property note 'drum-type #f) '(snare acousticsnare electricsnare)))
ghost = #(define-music-function (music) (ly:music?)
   (music-map
    (lambda (m)
      (cond ((not (music-is-of-type? m 'note-event)) m)
            ((epd-snare? m) (epd-ghost-snare! m))
            (else #{ \parenthesize #m #})))
    music))

%% \rimshot sn: a bar through the head. It can be in a chord, or before a chord: only the snare has it
#(set-object-property! 'epd-rimshot 'music-type? boolean?)
#(set-object-property! 'epd-rimshot 'music-doc "Rimshot for eProDrums")
#(define (epd-rimshot-snare! note)
   (ly:music-set-property! note 'epd-rimshot #t)
   note)
rimshot = #(define-music-function (music) (ly:music?)
   (music-map
    (lambda (m) (if (and (music-is-of-type? m 'note-event) (epd-snare? m)) (epd-rimshot-snare! m) m))
    music))

%% \strong cymc: the accent of a crash alone, which eProDrums adds in the score of a song. It is drawn and heard, but it is not checked: its author did not
%% write it. It can be in a chord: only the crash is louder
#(set-object-property! 'epd-strong 'music-type? boolean?)
#(set-object-property! 'epd-strong 'music-doc "Accent added by eProDrums")
strong = #(define-music-function (music) (ly:music?)
   (music-map
    (lambda (m)
      (if (music-is-of-type? m 'note-event)
          (begin
            (ly:music-set-property! m 'epd-strong #t)
            (ly:music-set-property! m 'articulations
                                    (append (ly:music-property m 'articulations '()) (list (make-music 'ArticulationEvent 'articulation-type 'accent))))))
      m)
    music))

%% Signs of the Guide to Standardized Drumset Notation (Norman Weinberg): a rimshot has a bar, a cross-stick is in a circle.
%% The size of the head does not change for LilyPond: the stem stays on it. The notes of the legend and the grace notes are smaller,
%% their sign a little less: it must be seen
#(define epd-head-height 1.1)
#(define (epd-note-head grob)
   (let* ((head (ly:note-head::print grob))
          (event (event-cause grob))
          (rimshot (and event (ly:event-property event 'epd-rimshot #f)))
          (cross-stick (and event (eq? (ly:event-property event 'drum-type #f) 'sidestick))))
     (if (not (or rimshot cross-stick))
         head
         (let* ((x (ly:stencil-extent head X))
                (y (ly:stencil-extent head Y))
                (size (/ (1+ (/ (interval-length y) epd-head-height)) 2))
                (sign (if rimshot
                          (make-line-stencil (* 0.12 size) (- (car x) (* 0.35 size)) (+ (cdr y) (* 0.18 size)) (+ (cdr x) (* 0.35 size)) (- (car y) (* 0.18 size)))
                          (ly:stencil-translate (make-circle-stencil (* 0.78 size) (* 0.1 size) #f) (cons (interval-center x) (interval-center y))))))
           (ly:make-stencil (ly:stencil-expr (ly:stencil-add head sign)) x y)))))

%% @return slash, parentheses or #f
#(define (epd-get-ghost note)
   (cond ((ly:music-property note 'epd-ghost #f) 'slash)
         ((assoc 'parenthesized (ly:music-property note 'tweaks '())) 'parentheses)
         (else #f)))

%% What the legend tells separately: a ghost note or a rimshot
#(define (epd-get-mark note)
   (or (epd-get-ghost note) (and (ly:music-property note 'epd-rimshot #f) 'rimshot)))

#(define (epd-length music) (ly:moment-main (ly:music-length music)))

#(define (epd-articulations note)
   (let ((names (map (lambda (event) (ly:music-property event 'articulation-type (ly:music-property event 'name)))
                     (ly:music-property note 'articulations '()))))
     (if (ly:music-property note 'epd-strong #f) (cons 'strong (delete 'accent names)) names)))

%% One slash on the stem: the same hand plays two hits. With more of them it is a roll, played freely: only one note.
%% A chord is played once: the slash is often for only one of its instruments
%% @return true if the note must be played two times
#(define (epd-double? music)
   (let ((duration (ly:music-property music 'duration #f)))
     (and (ly:duration? duration)
          (>= (ly:duration-log duration) 2)
          (= (ly:duration-dot-count duration) 0)
          (any (lambda (event)
                 (and (music-is-of-type? event 'tremolo-event)
                      (= (ly:music-property event 'tremolo-type 0) (* 2 (expt 2 (ly:duration-log duration))))))
               (ly:music-property music 'articulations '())))))

%% @return Length of a roll played freely, or #f
#(define (epd-get-roll music)
   (and (or (music-is-of-type? music 'tremolo-repeated-music)
            (any (lambda (event) (music-is-of-type? event 'tremolo-event))
                 (append (ly:music-property music 'articulations '()) (ly:music-property music 'elements '()))))
        (not (epd-double? music))
        (epd-length music)))

%% @param roll Length, or #f
#(define (epd-write-note music start shift grace second roll)
   (apply epd-print "written" (exact->inexact start) (ly:music-property music 'epd-index -1) (exact->inexact shift)
          (if grace 1 0) (ly:music-property music 'drum-type "none")
          (append
           (if (epd-get-ghost music) '(ghost) '())
           (if (ly:music-property music 'epd-rimshot #f) '(rimshot) '())
           (if roll (list (format #f "roll=~a" (exact->inexact roll))) '())
           (if second
               (cons 'second-hit (delete 'strong (delete 'accent (delete 'marcato (epd-articulations music))))) ; Only the first hit is accented
               (epd-articulations music)))))

%% @param shift Between the drawing and the first drawing of the note: the percent repeats are not drawn again
#(define (epd-walk music start shift grace roll)
   (let ((element (ly:music-property music 'element))
         (elements (ly:music-property music 'elements)))
     (cond
      ((music-is-of-type? music 'note-event)
       (epd-write-note music start shift grace #f (or roll (epd-get-roll music)))
       (if (and (not grace) (epd-double? music))
           (epd-write-note music (+ start (/ (epd-length music) 2)) shift grace #t #f)))
      ((music-is-of-type? music 'percent-repeated-music)
       (let ((length (epd-length element)))
         (for-each (lambda (i) (epd-walk element (+ start (* i length)) (+ shift (* i length)) grace roll))
                   (iota (ly:music-property music 'repeat-count 1)))))
      ((music-is-of-type? music 'tremolo-repeated-music) ; A roll is only one note
       (epd-walk element start shift grace (epd-get-roll music)))
      ((or (music-is-of-type? music 'simultaneous-music) (music-is-of-type? music 'event-chord))
       (for-each (lambda (m) (epd-walk m start shift grace (or roll (and (music-is-of-type? music 'event-chord) (epd-get-roll music))))) elements))
      (else
       (let ((grace (or grace (music-is-of-type? music 'grace-music))))
         (if (ly:music? element) (epd-walk element start shift grace roll))
         (fold (lambda (m time) (epd-walk m time shift grace roll) (+ time (epd-length m)))
               (if (ly:music? element) (+ start (epd-length element)) start) ; The endings are after the repeated part
               elements))))))

%% Writes the notes of \repeat unfold as many times as they are drawn: each one has its own number
#(define (epd-unfold music)
   (music-map
    (lambda (m)
      (if (music-is-of-type? m 'unfolded-repeated-music)
          (let* ((element (ly:music-property m 'element))
                 (endings (ly:music-property m 'elements))
                 (count (ly:music-property m 'repeat-count 1))
                 (ending-count (length endings)))
            (make-sequential-music
             (append-map
              (lambda (i)
                (append
                 (if (ly:music? element) (list (ly:music-deep-copy element)) '())
                 (if (null? endings) '()
                     (list (ly:music-deep-copy (list-ref endings (max 0 (- i (- count ending-count)))))))))
              (iota count))))
          m))
    music))

%% Instruments of the scores, only once, and number of scores. The notes with a mark are pairs: instrument and mark
#(define epd-drums '())
#(define epd-marks '())
#(define epd-score-count 0)
%% While the legend is created
#(define epd-legend? #f)

#(define (epd-read-music music)
   (if epd-legend? music (epd-read-score music)))

%% In a chord the sign of \strong belongs to the whole chord, otherwise LilyPond does not draw it
#(define (epd-draw-strong music)
   (music-map
    (lambda (m)
      (if (and (music-is-of-type? m 'event-chord)
               (any (lambda (e) (ly:music-property e 'epd-strong #f)) (ly:music-property m 'elements))
               (not (any (lambda (e) (eq? (ly:music-property e 'articulation-type #f) 'accent)) (ly:music-property m 'elements))))
          (ly:music-set-property! m 'elements
                                  (append (ly:music-property m 'elements) (list (make-music 'ArticulationEvent 'articulation-type 'accent)))))
      m)
    music))

#(define (epd-read-score music)
   (set! epd-score-count (1+ epd-score-count))
   (let ((music (epd-draw-strong (epd-unfold (ly:music-deep-copy music))))) ; The same variable can be used several times
     (for-some-music
      (lambda (m)
        (if (music-is-of-type? m 'note-event)
            (begin
              (set! epd-count (1+ epd-count))
              (let* ((drum (ly:music-property m 'drum-type #f))
                     (mark (cons drum (epd-get-mark m))))
                (cond ((not drum) #f)
                      ((cdr mark) (if (not (member mark epd-marks)) (set! epd-marks (cons mark epd-marks))))
                      ((not (memq drum epd-drums)) (set! epd-drums (cons drum epd-drums)))))
              (ly:music-set-property! m 'epd-index epd-count)))
        #f)
      music)
     (if (epd-used? 'crashcymbala) ; It is at the place of the China cymbal
         (hashq-set! epd-style-table 'chinesecymbal '(cross #f 9)))
     (if (epd-used? 'crashcymbalb) ; It is at the place of the splash
         (hashq-set! epd-style-table 'splashcymbal '(cross #f 10)))
     (epd-print "music")
     (epd-walk music 0 0 #f #f)
     (epd-print "length" (exact->inexact (epd-length music)))
     music))

#(set! toplevel-music-functions (cons epd-read-music toplevel-music-functions))

%% @param event Note, or sign written after a note
%% @return open, closed or #f if it does not tell the state of the hi-hat
#(define (epd-get-hihat-state event)
   (let ((drum (ly:event-property event 'drum-type #f))
         (sign (format #f "~a" (ly:event-property event 'articulation-type ""))))
     (cond ((or (memq drum '(openhihat halfopenhihat)) (member sign '("open" "halfopen"))) 'open)
           ((or (memq drum '(closedhihat pedalhihat)) (string=? sign "stopped")) 'closed)
           (else #f))))

%% A score can have its own table of the notes: the head of a cross-stick is always the one of the snare, in its circle
#(define (epd-cross-stick-engraver context)
   (make-engraver
    (acknowledgers
     ((note-head-interface engraver grob source)
      (if (eq? (ly:event-property (ly:grob-property grob 'cause) 'drum-type #f) 'sidestick)
          (ly:grob-set-property! grob 'style 'default))))))

%% A ghost note of the hi-hat: the parentheses are around the note, not around the sign that the notation gives to it. The parentheses written around a sign are kept.
%% Also for the legend
#(define (epd-parentheses-engraver context)
   (make-engraver
    (acknowledgers
     ((parentheses-interface engraver grob source)
      (let ((elements (ly:grob-object grob 'elements)))
        (if (and (ly:grob-array? elements)
                 (any (lambda (element)
                        (let ((event (ly:grob-property element 'cause)))
                          (and (grob::has-interface element 'script-interface)
                               (ly:stream-event? event)
                               (ly:in-event-class? event 'note-event))))
                      (ly:grob-array->list elements)))
            (ly:grob-suicide! grob)))))))

#(define (epd-engraver context)
   (let ((first #t)
         (hihat-state 'closed) ; Before this moment
         (states '())          ; Of the notes of this moment
         (closed-signs '())
         (text? #f))
     (make-engraver
      ((initialize engraver) (epd-print "score"))
      (listeners
       ((volta-repeat-start-event engraver event)
        (epd-print "repeat" (epd-now context) "start" (ly:event-property event 'repeat-count 1)))
       ((volta-repeat-end-event engraver event)
        (epd-print "repeat" (epd-now context) "end" (ly:event-property event 'return-count 0)))
       ((alternative-event engraver event)
        (apply epd-print "repeat" (epd-now context) "alternative" (ly:event-property event 'alternative-dir 0)
               (ly:event-property event 'volta-numbers '())))
       ((segno-mark-event engraver event) (epd-print "repeat" (epd-now context) "segno"))
       ((coda-mark-event engraver event) (epd-print "repeat" (epd-now context) "coda"))
       ((fine-event engraver event) (epd-print "repeat" (epd-now context) "fine"))
       ((dal-segno-event engraver event)
        (epd-print "repeat" (epd-now context) "dal-segno" (ly:event-property event 'return-count 0)))
       ((time-signature-event engraver event)
        (let ((fraction (ly:event-property event 'fraction (ly:event-property event 'time-signature '()))))
          (if (pair? fraction)
              (epd-print "signature" (epd-now context) (car fraction) (cdr fraction)))))
       ((tempo-change-event engraver event)
        (let ((count (ly:event-property event 'metronome-count))
              (unit (ly:event-property event 'tempo-unit)))
          (if (and (ly:duration? unit) (or (number? count) (pair? count)))
              (epd-print "tempo" (epd-now context)
                         (exact->inexact (* 4 (if (pair? count) (car count) count) (ly:moment-main (ly:duration->moment unit)))))))))
      ((process-music engraver)
       (if first
           (let ((position (ly:context-property context 'measurePosition ZERO-MOMENT)))
             (set! first #f)
             (if (< (ly:moment-main position) 0)
                 (epd-print "pickup" (exact->inexact (- (ly:moment-main position))))))))
      (acknowledgers
       ((note-head-interface engraver grob source)
        (let* ((event (ly:grob-property grob 'cause))
               (index (ly:event-property event 'epd-index))
               (state (epd-get-hihat-state event)))
          (if state (set! states (cons state states)))
          (if (integer? index) ; Not in a score which is only a legend
              (begin
                (epd-set-id! grob (format #f "note~a" index))
                (epd-print "note" index (epd-now context))))))
       ((bar-line-interface engraver grob source)
        (epd-set-id! grob (format #f "bar~a" (epd-now context)))
        (epd-print "bar" (epd-now context)))
       ((staff-symbol-interface engraver grob source)
        (epd-set-id! grob "staff"))
       ;; The sign + of hhc comes from the notation: its cause is the note. The one which is written after a note is kept
       ((script-interface engraver grob source)
        (let* ((event (ly:grob-property grob 'cause))
               (state (and (ly:stream-event? event) (epd-get-hihat-state event))))
          (if state (set! states (cons state states)))
          (if (and state (eq? (ly:event-property event 'drum-type #f) 'closedhihat))
              (set! closed-signs (cons grob closed-signs)))))
       ((text-script-interface engraver grob source) (set! text? #t)))
      ;; A sign on each closed note is hard to read: only when the hi-hat is closed again. The notes of a legend have a text
      ((stop-translation-timestep engraver)
       (if (not (or (eq? hihat-state 'open) text?)) (for-each ly:grob-suicide! closed-signs))
       (cond ((memq 'open states) (set! hihat-state 'open))
             ((pair? states) (set! hihat-state 'closed)))
       (set! states '())
       (set! closed-signs '())
       (set! text? #f)))))

%% The left foot of a double pedal (bda) is under the right one (bd). The crash cymbals are above the hi-hat: the usual one (cymc), then the two other ones. The other notations are kept for the instruments that this one
%% does not have
#(define epd-style-table
   (let ((table (alist->hash-table (if (hash-table? drums-style) (hash-table->alist drums-style) drums-style)))
         (weinberg (and (defined? 'weinberg-drums-style) weinberg-drums-style)))
     (for-each (lambda (entry) (hashq-set! table (car entry) (cdr entry)))
               (append
                (cond ((hash-table? weinberg) (hash-table->alist weinberg))
                      ((pair? weinberg) weinberg)
                      (else '()))
                '((acousticbassdrum default #f -4)
                  (sidestick default #f 1)
                  (crashcymbala cross #f 7)
                  (crashcymbalb cross #f 8)
                  (splashcymbal cross #f 8))))
     table))

%% One beam for each quarter note: LilyPond joins four eighth notes, or a whole measure
#(define epd-time-settings
   (append
    (map (lambda (signature) (cons signature '((beamExceptions . ()))))
         '((4 . 4) (3 . 4)))
    (map (lambda (count)
           (cons (cons count 2)
                 (list (cons 'beatBase 1/4)
                       (cons 'beatStructure (make-list (* 2 count) 1))
                       (cons 'beamExceptions '()))))
         '(2 3 4))
    default-time-signature-settings))

%% The slash of a double stroke looks like one more beam: it is oblique, and not so near the beams
#(define (epd-slash-offset grob)
   (- (ly:stem-tremolo::calc-y-offset grob)
      (if (= (ly:grob-property grob 'flag-count 0) 1)
          (* 0.35 (ly:grob-property (ly:grob-parent grob X) 'direction DOWN))
          0)))

\layout {
  \context {
    \Score
    \consists #epd-engraver
    \consists #epd-parentheses-engraver
    \consists #epd-cross-stick-engraver
    timeSignatureSettings = #epd-time-settings
    \override StemTremolo.slope = #0.5
    \override StemTremolo.beam-width = #1.5
    \override StemTremolo.shape = #'beam-like
    \override StemTremolo.Y-offset = #epd-slash-offset
  }
  \context {
    \DrumStaff
    drumStyleTable = #epd-style-table
    \override NoteHead.stencil = #epd-note-head
  }
}

%% In the order of the legend. The names are the ones of the pads, see getPadType() in Score.cpp
#(define epd-low-names
   '((snare . "snare") (acousticsnare . "snare") (electricsnare . "snare") (sidestick . "cross-stick")
     (bassdrum . "bass drum") (acousticbassdrum . "bd left")
     (hightom . "tom 1") (himidtom . "tom 1") (lowmidtom . "tom 2") (lowtom . "tom 2") (highfloortom . "tom 3") (lowfloortom . "tom 3")
     (pedalhihat . "hi-hat pedal")))
#(define epd-high-names
   '((hihat . "hi-hat") (closedhihat . "hi-hat closed") (halfopenhihat . "hi-hat half-open") (openhihat . "hi-hat open")
     (ridecymbal . "ride") (ridecymbala . "ride") (ridecymbalb . "ride 2") (ridebell . "ride bell")
     (crashcymbal . "crash") (crashcymbala . "left crash") (crashcymbalb . "right crash")
     (splashcymbal . "splash") (chinesecymbal . "china")))

#(define (epd-used? drum) (or (memq drum epd-drums) (assq drum epd-marks)))

%% The usual crash is the right one if there is also a left one, and the same for two rides. With a double pedal, bd is the right foot and bda the left one
#(define (epd-get-name drum name)
   (cond ((and (eq? drum 'crashcymbal) (epd-used? 'crashcymbala) (not (epd-used? 'crashcymbalb))) "right crash")
         ((and (eq? drum 'ridecymbala) (or (epd-used? 'ridecymbal) (epd-used? 'ridecymbalb))) "left ride")
         ((and (memq drum '(ridecymbal ridecymbalb)) (epd-used? 'ridecymbala)) "right ride")
         ((and (eq? drum 'bassdrum) (epd-used? 'acousticbassdrum)) "bd right")
         (else name)))

%% A closed note has usually no sign
#(define (epd-get-legend-drum drum) (if (eq? drum 'closedhihat) 'hihat drum))

#(define (epd-legend-note drum text mark)
   (let ((note (make-music 'NoteEvent 'drum-type drum 'duration (ly:make-duration 2))))
     (make-music 'EventChord 'elements
                 (list (cond ((eq? mark 'slash) (epd-ghost-snare! note))
                             ((eq? mark 'rimshot) (epd-rimshot-snare! note))
                             (mark #{ \parenthesize #note #})
                             (else note))
                       (make-music 'TextScriptEvent 'direction UP 'text (make-rotate-markup 25 text))))))

#(define (epd-legend-notes names)
   (append-map
    (lambda (name)
      (let* ((drum (car name))
             (text (epd-get-name drum (cdr name))))
        (append
         (if (and (memq drum epd-drums) (not (and (eq? drum 'hihat) (memq 'closedhihat epd-drums))))
             (list (epd-legend-note (epd-get-legend-drum drum) text #f))
             '())
         (append-map
          (lambda (mark)
            (if (member (cons drum mark) epd-marks)
                (list (epd-legend-note (epd-get-legend-drum drum) (if (eq? mark 'rimshot) "rimshot" (string-append text " ghost")) mark))
                '()))
          '(slash parentheses rimshot)))))
    names))

%% A small staff with the instruments of the score
#(define (epd-create-legend)
   (let ((low (epd-legend-notes epd-low-names))
         (high (epd-legend-notes epd-high-names))
         (legend #f))
     (set! epd-legend? #t)
     (set! legend
           #{
             \markup \score {
               \new DrumStaff \with {
                 \remove "Time_signature_engraver"
                 \remove "Clef_engraver"
                 \remove "Bar_engraver"
                 fontSize = #-4
                 \override StaffSymbol.staff-space = #(magstep -3)
                 \override TextScript.font-size = #0.5
               } {
                 \time 1/4
                 \textLengthOn
                 \stemDown #(make-sequential-music low)
                 \stemUp #(make-sequential-music high)
               }
               \layout {
                 ragged-right = ##t
                 \context {
                   \Score
                   \remove #epd-engraver
                   \remove "Bar_number_engraver" % A long legend has two lines
                 }
               }
             }
           #})
     (set! epd-legend? #f)
     legend))

%% The score is already in the list, the last one is first. A score which was read before can be the legend of its author
#(define (epd-add-legend)
   (let ((scores (ly:parser-lookup 'toplevel-scores)))
     (if (and (= epd-score-count 1) (pair? scores) (or (pair? epd-drums) (pair? epd-marks)))
         (begin
           (set! epd-score-count 2) ; Only one legend
           (ly:parser-define! 'toplevel-scores (cons* (car scores) (list (make-vspace-markup 0.5)) (list (epd-create-legend)) (cdr scores)))))))

%% What the player must do, under the title. The value is written by eProDrums at the end of this file
#(define epd-instructions "")
%% @return The words of each paragraph
#(define (epd-split text)
   (let loop ((lines (string-split text #\newline)) (words '()) (paragraphs '()))
     (let ((add (lambda () (if (null? words) paragraphs (cons words paragraphs)))))
       (if (null? lines)
           (reverse (add))
           (let ((next (string-tokenize (car lines))))
             (if (null? next)
                 (loop (cdr lines) '() (add))
                 (loop (cdr lines) (append words next) paragraphs)))))))

#(define (epd-add-instructions)
   (if (not (string-null? epd-instructions))
       (let ((text (make-override-markup '(line-width . 100) (make-small-markup (make-column-markup (append-map make-wordwrap-lines-markup-list (epd-split epd-instructions)))))))
         (ly:parser-define! 'toplevel-scores
                            (append (ly:parser-lookup 'toplevel-scores)
                                    (list (list (make-fill-line-markup (list (make-italic-markup text))))
                                          (list (make-vspace-markup 0.3)))))
         (set! epd-instructions ""))))

#(define toplevel-music-handler
   (lambda (music) (collect-music-for-book music) (epd-add-legend) (epd-add-instructions)))
#(define toplevel-score-handler
   (lambda (score) (collect-scores-for-book score) (epd-add-legend) (epd-add-instructions)))

%% A page as high as the score: the window scrolls. A score with its own \paper keeps it
\paper {
  indent = 0
  paper-width = 200\mm
  line-width = 186\mm
  left-margin = 7\mm
  top-margin = 3\mm
  bottom-margin = 3\mm
  top-markup-spacing.basic-distance = 0
  top-markup-spacing.minimum-distance = 0
  tagline = ##f
  page-breaking = #ly:one-page-breaking
}

%% A title which is longer than the page is written on several lines, each one in the middle of the page: on one line, LilyPond
%% cuts it on both sides. Nothing changes for the other titles
#(define-markup-command (epd-title layout props) ()
   (let ((title (chain-assoc-get 'header:title props #f))
         (width (chain-assoc-get 'line-width props #f)))
     (if (markup? title)
         (let ((line (interpret-markup layout props title)))
           (if (and (string? title) (number? width) (> (interval-length (ly:stencil-extent line X)) width))
               (interpret-markup layout props (make-center-column-markup (make-wordwrap-lines-markup-list (string-tokenize title))))
               line))
         empty-stencil)))

%% The titles of LilyPond, with this title
\paper {
  bookTitleMarkup = \markup {
    \override #'(baseline-skip . 3.5)
    \column {
      \fill-line { \fromproperty #'header:dedication }
      \override #'(baseline-skip . 3.5)
      \column {
        \fill-line { \huge \larger \larger \bold \override #'(baseline-skip . 4.8) \epd-title }
        \fill-line { \large \bold \fromproperty #'header:subtitle }
        \fill-line { \smaller \bold \fromproperty #'header:subsubtitle }
        \fill-line {
          \fromproperty #'header:poet
          { \large \bold \fromproperty #'header:instrument }
          \fromproperty #'header:composer
        }
        \fill-line {
          \fromproperty #'header:meter
          \fromproperty #'header:arranger
        }
      }
    }
  }
}

%% For a SVG file, LilyPond measures the texts with the fonts of the computer: the words would not be at the right place. The
%% texts are replaced by the outlines of these fonts in SvgText.cpp
\paper {
  property-defaults.fonts.serif = "LilyPond Serif"
  property-defaults.fonts.sans = "LilyPond Sans Serif"
  property-defaults.fonts.typewriter = "LilyPond Monospace"
}
